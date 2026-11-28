# Valgrind Analysis

Command used for every program:

```
valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./<program>
```

Programs: `heap_example` and `aliasing_example` (mandatory). Note: with GCC 13, `make` refuses to build `aliasing_example` because `-Werror=use-after-free` detects the bug at compile time; I compiled it with the same flags minus `-Werror` only to observe the runtime behaviour. The compiler warning itself is already evidence of the same defect.

---

## 1. heap_example

### Raw output (relevant part)

```
HEAP SUMMARY:
    in use at exit: 6 bytes in 1 blocks
  total heap usage: 5 allocs, 4 frees, 4,138 bytes allocated
6 bytes in 1 blocks are definitely lost in loss record 1 of 1
   at 0x4846828: malloc
   by 0x109211: person_new (heap_example.c:21)
   by 0x1092FA: main (heap_example.c:51)
LEAK SUMMARY:
   definitely lost: 6 bytes in 1 blocks
ERROR SUMMARY: 1 errors from 1 contexts
```

### Interpretation

| Item | Value |
|---|---|
| Classification | Memory leak — **definitely lost** (leak due to lost ownership) |
| Memory object | `alice->name`: 6-byte heap block holding `"Alice\0"` (`len + 1 = 5 + 1`) |
| Allocated at | `heap_example.c:21` (`p->name = malloc(len + 1)`) called from `main` line 51 |
| Root cause | `person_free_partial()` only calls `free(p)`. It frees the `Person` struct but not the block owned by `p->name` |

Lifetime reasoning: the only pointer to the 6-byte block is stored *inside* the `Person` block. When `free(p)` ends the lifetime of the struct, that pointer is destroyed with it, so no reachable pointer to the name remains → "definitely lost" (not "still reachable", not "indirectly lost", because the parent block was freed, not leaked).

Allocation accounting: 5 allocs = 2 `Person` + 2 names + 1 stdout buffer; 4 frees = `bob->name`, `bob`, `alice`, stdout buffer. The missing free is exactly `alice->name`. Bob does not leak because `main` frees `bob->name` **before** `bob` (correct order: inner owned block first, container second).

Correct fix (not applied): free `p->name` inside `person_free_partial` before `free(p)`.

---

## 2. aliasing_example

### Raw output (relevant part)

```
Invalid read of size 4
   at 0x1092F5: main (aliasing_example.c:42)
 Address 0x4a7f088 is 8 bytes inside a block of size 20 free'd
   at 0x484988F: free
   by 0x1092D1: main (aliasing_example.c:38)
 Block was alloc'd at
   at 0x4846828: malloc
   by 0x1091E4: make_numbers (aliasing_example.c:12)
   by 0x109272: main (aliasing_example.c:30)
Invalid write of size 4
   at 0x109315: main (aliasing_example.c:44)
 Address 0x4a7f08c is 12 bytes inside a block of size 20 free'd
Invalid read of size 4
   at 0x109323: main (aliasing_example.c:45)
 Address 0x4a7f08c is 12 bytes inside a block of size 20 free'd
...
All heap blocks were freed -- no leaks are possible
ERROR SUMMARY: 3 errors from 3 contexts
```

### Interpretation

| # | Valgrind report | Line | Code | Classification | Memory object |
|---|---|---|---|---|---|
| 1 | Invalid read of size 4, 8 bytes inside freed block of 20 | 42 | `b[2]` | **use-after-free (read)** | element `[2]` of the 5-`int` array (offset 2 × 4 = 8) |
| 2 | Invalid write of size 4, 12 bytes inside freed block | 44 | `b[3] = 1234` | **use-after-free (write)** | element `[3]` (offset 12) |
| 3 | Invalid read of size 4, 12 bytes inside freed block | 45 | `b[3]` in `printf` | **use-after-free (read)** | element `[3]` |

* "size 4" = `sizeof(int)`; "block of size 20" = `5 * sizeof(int)` from `make_numbers` line 12.
* The three reports share the same alloc site (line 12) and the same free site (line 38): it is **one** lifetime violation reached through the alias `b`, which still holds the address after `free(a)`.
* Error 1 is the primary error. Errors 2 and 3 are additional accesses through the same dangling pointer, not independent bugs.
* Line 40 (`printf` of the value of `b`) is **not** reported: printing the pointer value does not dereference it. Only reading/writing through it touches freed memory.
* No leak: the block was freed exactly once. The bug is about *when* memory is accessed, not about forgetting to free it.
* No "uninitialised value" report: every element read had been written by the loop before the free.

Correct fix (not applied): do not access the block after `free(a)`; set both `a` and `b` to `NULL` after freeing, or free only after the last use.

---

## 3. Other programs (for completeness)

* `stack_example`: 0 errors, no leaks. Only stack memory; each recursion level has its own frame.
* `crash_example`: `Invalid write of size 4 ... Address 0x0 is not stack'd, malloc'd or (recently) free'd` at line 32, then SIGSEGV. Analysed in `crash_report.md`. The 4096 bytes "still reachable" there are stdout's internal buffer, allocated by `printf`/`puts`; the process was killed before stdio cleanup, so it is not a bug in the program.

---

## 4. AI explanations that were partial or incorrect

### Case 1 — "still reachable" misread as a leak

**AI said:** "crash_example leaks 4096 bytes because `nums` is never freed."

**Why it is wrong:** `allocate_numbers(0)` returns `NULL` without calling `malloc`, so `nums` never owned any heap memory. The 4096-byte block is allocated by glibc (`_IO_file_doallocate` ← `puts` ← `main` line 27) for stdout buffering. It is "still reachable" (stdio still points to it) and was not released only because the process died from SIGSEGV.

### Case 2 — three errors treated as three bugs

**AI said:** "aliasing_example has three separate memory bugs: two invalid reads and one invalid write."

**Why it is partial:** all three entries have the same "alloc'd at" (line 12) and "free'd at" (line 38) stacks. They are three symptoms of **one** root cause: the alias `b` outlives the block freed through `a`. Fixing the lifetime (no access after line 38) removes all three.

### Case 3 — wrong leak category

**AI said:** "the name of Alice is *indirectly lost* because it is reachable only through another block."

**Why it is wrong:** "indirectly lost" applies when the parent block is itself leaked. Here the parent (`Person` struct) was **freed**, so the child is not reachable from any block at all → Valgrind correctly reports it as **definitely lost**.
