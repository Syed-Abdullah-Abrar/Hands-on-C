set pagination off
set disassembly-flavor intel

echo === [GDB] Disassembling eval_extend_shift (movsx/movzx + sar) ===\n
disassemble /rm eval_extend_shift

echo \n=== [GDB] Disassembling sdiv8_c99 (bias +7 + cmovns + sar) vs udiv8_c99 (shr) ===\n
disassemble /rm sdiv8_c99
disassemble /rm udiv8_c99

break eval_extend_shift
run
echo \n=== [GDB] Live Argument Registers at eval_extend_shift Entry (SysV AMD64) ===\n
info registers rdi rsi rax rsp
quit
