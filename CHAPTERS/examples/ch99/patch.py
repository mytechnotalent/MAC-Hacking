#!/usr/bin/env python3
# Patch Puppy::play()'s string literal: "Puppy plays" -> "Puppy rests".
import sys

SITE = 0x1270         # file offset of 0x100001270 (__cstring)
OLD = b"Puppy plays"
NEW = b"Puppy rests"

data = bytearray(open("multilevel", "rb").read())
if data[SITE:SITE + 11] != OLD:
    sys.exit("unexpected bytes: " + data[SITE:SITE + 11].hex())
data[SITE:SITE + 11] = NEW
open("multilevel-patched", "wb").write(data)
print('patched 0x100001270: "Puppy plays" -> "Puppy rests"')
