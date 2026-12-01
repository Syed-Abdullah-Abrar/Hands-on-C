<https://chatgpt.com/s/t_6affa54b9ee881918d570822b6731eb6>

# 1. ELF and linker internals

We'll study this using **Linux x86-64, GCC, GNU Binutils, and the System V AMD64 ABI**. The commands are suitable for a typical Ubuntu environment.

The goal is to understand what happens between:

```c
int result = add(10, 20);
```

and the CPU actually being able to execute the call to `add`.

By the end, you should understand how a compiler produces object files, how the linker connects references to definitions, why relocation is necessary, and how the dynamic loader uses the GOT and PLT to connect a program to shared libraries.

There are two distinct linking stages to keep in mind:

- **Static linking (build time):** the linker combines object files, resolves references it can resolve, and creates an executable or shared library.
- **Dynamic linking (load/run time):** the dynamic loader maps shared libraries and resolves references that must be connected at runtime.

ELF is the file format used to represent these objects. It is not just an executable format: it also describes relocatable object files, shared libraries, and core dumps. [Ubuntu Manpages](https://manpages.ubuntu.com/manpages/noble/man5/elf.5.html?utm_source=chatgpt.com)

## 1.1 The big picture

Consider this source code:

```c
int add(int a, int b)
{
    return a + b;
}
```

The compiler can translate the function into machine instructions. But imagine that `add()` is in one source file and the code that calls it is in another.

When compiling the caller, the compiler does not yet know the final memory address of `add()`.

It can still generate the caller's machine code, leave a placeholder where the address-dependent value belongs, and record an instruction for the linker:

> There is a reference here to the symbol `add`. When you know where `add` will be, update this location appropriately.

That instruction is represented by a **relocation entry**.

The object file therefore contains more than machine code. It also contains metadata describing symbols, sections, and relocations.

The linker uses that metadata to connect the pieces.

A simplified pipeline:

```text
       main.c                    math.c
         |                         |
      Compiler                  Compiler
         |                         |
       main.o                    math.o
         |                         |
         +-----------+-------------+
                     |
                   Linker
                     |
                executable
                     |
              Dynamic loader
                     |
                Execution
```

The important distinction:

```text
Compiler:  translates source code into object code.

Linker:    connects object files and resolves references.

Loader:    maps the program and its dependencies into memory.

CPU:       executes the resulting machine instructions.
```

---

# 2. Understanding ELF itself

ELF stands for **Executable and Linkable Format**.

An ELF file has a structured binary layout. It is not simply machine instructions with a header attached.

The major components are:

```text
+--------------------------------+
| ELF Header                     |
+--------------------------------+
| Program Header Table           |
+--------------------------------+
| Section Contents               |
|                                |
| .text                          |
| .rodata                        |
| .data                          |
| .bss                           |
| .symtab                        |
| .strtab                        |
| .rela.text                     |
| .rela.data                     |
| .dynsym                        |
| .dynamic                       |
| ...                            |
+--------------------------------+
| Section Header Table            |
+--------------------------------+
```

This is conceptual. The actual order and contents vary, and some ELF files omit the section header table entirely.

There are two important ways of viewing an ELF file:

**Sections** describe information useful to linkers and development tools.

**Segments** describe how relevant parts of the file are mapped into memory for execution.

This distinction is fundamental. A linker thinks in terms of sections; the operating system's program loader primarily works with segments. [RefSpecs](https://refspecs.linuxfoundation.org/elf/elfspec.pdf?utm_source=chatgpt.com)

## 2.1 ELF file types

ELF defines several file types. The three you'll encounter most often are:

| ELF type | Name | Purpose |
|---|---|---|
| `ET_REL` | Relocatable | Object files such as `main.o` |
| `ET_EXEC` | Executable | Traditional executable |
| `ET_DYN` | Shared object | Shared library or, commonly, a PIE executable |

For example:

```bash
gcc -c main.c -o main.o
```

Produces an `ET_REL` file.

```bash
gcc -no-pie main.o -o app
```

Typically produces an `ET_EXEC` file on Linux.

```bash
gcc -fPIC -shared library.c -o libexample.so
```

Produces an `ET_DYN` file.

One detail to remember: a position-independent executable (PIE) is also generally `ET_DYN`. Therefore, seeing `ET_DYN` does not automatically mean you are looking at a shared library.

## 2.2 ELF header

Every ELF file begins with an ELF header.

Inspect one:

```bash
readelf -h main.o
```

You'll see fields such as:

```text
Class:                             ELF64
Data:                              2's complement, little endian
Type:                              REL (Relocatable file)
Machine:                           Advanced Micro Devices X86-64
Entry point address:               0x0
```

What do these mean?

| Field | Meaning |
|---|---|
| Class | Whether the file uses the ELF32 or ELF64 format |
| Data | Byte order |
| Type | Relocatable, executable, shared object, etc. |
| Machine | Target architecture |
| Entry point | Address at which execution starts, when applicable |
| Program header offset | Where the program header table is located |
| Section header offset | Where the section header table is located |

For x86-64, a typical ELF file uses:

```text
ELFCLASS64
ELFDATA2LSB
EM_X86_64
```

The header also stores offsets and entry sizes that tell tools where to find the program and section header tables. [Ubuntu Manpages](https://manpages.ubuntu.com/manpages/noble/man5/elf.5.html?utm_source=chatgpt.com)

## 2.3 Sections: the linker-oriented view

Let's examine common ELF sections.

| Section | What it contains |
|---|---|
| `.text` | Machine instructions |
| `.rodata` | Read-only data, often string literals and constants |
| `.data` | Initialized writable global and static data |
| `.bss` | Zero-initialized or uninitialized global and static data |
| `.symtab` | General symbol table |
| `.strtab` | Strings used by the general symbol table |
| `.dynsym` | Dynamic symbol table |
| `.dynstr` | Strings used by dynamic symbols |
| `.rela.text` | Relocation entries associated with `.text` |
| `.rela.data` | Relocation entries associated with `.data` |
| `.rela.plt` | Relocations associated with PLT calls |
| `.plt` | Procedure Linkage Table code |
| `.got` | Global Offset Table |
| `.got.plt` | GOT entries used by PLT machinery on common GNU/Linux layouts |
| `.dynamic` | Dynamic-linking metadata |
| `.interp` | Dynamic-loader path, when present |
| `.eh_frame` | Unwinding information |

Not every object or executable contains every section.

Inspect the sections:

```bash
readelf -S main.o
```

For more information:

```bash
readelf -SW main.o
```

The second command displays section details in a wider format.

Important: `.bss` is commonly marked as `SHT_NOBITS`. It occupies memory when the program is loaded, but it does not require the corresponding zero-filled bytes to occupy space in the executable file.

## 2.4 Sections versus segments

Imagine an executable containing:

```text
.text
.rodata
.data
.bss
```

The program loader does not necessarily map each section independently.

Instead, the linker groups appropriate sections into loadable segments.

For instance, an executable might contain:

```text
LOAD segment:
    .text
    .plt
    .rodata

LOAD segment:
    .data
    .bss
    .got
```

The exact grouping is determined by the linker script and platform conventions.

Inspect segments:

```bash
readelf -l app
```

Look for:

```text
LOAD
INTERP
DYNAMIC
GNU_STACK
GNU_RELRO
```

A `PT_LOAD` segment describes bytes to be mapped into the process image. Its `p_filesz` tells you how much content comes from the file, while `p_memsz` tells you how much memory the segment occupies. If `p_memsz` is larger, the extra memory is zero-filled. This is one reason `.bss` need not occupy equivalent space in the file. [RefSpecs](https://refspecs.linuxfoundation.org/elf/elfspec.pdf?utm_source=chatgpt.com)

**Mental model:**

```text
Sections  -> how the file's contents are organized.

Segments  -> how the contents are mapped for execution.
```

---

# 3. Symbols: names that connect code

This is the most important concept before understanding the linker.

Consider two source files.

`main.c`:

```c
int add(int, int);

int main(void)
{
    return add(10, 20);
}
```

`math.c`:

```c
int add(int a, int b)
{
    return a + b;
}
```

The compiler processes these files separately.

When it compiles `main.c`, it knows that a function named `add` exists because of the declaration:

```c
int add(int, int);
```

But it does not know its address.

When it compiles `math.c`, it knows that it is defining `add`, but it does not know where the final executable will place it.

The name `add` is a **symbol**.

A symbol is an entry in an ELF symbol table that describes an entity such as a function, variable, or section.

## 3.1 The ELF symbol structure

In ELF64, a symbol entry is represented by a structure conceptually like this:

```c
typedef struct {
    Elf64_Word    st_name;
    unsigned char st_info;
    unsigned char st_other;
    Elf64_Half    st_shndx;
    Elf64_Addr    st_value;
    Elf64_Xword   st_size;
} Elf64_Sym;
```

Let's understand each field.

| Field | Meaning |
|---|---|
| `st_name` | Offset of the symbol's name in a string table |
| `st_info` | Symbol type and binding |
| `st_other` | Visibility information |
| `st_shndx` | Section index associated with the symbol |
| `st_value` | Symbol's value, often an address or section-relative offset |
| `st_size` | Size of the symbol, if known |

The subtle point is `st_value`.

For a symbol in a relocatable object file, it commonly represents an offset within its associated section. It is not necessarily the final virtual address.

For a symbol in an executable or shared object, it generally represents a virtual address, subject to the ELF file type and symbol semantics.

## 3.2 Defined versus undefined symbols

When we compile `main.c`, the object file needs `add`, but does not define it.

So its symbol table contains an undefined symbol.

Conceptually:

```text
Symbol       Section       Meaning
----------------------------------------
main         .text         Defined here
add          UND           Defined elsewhere
```

When we compile `math.c`:

```text
Symbol       Section       Meaning
----------------------------------------
add          .text         Defined here
```

`UND` means undefined.

It is not necessarily an error. It means the symbol needs to be resolved by a later linking stage.

Inspect symbols using:

```bash
nm main.o
nm math.o
```

You might see output resembling:

```text
                 U add
0000000000000000 T main
```

And:

```text
0000000000000000 T add
```

The letters matter:

| `nm` letter | Meaning |
|---|---|
| `U` | Undefined symbol |
| `T` | Symbol in a text/code section |
| `D` | Initialized data |
| `B` | BSS |
| `R` | Read-only data |
| `W` | Weak symbol |
| `A` | Absolute symbol |
| `t`, `d`, `b` | Usually corresponding local symbols |

You can inspect the full symbol entries with:

```bash
readelf -Ws main.o
```

The `-W` option avoids truncating long output.

## 3.3 Local, global, and weak symbols

ELF symbol binding determines how symbols participate in linking.

### Local symbols

A local symbol is visible only within its object file.

Example:

```c
static int internal_counter = 10;
```

The `static` keyword at file scope gives this variable internal linkage in C.

Another source file cannot link against it by referencing the name `internal_counter`.

### Global symbols

A global symbol can be referenced from other object files.

Example:

```c
int counter = 10;
```

A different source file can declare:

```c
extern int counter;
```

and refer to the same variable.

### Weak symbols

A weak symbol provides a definition that can be overridden by an appropriate stronger definition.

For example:

```c
__attribute__((weak))
int get_value(void)
{
    return 1;
}
```

Another object file can provide a strong definition of `get_value`.

The linker generally prefers the strong definition over the weak one.

Weak symbols are useful in optional implementations and default handlers, but their precise behaviour can depend on the link environment and dynamic-linking rules.

## 3.4 Symbol visibility

ELF also supports symbol visibility.

The common visibility values are:

| Visibility | General meaning |
|---|---|
| `DEFAULT` | Normal visibility; can be externally visible and potentially preemptible |
| `HIDDEN` | Not available for reference from outside the defining component |
| `PROTECTED` | Externally visible, but references within the defining component bind to its own definition |
| `INTERNAL` | Processor-specific restrictions; rarely used directly in ordinary application code |

You can create a hidden function in GCC:

```c
__attribute__((visibility("hidden")))
int internal_function(void)
{
    return 42;
}
```

Why does this matter?

Because symbol visibility affects which definitions the linker and dynamic loader can consider when resolving references. It can also allow the linker to make more direct calls or accesses because the definition cannot be interposed from another shared object.

## 3.5 `.symtab` versus `.dynsym`

ELF commonly has two symbol tables:

**`.symtab`**

The general symbol table, useful to linkers and debugging tools. It often includes local symbols, global symbols, and other information.

**`.dynsym`**

The dynamic symbol table, containing symbols needed for dynamic linking.

The executable can still run after the ordinary `.symtab` has been stripped, because the dynamic linker uses the dynamic symbol information it needs.

Inspect them:

```bash
readelf -Ws app
readelf --dyn-syms -W app
```

The distinction is important:

```text
.symtab  -> general linking/tooling symbol information

.dynsym  -> symbols participating in dynamic linking
```

---

# 4. Symbol resolution: how the linker finds definitions

Now we reach the linker's central job.

Suppose:

```text
main.o:
    main
    reference to add

math.o:
    definition of add
```

The linker must connect the undefined reference in `main.o` to the definition in `math.o`.

Conceptually:

```text
main.o                      math.o
+----------------+          +----------------+
| main           |          | add            |
|                |          |                |
| call add       | -------->| definition     |
|                |          |                |
+----------------+          +----------------+
                Linker
                   |
                   v
              executable
```

The linker performs several related operations:

1. Reads the input object files.
2. Reads their symbol tables.
3. Determines which definitions satisfy which references.
4. Combines the relevant input sections.
5. Assigns addresses or offsets.
6. Applies relocations where possible.
7. Produces the output ELF file.

## 4.1 Multiple definitions

Consider:

`a.c`:

```c
int value = 10;
```

`b.c`:

```c
int value = 20;
```

Both files define a strong global symbol named `value`.

When linked together, this typically causes a multiple-definition error.

For example:

```bash
gcc -c a.c -o a.o
gcc -c b.c -o b.o
gcc a.o b.o -o app
```

You should get an error indicating that `value` is defined multiple times.

Why?

Because the linker has two strong global definitions of the same symbol and no general rule that tells it which one is intended.

## 4.2 Static library resolution

A static library, usually named something like:

```text
libmath.a
```

is not a single executable. It is an archive containing object files.

Create one using:

```bash
ar rcs libmath.a math.o
```

Link it:

```bash
gcc main.o -L. -lmath -o app
```

The linker generally extracts archive members when they satisfy unresolved references.

This is different from blindly copying every object file in the archive into the executable.

### Why command order matters

This works:

```bash
gcc main.o -lmath -o app
```

This can fail:

```bash
gcc -lmath main.o -o app
```

With traditional Unix archive-processing semantics, the linker processes inputs in command-line order. When it encounters the archive, it considers the unresolved symbols known at that point.

If `main.o` has not yet introduced the unresolved reference to `add`, the linker might not extract the archive member containing `add`.

This is a fundamental practical linker rule. GCC documents that the order of object files and libraries affects library searching. [gcc.gnu.org](https://gcc.gnu.org/onlinedocs/gcc/Link-Options.html?utm_source=chatgpt.com)

For circular archive dependencies, linkers also support grouping:

```bash
gcc main.o \
    -Wl,--start-group -lfirst -lsecond -Wl,--end-group \
    -o app
```

The group causes the linker to search the archives repeatedly until no more required members are extracted.

---

# 5. Relocation: fixing address-dependent references

Now for the most important concept in this entire topic.

**Relocation is the process of modifying particular locations in machine code or data so that references point to the correct addresses.**

Why is it needed?

Suppose the compiler generates this conceptual instruction:

```asm
call add
```

A real x86-64 direct near call uses a relative displacement, not a full 64-bit address.

The instruction needs a displacement that depends on where `add` ends up.

But when the compiler creates `main.o`, the final location of `add` is not yet known.

So the object file contains:

1. The machine-code instruction.
2. A placeholder value in the instruction.
3. A relocation entry identifying what must be fixed.

That is relocation.

## 5.1 ELF relocation entries

For x86-64 ELF, a common relocation entry has this structure:

```c
typedef struct {
    Elf64_Addr   r_offset;
    Elf64_Xword  r_info;
    Elf64_Sxword r_addend;
} Elf64_Rela;
```

Its three fields are:

| Field | Meaning |
|---|---|
| `r_offset` | Location to modify |
| `r_info` | Symbol-table index and relocation type |
| `r_addend` | Explicit constant addend |

The x86-64 System V ABI uses `Elf64_Rela` entries with explicit addends. [RefSpecs](https://refspecs.linuxfoundation.org/elf/x86_64-SysV-psABI.pdf?utm_source=chatgpt.com)

### Example

A relocation entry might conceptually mean:

```text
At offset 0x15 in .text:

    Find symbol add.

    Calculate the correct relative displacement.

    Write that value into the instruction.
```

This is not simply a note saying the program uses `add`. It tells the linker what calculation to perform and where to place the result.

## 5.2 The relocation formula

For x86-64, several common relocation types use these symbols:

| Symbol | Meaning |
|---|---|
| `S` | Address/value of the referenced symbol |
| `A` | Addend |
| `P` | Address of the relocation field |
| `B` | Base address where a shared object is loaded |
| `G` | Offset of the symbol's entry in the GOT |
| `GOT` | Address of the GOT |
| `L` | Address of the relevant PLT entry |

Some important x86-64 relocation types:

| Relocation | Calculation | General purpose |
|---|---|---|
| `R_X86_64_64` | `S + A` | Absolute 64-bit address/value |
| `R_X86_64_PC32` | `S + A - P` | 32-bit PC-relative reference |
| `R_X86_64_PLT32` | `L + A - P` | PC-relative call/jump through PLT |
| `R_X86_64_GOTPCREL` | `G + GOT + A - P` | PC-relative reference to a GOT entry |
| `R_X86_64_RELATIVE` | `B + A` | Runtime base-relative relocation |
| `R_X86_64_GLOB_DAT` | `S` | Populate a GOT entry with a symbol address |
| `R_X86_64_JUMP_SLOT` | `S` | Resolve a function's PLT-associated GOT slot |

These calculations are defined by the x86-64 ABI. [RefSpecs](https://refspecs.linuxfoundation.org/elf/x86_64-SysV-psABI.pdf?utm_source=chatgpt.com)

The first thing to understand is the difference between absolute and relative addressing.

### Absolute relocation

Suppose a pointer must contain the address of `add`.

The linker can calculate:

```text
value = S + A
```

where `S` is the symbol's address and `A` is the addend.

### PC-relative relocation

For a relative call, the value is calculated using:

```text
value = S + A - P
```

The idea is:

```text
displacement = target address - relocation-field address
```

There is an important machine-code detail here: the relocation field is not necessarily the address of the next instruction. For x86-64 calls, the instruction's encoded displacement is relative to the instruction pointer after the complete instruction. The assembler's addend accounts for that difference.

This is why relocation addends can look unintuitive when inspecting raw output.

## 5.3 Why relocation entries are attached to sections

A relocatable object file might contain:

```text
.rela.text
.rela.data
.rela.rodata
```

These are relocation sections.

For example, `.rela.text` contains relocation entries associated with code.

Inspect them:

```bash
readelf -r main.o
```

For both relocations and the actual instructions:

```bash
objdump -dr -Mintel main.o
```

The `-r` option in `objdump` displays relocation information alongside disassembled instructions.

You may see something like:

```text
call ...
R_X86_64_PLT32    add - 4
```

That is powerful evidence:

- The machine instruction contains a placeholder displacement.
- The relocation identifies the intended symbol.
- The linker must calculate the appropriate value.
- The `-4` is an explicit addend associated with the instruction encoding.

## 5.4 Static relocation versus dynamic relocation

There are two broad situations.

**Static relocation:** performed by the static linker while creating an executable or shared object.

For example, the linker knows where `add` is in the final executable and can patch a call instruction.

**Dynamic relocation:** performed by the dynamic loader when the program is loaded or when a function is first called.

For example, the address of a function in a shared library may not be known until the library is loaded.

The static linker therefore leaves dynamic relocation information for the loader to process.

This distinction leads directly to the GOT and PLT.

---

# 6. Why do we need the GOT?

GOT stands for **Global Offset Table**.

First, consider position-independent code.

Modern Linux executables and shared libraries are commonly built to work at different virtual addresses between executions. This is important for address-space layout randomization (ASLR) and for sharing the same library code between processes.

Suppose a shared library contains:

```c
int global_value = 100;

int get_value(void)
{
    return global_value;
}
```

The library does not know its final memory address when it is compiled.

It needs a way to access `global_value` without hardcoding one absolute process address into its machine code.

The GOT provides that indirection.

Conceptually:

```text
                 Machine code
                      |
                      | PC-relative access
                      v
                +-----------+
                |    GOT    |
                +-----------+
                | address   |
                | of        |
                | global_   |
                | value     |
                +-----------+
                      |
                      v
                global_value
```

The code can locate a GOT entry using a position-independent reference. The GOT entry then contains the address needed at runtime.

The key idea:

> The code refers to a nearby table entry; the table entry contains the actual address.

The ABI describes the GOT as a table of 64-bit addresses for x86-64. [RefSpecs](https://refspecs.linuxfoundation.org/elf/x86_64-SysV-psABI.pdf?utm_source=chatgpt.com)

## 6.1 Why not put absolute addresses directly in `.text`?

Because `.text` is machine code and is ideally shareable and executable without needing to be modified for each process.

Imagine a library loaded by 100 different processes:

```text
Process A: libexample.so at address 0x70000000
Process B: libexample.so at address 0x71000000
Process C: libexample.so at address 0x72000000
```

The actual address of a global symbol may differ between processes.

If code contained a hardcoded absolute address, it would need modification for each process. That would undermine position independence and code sharing.

Instead:

- the code remains position-independent;
- the GOT contains process-specific address values;
- the dynamic loader updates the GOT as needed.

## 6.2 `.got` and `.got.plt`

On common GNU/Linux x86-64 layouts, you will see:

```text
.got
.got.plt
```

Their uses are related but distinct:

- `.got` contains entries used for various address references.
- `.got.plt` contains entries associated with the PLT's function-call mechanism.

Do not assume every linker will produce these exact section boundaries or names. Section layout and PLT implementation can vary.

---

# 7. What is the PLT?

PLT stands for **Procedure Linkage Table**.

It is used for calls to functions whose final addresses may need to be resolved dynamically.

For example:

```c
#include <stdio.h>

int main(void)
{
    printf("Hello\n");
    return 0;
}
```

Your executable usually does not contain the implementation of `printf`. It refers to a function provided by the C library.

The executable therefore needs a way to transfer control to the correct implementation when it runs.

The PLT provides a code-level entry point for that transfer.

Conceptually:

```text
                 Your program
                      |
                      | call printf@plt
                      v
                +-----------+
                |    PLT    |
                +-----------+
                      |
                      | indirect jump
                      v
                +-----------+
                |    GOT    |
                +-----------+
                      |
                      | address of printf
                      v
                +-----------+
                |  libc.so  |
                |  printf   |
                +-----------+
```

The PLT is code. The GOT is data.

The x86-64 ABI describes the PLT as a way to redirect position-independent function calls to absolute destinations through GOT entries. [RefSpecs](https://refspecs.linuxfoundation.org/elf/x86_64-SysV-psABI.pdf?utm_source=chatgpt.com)

## 7.1 Lazy binding

A traditional PLT arrangement can use lazy binding.

This means the dynamic loader does not necessarily resolve every external function immediately.

Suppose your program calls:

```c
printf("First\n");
puts("Second");
exit(0);
```

If lazy binding is enabled:

1. The program calls the PLT entry for `printf`.
2. The corresponding GOT slot initially points back into the PLT resolver path.
3. The PLT transfers control to the dynamic loader.
4. The loader finds the actual `printf` implementation.
5. The loader writes the resolved address into the GOT slot.
6. Execution continues in `printf`.
7. Later calls can jump through the now-resolved GOT slot directly.

The first call incurs symbol-resolution work. Subsequent calls normally do not repeat that resolution.

Conceptually:

**Before resolution:**

```text
printf@plt
    |
    v
GOT slot
    |
    v
PLT resolver path
    |
    v
Dynamic linker
```

**After resolution:**

```text
printf@plt
    |
    v
GOT slot
    |
    v
actual printf address in libc
```

This is why the dynamic relocation type `R_X86_64_JUMP_SLOT` is associated with PLT function binding.

## 7.2 Eager binding

Lazy binding is not mandatory.

You can request eager binding:

```bash
gcc main.o -Wl,-z,now -o app
```

Or run an existing compatible executable with:

```bash
LD_BIND_NOW=1 ./app
```

With eager binding, the dynamic loader resolves the relevant PLT relocations before transferring control to the program.

That can make startup more expensive, but it avoids lazy resolution during later function calls.

## 7.3 The relationship among symbols, relocations, GOT, and PLT

Put the ideas together:

```text
Symbol:
    printf
      |
      v
Relocation:
    This call needs printf.
      |
      v
PLT:
    Entry point for the external function call.
      |
      v
GOT:
    Contains or receives the resolved address.
      |
      v
Dynamic loader:
    Finds the correct definition and updates the GOT.
      |
      v
libc:
    Actual printf implementation.
```

This is the core mechanism that makes dynamically linked function calls work.

## 7.4 One nuance: not every external call uses the PLT

Compilers and linkers can use different code-generation and linking strategies.

For example, GCC's:

```bash
-fno-plt
```

can generate indirect calls through GOT entries instead of conventional PLT calls for external functions.

Also, modern toolchains may produce sections such as:

```text
.plt
.plt.got
.plt.sec
.got
.got.plt
```

Do not assume that the exact disassembly or PLT layout from one machine will match another.

The underlying concepts—symbol references, relocations, GOT indirection, and dynamic symbol resolution—remain the important part.

---

# 8. Dynamic linking: connecting to shared libraries

A shared library is normally an ELF `ET_DYN` object.

For example:

```text
libc.so.6
libm.so.6
libpthread.so.0
```

When you compile a program like:

```c
#include <stdio.h>

int main(void)
{
    printf("Hello\n");
    return 0;
}
```

the executable generally does not contain all of glibc's implementation code.

Instead, it records a dependency on the C library.

Inspect the dynamic section:

```bash
readelf -d app
```

You may see:

```text
NEEDED               Shared library: [libc.so.6]
```

This entry is represented by a dynamic tag called `DT_NEEDED`.

The `.dynamic` section contains the metadata the dynamic loader uses to find dependencies, symbol tables, relocation tables, and other linking information. [Ubuntu Manpages](https://manpages.ubuntu.com/manpages/noble/man5/elf.5.html?utm_source=chatgpt.com)

## 8.1 The dynamic loader

On a typical x86-64 Linux system, the executable's `PT_INTERP` segment identifies the dynamic loader.

A common path is:

```text
/lib64/ld-linux-x86-64.so.2
```

Inspect it:

```bash
readelf -l app
```

Look for:

```text
INTERP
```

You can also use:

```bash
readelf -l app | grep -A2 INTERP
```

The dynamic loader is responsible for mapping required shared libraries and applying dynamic relocations before the program reaches its normal execution flow.

A simplified startup process:

```text
execve()
   |
   v
Linux kernel reads ELF metadata
   |
   v
Kernel maps the executable's loadable segments
   |
   v
Kernel identifies the ELF interpreter
   |
   v
Dynamic loader starts
   |
   v
Dynamic loader maps shared libraries
   |
   v
Dynamic relocations are processed
   |
   v
Control eventually reaches program startup code
   |
   v
main()
```

We'll study the exact startup sequence in the separate process-startup topic.

## 8.2 Symbol lookup at runtime

Suppose your executable references `printf`.

The dynamic loader must find the right definition.

It examines the dynamic symbol tables of the objects in the applicable symbol lookup scope.

This involves:

- symbol names;
- symbol binding and visibility;
- shared-object dependencies;
- symbol version information, where applicable;
- lookup scope and symbol-preemption rules.

One interesting consequence is **symbol interposition**.

A shared library can sometimes provide a definition of a symbol that takes precedence over another definition, depending on the lookup scope and visibility rules.

This is one reason a linker cannot always simply replace every external reference with one fixed absolute address during the initial static-link stage.

## 8.3 Useful dynamic-linking commands

Show dynamic dependencies:

```bash
ldd ./app
```

Show dynamic-section entries:

```bash
readelf -d ./app
```

Show dynamic symbols:

```bash
readelf --dyn-syms -W ./app
```

Show dynamic relocations:

```bash
readelf -r ./app
```

Show loader activity:

```bash
LD_DEBUG=libs,bindings ./app
```

`LD_DEBUG` is particularly useful for observing library loading and symbol binding. It is a glibc dynamic-loader debugging facility, not a generic feature guaranteed by every ELF implementation.

---

# 9. Linker security: RELRO and the GOT

There is one more important concept worth understanding before the lab.

The GOT often needs to be writable while dynamic relocations are being applied.

But after those relocations have been processed, many GOT entries do not need to remain writable.

This is where **RELRO** comes in.

RELRO means **Relocation Read-Only**.

A linker can arrange for certain relocation-related memory regions to become read-only after the loader has completed the necessary relocations.

There are two commonly discussed configurations.

**Partial RELRO:**

```bash
-Wl,-z,relro
```

Some relocation-related regions are protected after relocation.

**Full RELRO:**

```bash
-Wl,-z,relro,-z,now
```

Eager binding resolves PLT entries at startup, allowing the relevant GOT areas to become read-only afterward.

Why does this matter?

Because an attacker who can overwrite writable function-pointer locations may be able to redirect control flow. Making relocation-related tables read-only reduces that attack surface.

Inspect the result:

```bash
readelf -l app
readelf -d app
```

Look for:

```text
GNU_RELRO
```

and dynamic flags associated with eager binding.

**Key relationship:**

```text
Lazy binding:
    Some GOT entries must remain writable for later resolution.

Eager binding:
    Resolve first, then protect the relevant relocation data.
```

This is one reason full RELRO is a common executable-hardening option.

---

# 10. Hands-on lab: observe the linker doing its work

Now we will prove these concepts using actual ELF files.

We will create two C files, compile them separately, inspect their symbols and relocations, link them into an executable, then repeat the experiment using a shared library.

You will need:

- `gcc`
- `binutils` (`readelf`, `objdump`, `nm`, `ar`)
- Optionally, `gdb`

Check the tools:

```bash
gcc --version
readelf --version
objdump --version
nm --version
```

On Ubuntu, install the tools if necessary:

```bash
sudo apt update
sudo apt install build-essential binutils gdb
```

Create a working directory:

```bash
mkdir -p ~/elf-linker-lab
cd ~/elf-linker-lab
```

## Lab A — Two source files, two object files

### Step 1: Write the source code

Create `main.c`:

```c
#include <stdio.h>

/* These are defined in another source file. */
extern int bias;
int add_with_bias(int a, int b);

int main(void)
{
    int result = add_with_bias(10, 20);

    printf("bias = %d\n", bias);
    printf("result = %d\n", result);

    return 0;
}
```

Create `calc.c`:

```c
int bias = 7;

int add_with_bias(int a, int b)
{
    return a + b + bias;
}
```

Our expected output is:

```text
bias = 7
result = 37
```

Why 37?

```text
10 + 20 + bias
10 + 20 + 7
       = 37
```

### Step 2: Compile without linking

Compile each file separately:

```bash
gcc -std=c17 -Wall -Wextra -Wpedantic \
    -O0 -g -fno-pie -c main.c -o main.o

gcc -std=c17 -Wall -Wextra -Wpedantic \
    -O0 -g -fno-pie -c calc.c -o calc.o
```

Understand the options:

| Option | Purpose |
|---|---|
| `-std=c17` | Use the C17 language standard |
| `-Wall -Wextra -Wpedantic` | Enable useful compiler warnings |
| `-O0` | Disable normal optimization |
| `-g` | Include debugging information |
| `-fno-pie` | Generate non-PIE code for this experiment |
| `-c` | Compile but do not link |
| `-o` | Choose the output filename |

We deliberately use `-O0` so the compiler does less transformation of our code. We also use non-PIE code in this first experiment to make some relocation results easier to understand.

Check the file types:

```bash
file main.o calc.o
```

Expected:

```text
main.o: ELF 64-bit LSB relocatable ...
calc.o: ELF 64-bit LSB relocatable ...
```

We've created two separate ELF relocatable object files.

### Step 3: Inspect the ELF headers

Run:

```bash
readelf -h main.o
```

Look for:

```text
Type: REL (Relocatable file)
Machine: Advanced Micro Devices X86-64
```

Now inspect the sections:

```bash
readelf -SW main.o
```

You should find sections such as:

```text
.text
.data
.rodata
.rela.text
.symtab
.strtab
.shstrtab
```

You may also see debugging sections because we used `-g`.

Question: Why does `main.o` have `.rela.text`?

Because some addresses and references in the generated instructions cannot be finalized until linking.

### Step 4: Inspect the symbols

Run:

```bash
nm main.o
```

Look for symbols resembling:

```text
                 U add_with_bias
                 U bias
                 U printf
0000000000000000 T main
```

The exact output may contain additional symbols and different addresses.

Now:

```bash
nm calc.o
```

Look for:

```text
0000000000000000 T add_with_bias
0000000000000000 D bias
```

Notice:

```text
main.o:
    U add_with_bias

calc.o:
    T add_with_bias
```

This is our first direct observation of symbol resolution.

`main.o` needs `add_with_bias`.

`calc.o` provides `add_with_bias`.

The linker will connect those two references.

For more detail:

```bash
readelf -Ws main.o
readelf -Ws calc.o
```

Look at the symbol columns for:

- `Bind`
- `Type`
- `Ndx`
- `Name`

The `Ndx` column tells you which section contains a defined symbol. An undefined symbol will show `UND`.

### Step 5: Inspect relocations

Run:

```bash
readelf -r main.o
```

You should find relocation entries associated with references to:

```text
add_with_bias
bias
printf
```

Now display machine instructions and relocations together:

```bash
objdump -dr -Mintel main.o
```

This is one of the most useful commands in the entire lab.

Find the instruction that calls `add_with_bias`.

You should see a call instruction with a relocation entry referring to `add_with_bias`, typically using `R_X86_64_PLT32`.

You may also see a relocation for `bias`, often `R_X86_64_PC32` in this non-PIE experiment.

Why is the call relocation necessary?

Because `main.o` does not yet know where `add_with_bias` will be located in the final executable.

The compiler has left the information needed for the linker to calculate it.

### Step 6: Link the object files

Now link them:

```bash
gcc -no-pie -o app-static-link main.o calc.o
```

Run:

```bash
./app-static-link
```

Expected:

```text
bias = 7
result = 37
```

We have now resolved the references between the two object files.

Inspect the resulting executable:

```bash
file app-static-link
readelf -h app-static-link
nm app-static-link | grep -E 'main|add_with_bias|bias'
```

You should now see definitions for `main`, `add_with_bias`, and `bias`.

Inspect the relocations:

```bash
readelf -r app-static-link
```

The relocations needed to connect `main` and `calc` have been applied by the static linker. You should no longer find those same unresolved references as ordinary link-time relocations.

However, you may still see dynamic relocations for things such as `printf`, because the executable dynamically uses the C library.

This is an important distinction: **linking object files into an executable does not mean every external library function has been copied into that executable.**

### Step 7: Observe the final machine code

Run:

```bash
objdump -d -Mintel --disassemble=main app-static-link
```

Then:

```bash
objdump -d -Mintel --disassemble=add_with_bias app-static-link
```

Compare them with:

```bash
objdump -dr -Mintel main.o
objdump -dr -Mintel calc.o
```

You are observing the transformation:

```text
Object files:
    References may still need relocation.

Final executable:
    References between the linked object files have been resolved.
```

This completes the first experiment.

---

## Lab B — Static library and linker ordering

Now let's understand why library order matters.

Create a static library:

```bash
ar rcs libcalc.a calc.o
```

Inspect it:

```bash
file libcalc.a
ar t libcalc.a
```

The archive contains the object file `calc.o`.

Link it:

```bash
gcc -no-pie -o app-archive main.o -L. -lcalc
```

Run:

```bash
./app-archive
```

It should work.

Now deliberately reverse the order:

```bash
gcc -no-pie -o app-bad -L. -lcalc main.o
```

This will typically fail with an undefined-reference error for `add_with_bias`.

Why?

The linker sees the archive before it sees `main.o`.

At that moment, it has not yet encountered the unresolved reference to `add_with_bias`. Under the usual archive-search rules, it therefore may not extract `calc.o` from `libcalc.a`.

When it later processes `main.o`, the reference appears—but the archive has already been processed.

The working order is:

```text
main.o -> introduces unresolved add_with_bias
libcalc.a -> supplies add_with_bias
```

This is a practical demonstration of linker symbol resolution.

---

## Lab C — Build and inspect a shared library

Now we move from ordinary object-file linking to dynamic linking.

We'll build `libcalc.so` and make our executable use it at runtime.

### Step 1: Compile the library as position-independent code

```bash
gcc -std=c17 -Wall -Wextra -Wpedantic \
    -O0 -g -fPIC -c calc.c -o calc.pic.o
```

The important option is:

```text
-fPIC
```

It requests position-independent code suitable for shared libraries.

Create the shared library:

```bash
gcc -shared \
    -Wl,-soname,libcalc.so \
    -o libcalc.so calc.pic.o
```

Understand the options:

| Option | Purpose |
|---|---|
| `-shared` | Create a shared object |
| `-Wl,...` | Pass an option through GCC to the linker |
| `-soname,libcalc.so` | Set the shared library's SONAME |
| `-o` | Name the output file |

Check it:

```bash
file libcalc.so
readelf -h libcalc.so
```

You should see an ELF shared object, normally with type `DYN`.

### Step 2: Compile the executable as position-independent code

```bash
gcc -std=c17 -Wall -Wextra -Wpedantic \
    -O0 -g -fPIE -c main.c -o main.pic.o
```

Now link it against the shared library:

```bash
gcc -pie -o app-dynamic main.pic.o \
    -L. -lcalc \
    -Wl,-rpath,'$ORIGIN'
```

The key options:

- `-pie` creates a position-independent executable.
- `-L.` tells the linker to search the current directory for libraries.
- `-lcalc` requests `libcalc.so` (or another appropriate `libcalc` library).
- `-rpath,'$ORIGIN'` records a runtime library search path relative to the executable's own directory.

The single quotes are important: they prevent the shell from expanding `$ORIGIN` before the linker receives it.

Run:

```bash
./app-dynamic
```

Expected:

```text
bias = 7
result = 37
```

The executable uses `libcalc.so` rather than containing a statically linked copy of `calc.o`.

### Step 3: Verify the dependency

Run:

```bash
readelf -d app-dynamic
```

Look for:

```text
NEEDED               Shared library: [libcalc.so]
```

You should also see a `RUNPATH` entry containing `$ORIGIN`.

This confirms that the executable records a dynamic dependency on `libcalc.so`.

You can also use:

```bash
ldd ./app-dynamic
```

The output should show `libcalc.so` being found in the same directory as the executable, along with the C library and other runtime dependencies.

### Step 4: Inspect dynamic symbols

Run:

```bash
readelf --dyn-syms -W app-dynamic
```

Look for `add_with_bias`.

In the executable's dynamic symbol table, it will normally appear as undefined: the executable needs the symbol, but the definition lives in the shared library.

Now inspect the library:

```bash
readelf --dyn-syms -W libcalc.so
```

Here, `add_with_bias` should appear as a defined global function.

That is the same basic relationship we observed in the object files, but now it is being resolved through dynamic linking.

### Step 5: Inspect dynamic relocations

Run:

```bash
readelf -r app-dynamic
```

Look for relocation entries associated with:

```text
add_with_bias
bias
printf
```

The exact relocation types depend on the compiler and linker, but common examples include:

```text
R_X86_64_JUMP_SLOT
R_X86_64_GLOB_DAT
R_X86_64_RELATIVE
```

Interpret them:

| Type | What it generally does |
|---|---|
| `JUMP_SLOT` | Supports PLT function binding |
| `GLOB_DAT` | Places a resolved symbol address in a GOT entry |
| `RELATIVE` | Applies a base-address-relative relocation |

You might see a `JUMP_SLOT` relocation for `add_with_bias` or `printf`.

That is evidence that the loader may need to resolve the function address through dynamic-linking machinery.

### Step 6: Inspect the PLT

Run:

```bash
readelf -SW app-dynamic | grep -E '\.plt|\.got'
```

You may find sections like:

```text
.plt
.plt.got
.plt.sec
.got
.got.plt
```

Disassemble the PLT:

```bash
objdump -d -Mintel app-dynamic | grep -A12 -B2 'add_with_bias@plt'
```

Now inspect `main`:

```bash
objdump -d -Mintel --disassemble=main app-dynamic
```

Look for a call resembling:

```asm
call   ... <add_with_bias@plt>
```

The important observation is that the call goes through the PLT entry rather than directly to a fixed absolute address inside `libcalc.so`.

### Step 7: Watch the dynamic loader resolve symbols

Run:

```bash
LD_DEBUG=libs,bindings ./app-dynamic 2>&1 | grep -E 'libcalc|add_with_bias|printf'
```

This asks the glibc dynamic loader to show information about library loading and symbol binding.

You should see messages showing the loader finding `libcalc.so` and binding references such as `add_with_bias`.

This is especially useful because it lets you observe dynamic-linking activity rather than merely infer it from the ELF metadata.

---

## Lab D — Compare lazy and eager binding; inspect RELRO

We'll now create a second executable with eager binding and full RELRO.

Build it:

```bash
gcc -pie -o app-full-relro main.pic.o \
    -L. -lcalc \
    -Wl,-rpath,'$ORIGIN' \
    -Wl,-z,relro,-z,now
```

Inspect its program headers:

```bash
readelf -l app-full-relro | grep -A2 GNU_RELRO
```

Inspect its dynamic section:

```bash
readelf -d app-full-relro | grep -E 'BIND_NOW|FLAGS'
```

Compare the two executables:

```bash
readelf -l app-dynamic | grep GNU_RELRO
readelf -l app-full-relro | grep GNU_RELRO

readelf -d app-dynamic | grep -E 'BIND_NOW|FLAGS'
readelf -d app-full-relro | grep -E 'BIND_NOW|FLAGS'
```

The full-RELRO executable should have eager-binding metadata as well as a `GNU_RELRO` segment.

The reason this matters:

```text
Normal lazy-binding arrangement:

    Program starts
         |
         v
    Some PLT entries may remain unresolved
         |
         v
    First function call triggers resolution
         |
         v
    GOT slot is updated


Full RELRO with eager binding:

    Program starts
         |
         v
    Dynamic loader resolves required symbols
         |
         v
    Relevant relocation data becomes read-only
         |
         v
    Program starts executing
```

One practical detail: `GNU_RELRO` is a program-header feature. It describes a memory region that the loader can make read-only after relocations. It is not simply a section named `.relro`.

---

# 11. A closer look at the linker's actual work

We have seen the commands. Let's consolidate what the linker is doing internally.

## 11.1 Input sections become output sections

Suppose you have:

```text
main.o:
    .text
    .rodata
    .data

calc.o:
    .text
    .rodata
    .data
```

The linker combines compatible input sections into output sections.

Conceptually:

```text
main.o .text  --------+
                      |
calc.o .text  --------+----> executable .text

main.o .rodata -------+
                      |
calc.o .rodata -------+----> executable .rodata

main.o .data  --------+
                      |
calc.o .data  --------+----> executable .data
```

The linker decides the layout and addresses of those output sections.

This is influenced by a **linker script**.

## 11.2 What is a linker script?

A linker script describes how input sections should be arranged into the output file.

It can specify:

- Output section ordering.
- Memory addresses and alignment.
- Which input sections belong to each output section.
- Segment layout.
- Special symbols and other linker-defined properties.

Inspect the default linker script used by GNU `ld`:

```bash
ld --verbose
```

The output is long. You can save it:

```bash
ld --verbose > default-linker-script.txt
```

Then inspect:

```bash
less default-linker-script.txt
```

Look for commands such as:

```text
SECTIONS
{
    .text : { ... }
    .rodata : { ... }
    .data : { ... }
    .bss : { ... }
}
```

This is where you can begin to see how object-file sections are arranged into the final executable.

## 11.3 What does GCC do versus what does `ld` do?

When you run:

```bash
gcc main.o calc.o -o app
```

GCC is acting as a **compiler driver**.

It coordinates the build and invokes the linker with the necessary startup objects, library paths, runtime libraries, and other options.

The linker itself is usually GNU `ld` on a conventional Ubuntu GCC setup, though other linkers such as LLVM `lld` can be used.

To see the commands GCC would execute:

```bash
gcc -### main.o calc.o -o app
```

To ask GCC to show the commands as they run:

```bash
gcc -v main.o calc.o -o app
```

This helps explain why invoking `ld` directly is often more complicated than invoking `gcc`: the GCC driver normally supplies important runtime and system-library details.

## 11.4 What happens to a relocation during linking?

Return to this conceptual object-file instruction:

```asm
call add_with_bias
```

And its relocation:

```text
R_X86_64_PLT32 add_with_bias - 4
```

The linker examines the symbol.

If the definition is inside an object file being linked into the executable, and the linker can bind the reference locally, it can usually calculate the final relative displacement and patch the instruction.

If the function is supplied by a shared library, the final address is not generally known at static-link time. The linker arranges the necessary dynamic-linking mechanism, commonly a PLT entry and associated dynamic relocation.

One subtlety: `R_X86_64_PLT32` means the reference is suitable for PLT-based resolution. It does **not** guarantee that the final executable will contain a PLT call for that particular reference. The linker may resolve a locally bound function directly.

## 11.5 Why are there still unresolved symbols in a final executable?

Because a dynamically linked executable often intentionally retains references to shared-library symbols.

For example:

```text
app:
    main            defined
    add_with_bias   defined or dynamically referenced
    printf          dynamically referenced

libc:
    printf          defined
```

The dynamic loader finishes the necessary connections when the process is loaded.

That is not a failed or incomplete link. It is the intended operation of dynamic linking.

---

# 12. What you should be able to explain after this lab

Try answering these without looking back:

1. Why does `main.o` contain an undefined reference to `add_with_bias`?
2. What is the difference between a symbol and a relocation entry?
3. Why does a relocatable object file need relocation information?
4. What do `S`, `A`, and `P` mean in `R_X86_64_PC32`?
5. Why does a shared library need position-independent code?
6. What problem does the GOT solve?
7. What problem does the PLT solve?
8. Why might a function's first call invoke the dynamic loader?
9. What does `R_X86_64_JUMP_SLOT` represent?
10. Why can a final executable still have undefined symbols?
11. What is the difference between `.symtab` and `.dynsym`?
12. Why can changing the order of `main.o` and `-lcalc` break a static-library link?
13. What does `PT_LOAD` describe, and how is it different from a section?
14. What is the relationship between eager binding and full RELRO?

If you can answer these and explain the evidence you found in `readelf`, `nm`, and `objdump`, you have a solid working understanding of the central ELF linking mechanisms.

---

# 13. Important distinctions to remember

A few concepts are easy to confuse, so keep these separate.

| Concept | What it actually means |
|---|---|
| Object file (`.o`) | Compiled code and metadata that may still require linking and relocation |
| Static library (`.a`) | An archive of object files |
| Shared library (`.so`) | An ELF object designed for dynamic linking |
| Static linker (`ld`) | Connects object files and creates executables or shared libraries |
| Dynamic linker (`ld-linux`) | Loads shared objects and resolves runtime references |
| Symbol | An identifier for a function, variable, or other ELF entity |
| Relocation | An instruction for fixing an address-dependent reference |
| GOT | A table of addresses used for indirection |
| PLT | Code entries used for certain external function calls |

**One important clarification about our first experiment:** `app-static-link` is statically linked with respect to `main.o` and `calc.o`, but it is not necessarily a fully statically linked executable. It still normally depends on the dynamically linked C library. Fully static linking is a separate operation, typically requested with `-static`.

## 14. Your essential command reference

These are the commands worth becoming comfortable with:

| Command | What to investigate |
|---|---|
| `file app` | Identify the binary format |
| `readelf -h app` | ELF header |
| `readelf -S app` | Sections |
| `readelf -l app` | Segments and program headers |
| `readelf -Ws app` | Symbol table |
| `readelf --dyn-syms -W app` | Dynamic symbols |
| `readelf -r app` | Relocations |
| `readelf -d app` | Dynamic-linking metadata |
| `nm app` | Symbol listing |
| `objdump -d -Mintel app` | Disassembly |
| `objdump -dr -Mintel main.o` | Disassembly plus relocations |
| `objdump -R app` | Dynamic relocations |
| `ldd app` | Shared-library dependencies |
| `LD_DEBUG=libs,bindings ./app` | Dynamic-loader activity |

## 15. The entire mechanism in one diagram

This is the mental model I want you to retain:

```text
                  C SOURCE CODE
                       |
                       v
                    COMPILER
                       |
                       v
                  OBJECT FILES
                       |
          +------------+-------------+
          |                          |
          v                          v
     SYMBOL TABLES              RELOCATIONS
          |                          |
          +------------+-------------+
                       |
                       v
                 STATIC LINKER
                       |
          +------------+-------------+
          |                          |
          v                          v
    RESOLVE SYMBOLS            APPLY RELOCATIONS
          |                          |
          +------------+-------------+
                       |
                       v
              EXECUTABLE / .SO
                       |
                       v
                DYNAMIC LOADER
                       |
          +------------+-------------+
          |                          |
          v                          v
    LOAD SHARED LIBS             RESOLVE DYNAMIC
                                   SYMBOLS
                                      |
                                      v
                                 UPDATE GOT
                                      |
                                      v
                                 PLT CALLS
                                      |
                                      v
                                  CPU EXECUTES
```

The central idea is that **ELF provides the metadata, symbols identify what must be connected, relocations describe how references must be adjusted, and the linkers perform those connections.**

### Reference material

These are useful primary references for going deeper:

- [ELF specification](https://refspecs.linuxfoundation.org/elf/elfspec.pdf) — file structure, symbols, sections, segments, and dynamic linking.
- [System V AMD64 ABI](https://refspecs.linuxfoundation.org/elf/x86_64-SysV-psABI.pdf) — x86-64 relocation calculations, GOT, PLT, and calling conventions.
- [Linux `elf(5)` manual](https://man7.org/linux/man-pages/man5/elf.5.html) — ELF structures and definitions.

The ABI's relocation table and PLT description are particularly valuable when interpreting actual disassembly. [RefSpecs](https://refspecs.linuxfoundation.org/elf/x86_64-SysV-psABI.pdf?utm_source=chatgpt.com)

---

**Completion target:** Don't just memorize what GOT and PLT stand for. Be able to open an unfamiliar `.o` file, find an undefined symbol, locate its relocation entry, follow that reference into the final executable, and explain how the dynamic loader resolves it.

Once that's comfortable, the next topic is **process memory layout**: how the ELF sections and segments become actual regions of a running process, including `.text`, `.data`, `.bss`, `.rodata`, heap, and stack.
