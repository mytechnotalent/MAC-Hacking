#!/usr/bin/env python3
# Patch the private member set by the constructor: width = 10 -> 77.
import sys

SITE = 0x674          # file offset of 0x100000674, inside Box::Box()
OLD = bytes.fromhex("48018052")   # mov w8, #0xa
NEW = bytes.fromhex("a8098052")   # mov w8, #0x4d

data = bytearray(open("friend", "rb").read())
if data[SITE:SITE + 4] != OLD:
    sys.exit("unexpected bytes: " + data[SITE:SITE + 4].hex())
data[SITE:SITE + 4] = NEW
open("friend-patched", "wb").write(data)
print("patched 0x100000674: 52800148 -> 528009a8 (10 -> 77)")
