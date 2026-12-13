#!/usr/bin/env python3
# Patch the private member's initial value: balance = 100 -> 999.
import sys

SITE = 0x670          # file offset of 0x100000670, inside Account::Account()
OLD = bytes.fromhex("880c8052")   # mov w8, #0x64
NEW = bytes.fromhex("e87c8052")   # mov w8, #0x3e7

data = bytearray(open("access_specifiers", "rb").read())
if data[SITE:SITE + 4] != OLD:
    sys.exit("unexpected bytes: " + data[SITE:SITE + 4].hex())
data[SITE:SITE + 4] = NEW
open("access_specifiers-patched", "wb").write(data)
print("patched 0x100000670: 52800c88 -> 52807ce8 (100 -> 999)")
