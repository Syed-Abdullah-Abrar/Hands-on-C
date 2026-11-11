# GDB Batch Script for corrupted_pointer triage
set pagination off
set confirm off

echo === Starting GDB Batch Triage for corrupted_pointer ===\n
break destroy_session
run

echo \n=== Inspect Session Record in Heap Before free() ===\n
print *s
x/4xw s

echo \n=== Step to Caller and Set Watchpoint on session->access_count ===\n
finish
watch session->access_count

echo \n=== Continue Execution to Catch Write-After-Free ===\n
continue

echo \n=== Stale Pointer Inspection Post-Mutation ===\n
print session
print session->access_count
x/4xw session

echo \n=== Triage Complete ===\n
quit
