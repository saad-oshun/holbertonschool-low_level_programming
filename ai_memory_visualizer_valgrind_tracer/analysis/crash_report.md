# Crash Report — crash_example

## 1. Observation

```
$ ./crash_example
crash_example: deterministic NULL dereference (segmentation fault)
  requesting n=0
Segmentation fault (core dumped)        # exit status 139 = 128 + SIGSEGV(11)
```

Valgrind:

```
Invalid write of size 4
   at 0x10928A: main (crash_example.c:32)
 Address 0x0 is not stack'd, malloc'd or (recently) free'd
Process terminating with default action of signal 11 (SIGSEGV)
 Access not within mapped region at address 0x0
   at 0x10928A: main (crash_example.c:32)
```

`"  nums[0]=..."` is never printed: the process dies before line 34.

## 2. Root cause

**NULL pointer dereference** (CERT EXP34-C): the program writes through a pointer that a function returned as `NULL` to signal "no allocation", without checking it.

## 3. Causal chain (code → memory misuse → fault)

1. `main` (line 25): `n = 0`. Stack: `nums = NULL`, `n = 0`.
2. Line 30: `nums = allocate_numbers(0);`
3. In `allocate_numbers` (lines 9–10): `if (n <= 0) return NULL;` — the function returns **before** `malloc`. No heap memory is ever allocated. Its frame (`arr`, `i`, `n`) is destroyed on return.
4. Back in `main`: `nums = NULL` (0x0). It does not point to any object: not stack, not heap, not static.
5. Line 32: `nums[0] = 42;` is `*(nums + 0) = 42` → a **4-byte write** (`sizeof(int)`) to address **0x0**.
6. Page 0 is never mapped in a Linux process (`vm.mmap_min_addr`) on purpose, so the CPU raises a page fault the kernel cannot resolve → it sends **SIGSEGV** → default action terminates the process.

## 4. Memory region involved

* The **pointer variable** `nums` lives on the **stack** (frame of `main`) and is valid.
* The **target** of the access is **address 0 — neither stack nor heap**. No heap block exists (`total heap usage` only shows stdout's own buffer).
* So the bug is: a valid stack variable holding an invalid address, dereferenced.

## 5. Category of undefined behaviour

Dereferencing a null pointer is **undefined behaviour** in C (C89 6.3.3.2 / C11 6.5.3.2). On this platform the UB manifests deterministically as SIGSEGV because address 0 is always unmapped, so the crash is reproducible for `n = 0`. It is **not** random and **not** a stack overflow, a heap overflow or a use-after-free.

Note: if line 32 were removed, line 34 (`nums[0]` read) would crash the same way, and line 36 `free(NULL)` would be harmless (`free(NULL)` is a defined no-op).

## 6. Critique of AI suggestions

| AI claim / fix | Verdict | Reasoning |
|---|---|---|
| "The crash is caused by `malloc(0)` returning NULL." | **Incorrect** | `malloc` is never called: the `n <= 0` guard returns NULL first. Valgrind confirms no program heap allocation happened. |
| "`nums` is a dangling pointer to freed memory." | **Incorrect** | Nothing was freed before line 32. Valgrind says the address is "not stack'd, malloc'd or (recently) free'd" — it is NULL, not dangling. |
| "Out-of-bounds write on a 0-sized array." | **Incorrect** | There is no array at all. An OOB write on a real block would show "0 bytes after a block of size N alloc'd", not address 0x0. |
| "Possible stack overflow" (from Valgrind's generic hint) | **Incorrect / speculative** | Valgrind always prints this hint on SIGSEGV. There is no recursion; the faulting address is 0x0, far from the stack. |
| "Check the return value: `if (nums == NULL) { ...; return 1; }` before line 32." | **Correct fix** | Respects the function's contract (NULL = no allocation). |
| "Change `n` to a positive value." | **Partially correct** | Avoids the crash for this input only; the missing NULL check remains for any `n <= 0` or `malloc` failure. |
| "Use `calloc` instead of `malloc`." | **Irrelevant** | The allocation path is never reached. |

## 7. Conclusion

The crash is fully explained without re-running the program: `n = 0` → `allocate_numbers` returns `NULL` by design → `main` writes 4 bytes to address 0 at line 32 without a NULL check → unmapped page → SIGSEGV. Root cause: missing return-value check (EXP34-C), not a memory-allocation failure.
