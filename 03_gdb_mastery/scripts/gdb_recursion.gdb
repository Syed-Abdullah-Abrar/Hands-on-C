# GDB Batch Script for infinite_recursion triage
set pagination off
set confirm off

echo === Starting GDB Batch Triage for infinite_recursion ===\n
run

echo \n=== Signal Captured: Backtrace (Top 10 Frames) ===\n
bt 10

echo \n=== Stack Pointer and Frame Analysis ===\n
frame 1
info frame
print n
print $rsp

echo \n=== Triage Complete ===\n
quit
