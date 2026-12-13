#!/usr/bin/env python3
# Patch A::prot: 2 -> 9 (mov w8, #0x9 inside A::A()).
import sys

SITE = 0x6F8          # file offset of 0x1000006f8
OLD = bytes.fromhex("48008052")   # mov w8, #0x2
NEW = bytes.fromhex("28018052")   # mov w8, #0x9

data = bytearray(open("inheritance_access", "rb").read())
if data[SITE:SITE + 4] != OLD:
    sys.exit("unexpected bytes: " + data[SITE:SITE + 4].hex())
data[SITE:SITE + 4] = NEW
open("inheritance_access-patched", "wb").write(data)
print("patched 0x1000006f8: 52800048 -> 52800128 (2 -> 9)")
