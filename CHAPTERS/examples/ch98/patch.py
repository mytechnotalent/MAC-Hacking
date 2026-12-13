#!/usr/bin/env python3
# Patch Dog::bark()'s string literal: "Woof" -> "Meow".
import sys

SITE = 0x11E5         # file offset of 0x1000011e5 (__cstring)
OLD = b"Woof"
NEW = b"Meow"

data = bytearray(open("inheritance", "rb").read())
if data[SITE:SITE + 4] != OLD:
    sys.exit("unexpected bytes: " + data[SITE:SITE + 4].hex())
data[SITE:SITE + 4] = NEW
open("inheritance-patched", "wb").write(data)
print('patched 0x1000011e5: "Woof" -> "Meow"')
