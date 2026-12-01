# Master 7-Step Expression & Machine-Code Trace Template

Copy this block whenever solving an expression or function trace on paper **before** running GCC or Clang.

```text
======================================================================
EXPRESSION: 
TARGET ABI: LP64 Linux x86-64 (int=32b, long=64b, size_t=64b, char=signed)
----------------------------------------------------------------------
1. Original Operand Types : 
2. Integer Promotions     : (C99 §6.3.1.1 — ranks < int)
3. Usual Arith Conversions: (C99 §6.3.1.8 — common evaluation type)
4. Parse Tree / Grouping  : (C99 §6.5 / `man 7 operator`)
5. Sequence Points        : (C99 Annex C — ordered vs unspecified vs UB)
6. Behavior Classification: [ ] Defined  [ ] Impl-Defined  [ ] Unspecified  [ ] UB
7. Predicted Result       :
   - C99 Type             :
   - Numeric Value        :
   - Hex Bit Pattern      :
   - Expected Instructions:
     * x86-64             :
     * AArch64            :
     * RISC-V 64          :
======================================================================
```
