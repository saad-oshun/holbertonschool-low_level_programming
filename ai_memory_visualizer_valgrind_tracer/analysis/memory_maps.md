# Memory Maps

Programs analysed: `stack_example.c` (mandatory), `aliasing_example.c` (mandatory), `heap_example.c` (optional).
Build: `make` with `-Wall -Wextra -Werror -pedantic -std=gnu89 -g` (x86-64 Linux, stack grows toward lower addresses).

Notation: **[S]** = stack (automatic storage, lives until the owning function returns), **[H]** = heap (lives from `malloc` until `free`), **[R]** = read-only data (string literals, lives for the whole program).

---

## 1. stack_example.c — recursion and stack frames

`main` calls `walk_stack(0, 3)`. Each `walk_stack` call calls `dump_frame("enter", d)`, recurses while `depth < max_depth`, then calls `dump_frame("exit", d)`. No heap memory is used by the program itself (the only heap block in Valgrind's summary is stdio's 4096-byte stdout buffer, freed at exit).

### Key execution points

| Step | Event | Live stack frames (top = newest) |
|---|---|---|
| 1 | `main` entered | `main` |
| 2 | `walk_stack(0,3)` entered, `marker = 0` | `walk_stack d=0` → `main` |
| 3 | `dump_frame("enter",0)` entered | `dump_frame` → `walk_stack d=0` → `main` |
| 4 | `dump_frame` returns → its frame is **destroyed** (`local_int`, `local_buf`, `p_local` no longer exist) | `walk_stack d=0` → `main` |
| 5 | `walk_stack(1,3)`, `(2,3)`, `(3,3)` are pushed one on top of the other | 4 `walk_stack` frames + `main` |
| 6 | `depth == max_depth` (3): no further recursion, `dump_frame("exit",3)` | |
| 7 | frames unwind in reverse order 3 → 2 → 1 → 0 → `main` | |

### Map at the deepest point (inside `dump_frame("enter", 3)`)

Addresses observed from one run (they change between runs because of ASLR; only the *relative* layout matters):

```
higher addresses
 [S] main                       (no locals)
 [S] walk_stack depth=0   marker = 0    @ 0x7ffd0b9d9804
 [S] walk_stack depth=1   marker = 10   @ 0x7ffd0b9d97d4   (0x30 = 48 bytes lower)
 [S] walk_stack depth=2   marker = 20   @ 0x7ffd0b9d97a4
 [S] walk_stack depth=3   marker = 30   @ 0x7ffd0b9d9774
 [S] dump_frame("enter",3)
        local_int = 103          @ 0x7ffd0b9d9724
        p_local   = &local_int   (= 0x7ffd0b9d9724)  -> alias of local_int, same frame
        local_buf = "D"          @ 0x7ffd0b9d9730  (16 bytes, only [0] and [1] initialised)
lower addresses
 [R] "enter" / "exit" literals: `label` points here; never on the stack
```

### Lifetimes

* `marker` of depth *d* lives from entry of `walk_stack(d)` until it returns. It is printed **twice** (on enter and on exit) at the **same address with the same value**, proving that the deeper calls did not overwrite it: each recursive call gets its **own** `marker` in a new frame.
* `local_int`, `local_buf`, `p_local` live only during one `dump_frame` call. The "enter" and "exit" calls for the same depth are **two different frames**. They print the same addresses only because the stack pointer is at the same position for both calls (same caller frame), so the new frame is placed at the same location — the old variables did not "survive".
* `p_local` is an alias of `local_int`; both die together, so the alias is safe. If `dump_frame` returned `p_local`, the caller would hold a dangling pointer to a destroyed frame.
* `label` (parameter, stack) points to a string literal in read-only memory, which lives for the whole program.
* `local_buf[2..15]` are never written: they are indeterminate. Reading them would be use of uninitialised memory; the program never does.

---

## 2. aliasing_example.c — aliasing and use-after-free

### Key execution points

| Line | Code | Stack (`main`) | Heap |
|---|---|---|---|
| 24–26 | declarations | `a = NULL`, `b = NULL`, `n = 5` | — |
| 12 (in `make_numbers`) | `arr = malloc(5 * sizeof(int))` | `make_numbers` frame: `n=5`, `i`, `arr = B1` | **B1**: 20 bytes, allocated, uninitialised |
| 16–17 | fill loop | | B1 = `{0, 11, 22, 33, 44}` |
| 19 → 30 | `return arr;` `a = ...` | `make_numbers` frame destroyed; `a = B1` | B1 still allocated (heap memory outlives the function) |
| 34 | `b = a;` | `a = B1`, `b = B1` | **one** block, **two** pointers (alias). No copy of the data is made |
| 36 | print `a[2]`, `b[2]` | | both read B1+8 → 22 |
| 38 | `free(a);` | `a = B1`, `b = B1` (values unchanged!) | **B1 freed** — lifetime ended |
| 40 | print `b` | | printing the *value* of `b` is allowed by the program logic but `b` is now **dangling** |
| 42 | read `b[2]` | | **use-after-free read**, 4 bytes at B1+8 |
| 44 | `b[3] = 1234` | | **use-after-free write**, 4 bytes at B1+12 |
| 45 | read `b[3]` | | **use-after-free read**, 4 bytes at B1+12 |

```
After line 38:
 [S] main: a ──┐
 [S] main: b ──┤
               ▼
 [H] B1 (20 bytes)  *** FREED *** -> may be reused by the allocator
```

### Ownership

`make_numbers` allocates B1 and **transfers ownership** to the caller through its return value. After `b = a`, two pointers refer to B1, but ownership is still single: `free(a)` ends the lifetime of B1 for **every** alias. `free` does not (and cannot) modify `a` or `b`: both keep the old address, which is exactly what makes `b` dangerous.

Observed behaviour: without Valgrind, line 42 printed `1473021772` instead of `22` (glibc reused the first bytes of the freed chunk for its free-list metadata). Under Valgrind it printed `22`. The difference confirms the result is **undefined**, not a stable value.

---

## 3. heap_example.c — partial free (optional)

| Step | Stack (`main`) | Heap |
|---|---|---|
| `alice = person_new("Alice", 30)` | `alice = P1` | P1 (`Person`, 16 bytes) → `name = N1` (6 bytes, "Alice\0") |
| `bob = person_new("Bob", 41)` | `bob = P2` | P2 → `name = N2` (4 bytes, "Bob\0") |
| `free(bob->name); free(bob);` | `bob` dangling (not used again) | N2, P2 freed in the correct order (inner first) |
| `person_free_partial(alice)` | `alice` dangling | P1 freed, **N1 never freed** |

When P1 is freed, the only pointer to N1 (`alice->name`, stored inside P1) disappears, so N1 becomes unreachable: a leak caused by **lost ownership** (Valgrind: "definitely lost: 6 bytes").

---

## 4. Where the AI explanation was wrong and how I corrected it

### Example 1 — "free(a) also makes b NULL" (aliasing_example.c)

**AI said:** "After `free(a)`, the pointer `a` becomes NULL, and because `b` points to the same memory, `b` is also invalidated and set to NULL; reading `b[2]` would therefore crash with a NULL dereference."

**Why it is wrong:**
* `free()` receives a **copy** of the pointer value; it cannot change the variable `a`, and even less `b`. The program itself prints `b=0x...` after the free, showing the address is unchanged.
* The block is invalidated, not the pointer variables. `b` still holds a non-NULL address of freed heap memory — a **dangling pointer**.
* The access does **not** crash: the program prints a value and continues. Valgrind classifies it as `Invalid read of size 4 ... 8 bytes inside a block of size 20 free'd`, i.e. **use-after-free**, not a NULL dereference.

**Correction:** the map in section 2 keeps `a` and `b` equal to B1 after line 38 and marks the block (not the pointers) as freed.

### Example 2 — "the exit call reuses the same variables" (stack_example.c)

**AI said:** "`local_int` keeps its value between the enter and exit calls of `dump_frame` because it is the same variable stored at the same address."

**Why it is incomplete/misleading:** they are two separate activations. The variable is re-created and re-initialised (`local_int = 100 + depth`) on each call. The address matches only because the frame is placed at the same stack position. Nothing persists between the calls; if the initialisation were removed, the value would be indeterminate.

### Example 3 — "heap_example leaks two blocks"

**AI said:** "Alice's Person struct and her name are both leaked."

**Correction:** `person_free_partial` *does* free the struct P1; only `alice->name` (6 bytes) leaks. Valgrind confirms: `definitely lost: 6 bytes in 1 blocks`, allocated at `person_new (heap_example.c:21)`.
