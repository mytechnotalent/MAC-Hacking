#!/usr/bin/env python3
# Patch the Dog vtable entry so speak() resolves to Animal::speak().
# __ZTV3Dog+0x10: 0x1000006b4 (Dog::speak) -> 0x100000720 (Animal::speak)
import struct
import sys

SITE = 0x4010         # file offset of 0x100004010 (__DATA_CONST,__const)
OLD = struct.pack("<Q", 0x00100000000006B4)
NEW = struct.pack("<Q", 0x0010000000000720)

data = bytearray(open("virtual_functions", "rb").read())
if data[SITE:SITE + 8] != OLD:
    sys.exit("unexpected bytes: " + data[SITE:SITE + 8].hex())
data[SITE:SITE + 8] = NEW
open("virtual_functions-patched", "wb").write(data)
print("patched __ZTV3Dog+0x10: 0x1000006b4 -> 0x100000720")
