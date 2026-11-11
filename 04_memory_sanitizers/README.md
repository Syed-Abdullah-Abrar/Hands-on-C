# Lab 04: Memory Sanitizers (AddressSanitizer, UBSan, Valgrind)

## 1. Overview & Mechanical Principles
In low-level C systems programming, dynamic memory errors—use-after-free, double-free, buffer overflows, and uninitialized reads—are among the most catastrophic vulnerabilities.

This laboratory provides hands-on instrumentation and verification using:
- **AddressSanitizer (ASan)**: Compile-time instrumentation mapping application virtual address space to shadow memory (1 byte of shadow memory tracks 8 bytes of application memory). Surrounds heap and stack allocations with poisoned redzones.
- **UndefinedBehaviorSanitizer (UBSan)**: Traps misaligned pointer dereferences, integer overflows, and invalid type casts.
- **LeakSanitizer (LSan)**: Intercepts `malloc` and `free` to detect unreachable memory blocks on process termination.
- **Valgrind Memcheck**: JIT binary translator tracking valid-address (A-bits) and valid-value (V-bits) at instruction granularity.

## 2. Directory Layout & Implementations
```
04_memory_sanitizers/
├── Makefile            # Builds ASan instrumented & debug binaries
├── test.sh             # Non-interactive automated test harness
├── list_broken.c       # Deliberately flawed Doubly-Linked List (UAF, double-free, leak)
├── list_fixed.c        # Robust, leak-free Doubly-Linked List
├── hash_broken.c       # Deliberately flawed Hash Table (heap OOB, uninitialized read)
├── hash_fixed.c        # Robust, bounds-checked Hash Table
└── README.md           # Lab manual
```

### 2.1 Doubly-Linked List Comparison
- `list_broken.c`:
  - **Heap Use-After-Free**: Reads `target->next` after `free(target)`.
  - **Heap Double-Free**: Executes `free(target)` twice on the same node pointer.
  - **Direct Memory Leak**: Abandons node pointers upon list clearing without freeing individual allocations.
- `list_fixed.c`:
  - Caches pointers before deallocation.
  - Safely splices links and nulls dangling pointers.
  - Recursively cleans all allocated nodes on destruction.
  - Produces **0 errors** and **0 leaks**.

### 2.2 Hash Table Comparison
- `hash_broken.c`:
  - **Heap Buffer Overflow**: Allocates `malloc(strlen(key))` (missing +1 for `\0`), writing the null terminator out-of-bounds into neighboring heap memory.
  - **Uninitialized Read**: Allocates bucket pointer array with uninitialized `malloc()`, reading indeterminate garbage pointers.
- `hash_fixed.c`:
  - Initializes bucket table using `calloc(capacity, sizeof(Entry *))`.
  - Safely allocates string copies with `malloc(strlen(key) + 1)`.
  - Thorough teardown of all linked collision chains and key buffers.

## 3. Compilation & Flag Mechanics

### AddressSanitizer Flags
```bash
gcc -std=c99 -Wall -Wextra -Werror -pedantic \
    -fsanitize=address,undefined \
    -fno-omit-frame-pointer -g3 \
    source.c -o program_asan
```
- `-fsanitize=address`: Injects shadow memory checks before every memory load and store.
- `-fsanitize=undefined`: Injects checks for undefined behavior (misaligned access, null references).
- `-fno-omit-frame-pointer`: Preserves `%rbp` frame pointers for accurate call stack traces in crash dumps.

### LeakSanitizer Environment Variable
To ensure LeakSanitizer runs during process exit:
```bash
ASAN_OPTIONS=detect_leaks=1 ./program_asan
```

### Shadow Memory Byte Legend
When ASan reports a memory error, it prints a shadow memory dump:
- `00`: Fully addressable (all 8 bytes valid).
- `01`..`07`: Partially addressable (first $k$ bytes valid, rest poisoned).
- `fa`: Heap left/right redzone (poisoned buffer guard).
- `fd`: Freed heap chunk (poisoned against use-after-free).
- `f1`..`f3`: Stack redzones.

## 4. Running Tests
Run the automated test suite:
```bash
make test
# or directly:
bash test.sh
```

The test runner:
1. Validates that broken targets reliably trigger ASan/LSan failure exit codes.
2. Validates that fixed targets execute cleanly with 0 errors and 0 leaks under ASan/UBSan.
3. Automatically executes Valgrind Memcheck if `valgrind` is present on `$PATH`.

## 5. References
- K&R 2nd Edition: Ch 5.4 (Address Arithmetic), Ch 5.6 (Pointer Arrays), Ch 6.5 (Self-referential Structures)
- ISO C99 Standard: ISO/IEC 9899:1999 (Clause 7.20.3 Memory management functions)
- Google Sanitizers Documentation: https://github.com/google/sanitizers/wiki
