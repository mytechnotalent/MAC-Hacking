#!/usr/bin/env python3
# Patch the real-part addition in Complex::operator+ to a subtraction.
# add w1, w9, w10 -> sub w1, w9, w10 (flip the op bit, 0x40000000).
import sys

SITE = 0x5B4          # file offset of 0x1000005b4
OLD = bytes.fromhex("21010a0b")   # add w1, w9, w10
NEW = bytes.fromhex("21010a4b")   # sub w1, w9, w10

data = bytearray(open("operator_overload", "rb").read())
if data[SITE:SITE + 4] != OLD:
    sys.exit("unexpected bytes: " + data[SITE:SITE + 4].hex())
data[SITE:SITE + 4] = NEW
open("operator_overload-patched", "wb").write(data)
print("patched 0x1000005b4: 0b0a0121 -> 4b0a0121 (add -> sub)")
