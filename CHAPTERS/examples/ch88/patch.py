#!/usr/bin/env python3
# Patch Player::main: p.score = 42 -> p.score = 99 (mov w8, #0x63).
import sys

SITE = 0x51C          # file offset of 0x10000051c
OLD = bytes.fromhex("48058052")   # mov w8, #0x2a
NEW = bytes.fromhex("680c8052")   # mov w8, #0x63

data = bytearray(open("oop", "rb").read())
if data[SITE:SITE + 4] != OLD:
    sys.exit("unexpected bytes: " + data[SITE:SITE + 4].hex())
data[SITE:SITE + 4] = NEW
open("oop-patched", "wb").write(data)
print("patched 0x10000051c: 52800548 -> 52800c68 (score 42 -> 99)")
