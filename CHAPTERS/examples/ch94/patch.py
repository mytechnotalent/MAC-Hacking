#!/usr/bin/env python3
# Patch the add() argument: p.add(5) -> p.add(20) (mov w1, #0x14).
import sys

SITE = 0x514          # file offset of 0x100000514
OLD = bytes.fromhex("a1008052")   # mov w1, #0x5
NEW = bytes.fromhex("81028052")   # mov w1, #0x14

data = bytearray(open("this_pointer", "rb").read())
if data[SITE:SITE + 4] != OLD:
    sys.exit("unexpected bytes: " + data[SITE:SITE + 4].hex())
data[SITE:SITE + 4] = NEW
open("this_pointer-patched", "wb").write(data)
print("patched 0x100000514: 528000a1 -> 52800281 (5 -> 20)")
