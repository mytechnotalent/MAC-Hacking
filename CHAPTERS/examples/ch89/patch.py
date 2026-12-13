#!/usr/bin/env python3
# Patch c2.year = 1969 -> 2026 (mov w8, #0x7ea).
import sys

SITE = 0x574          # file offset of 0x100000574
OLD = bytes.fromhex("28f68052")   # mov w8, #0x7b1 (1969)
NEW = bytes.fromhex("48fd8052")   # mov w8, #0x7ea (2026)

data = bytearray(open("classes_objects", "rb").read())
if data[SITE:SITE + 4] != OLD:
    sys.exit("unexpected bytes: " + data[SITE:SITE + 4].hex())
data[SITE:SITE + 4] = NEW
open("classes_objects-patched", "wb").write(data)
print("patched 0x100000574: 5280f628 -> 5280fd48 (1969 -> 2026)")
