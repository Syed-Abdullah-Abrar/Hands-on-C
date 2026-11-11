# GDB Batch Script for struct_alignment triage
set pagination off
set confirm off

echo === Starting GDB Batch Triage for struct_alignment ===\n
break main
run

echo \n=== Inspect Struct Layout and Offsets ===\n
print sizeof(struct NetworkHeader)
print (size_t)&(((struct NetworkHeader *)0)->version)
print (size_t)&(((struct NetworkHeader *)0)->sequence)
print (size_t)&(((struct NetworkHeader *)0)->checksum)

echo \n=== Advance to Buggy Deserialization ===\n
break buggy_deserialize_stream
continue
next

echo \n=== Inspect Raw Wire Data vs Interpreted Struct Fields ===\n
x/7xb raw_wire_data
print *hdr
print hdr->version
print /x hdr->sequence
print /x hdr->checksum

echo \n=== Triage Complete ===\n
quit
