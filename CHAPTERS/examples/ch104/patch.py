#!/usr/bin/env python3
# Patch the Rect width: 3.0 -> 5.0 (fmov d0, #3.0 -> fmov d0, #5.0).
import sys

SITE = 0x5A0          # file offset of 0x1000005a0
OLD = bytes.fromhex("0010611e")   # fmov d0, #3.00000000
NEW = bytes.fromhex("0090621e")   # fmov d0, #5.00000000

data = bytearray(open("abstract_classes", "rb").read())
if data[SITE:SITE + 4] != OLD:
    sys.exit("unexpected bytes: " + data[SITE:SITE + 4].hex())
data[SITE:SITE + 4] = NEW
open("abstract_classes-patched", "wb").write(data)
print("patched 0x1000005a0: 1e611000 -> 1e629000 (3.0 -> 5.0)")
