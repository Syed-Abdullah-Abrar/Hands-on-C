# GDB Batch Script for segfault triage
set pagination off
set confirm off

echo === Starting GDB Batch Triage for segfault ===\n
run

echo \n=== Signal Captured: Backtrace (Top 5 Frames) ===\n
bt 5

echo \n=== Frame Arguments and Local Variables ===\n
info frame
info args

echo \n=== Inspect Faulty Pointer and Registers ===\n
print record
info registers rdi

echo \n=== Triage Complete ===\n
quit
