#!/usr/bin/env python3
# Patch the two-argument constructor: 1999 -> 2026 (mov w2, #0x7ea).
import sys

SITE = 0x51C          # file offset of 0x10000051c
OLD = bytes.fromhex("e2f98052")   # mov w2, #0x7cf
NEW = bytes.fromhex("42fd8052")   # mov w2, #0x7ea

data = bytearray(open("ctor_overloading", "rb").read())
if data[SITE:SITE + 4] != OLD:
    sys.exit("unexpected bytes: " + data[SITE:SITE + 4].hex())
data[SITE:SITE + 4] = NEW
open("ctor_overloading-patched", "wb").write(data)
print("patched 0x10000051c: 5280f9e2 -> 5280fd42 (1999 -> 2026)")
