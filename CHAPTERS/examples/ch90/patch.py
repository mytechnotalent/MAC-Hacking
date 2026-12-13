#!/usr/bin/env python3
# Patch c.accelerate(20) -> c.accelerate(99) (mov w1, #0x63).
import sys

SITE = 0x6B8          # file offset of 0x1000006b8
OLD = bytes.fromhex("81028052")   # mov w1, #0x14
NEW = bytes.fromhex("610c8052")   # mov w1, #0x63

data = bytearray(open("class_methods", "rb").read())
if data[SITE:SITE + 4] != OLD:
    sys.exit("unexpected bytes: " + data[SITE:SITE + 4].hex())
data[SITE:SITE + 4] = NEW
open("class_methods-patched", "wb").write(data)
print("patched 0x1000006b8: 52800281 -> 52800c61 (20 -> 99)")
