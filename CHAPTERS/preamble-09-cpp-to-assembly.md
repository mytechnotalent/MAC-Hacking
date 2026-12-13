# Preamble 9 — C++ to Assembly

> **Learning objectives**
> - See how classes become structs with `this` in `x0`.
> - Read member offsets.
> - Understand vtables and virtual calls.
> - Find class names in a stripped binary with RTTI.
> - Understand `C1`/`C2` constructors.
> - Recognize `std::string` small-string optimization.

C++ adds classes, inheritance, virtual functions, and exceptions, but the
machine still sees only functions, pointers, and memory. This chapter shows
what each C++ feature looks like after compilation.

---

## 1. Classes are structs, methods are functions

```cpp
class Character {
public:
    void takeDamage(float damage);
private:
    float health;
    bool alive;
};
```

At the machine level, `Character` is a block of bytes, and `takeDamage` is a
function whose first argument is a pointer to that block:

```
takeDamage(Character* this, float damage)
```

`this` → `x0`, `damage` → `s0`.

Member access becomes a load/store at a fixed offset:

```asm
ldr  s1, [x0, #0xb0]   ; this->health
ldrb w8, [x0, #0x80]   ; this->alive
```

`private` and `public` do not exist at runtime. Offsets and sizes are all that
matter.

---

## 2. Finding member offsets

The compiler assigns each member an offset based on declaration order,
alignment, and size.

Example offsets from the game:

| Class | Offset | Field |
|---|---|---|
| `Character` | `0xb0` | `health` (`float`) |
| `BaseCharacter` | `0x80` | `alive` (`bool`) |
| `BaseCharacter` | `0x68` | `speed` (`float`) |
| `BaseCharacter` | `0x44` | `worldPos` (`Vector2`) |
| `Enemy` | `0x88` | `target` (`Character*`) |
| `Enemy` | `0x90` | `damagePerSec` (`float`) |
| `Enemy` | `0x94` | `radius` (`float`) |

How do you discover these without source? Look at:

1. **Constructors** — they initialize fields with `str`/`stp`.
2. **Accessor methods** — they load fields and return them.
3. **The decompiler** — it shows `param_2 + 0xb0`, etc.
4. **Calling patterns** — `x0` is `this`, so constant offsets from `x0` are
   members.

---

## 3. Virtual functions and vtables

A class with virtual functions gets a hidden pointer at **offset `0x00`**: the
**vtable pointer** (`vptr`). It points to a table of function pointers.

```asm
ldr  x8, [x0]          ; x8 = this->vptr
ldr  x8, [x8, #0x8]    ; x8 = vptr[1] (slot 1)
blr  x8                ; call the function
```

In the sample game:

- `BaseCharacter` vtable at `0x100094010`
  - slot 0 (`+0x0`): `BaseCharacter::tick`
  - slot 1 (`+0x8`): `__cxa_pure_virtual` (for `getScreenPos() = 0`)
- `Character` vtable at `0x100094040`
  - slot 0: `Character::tick`
  - slot 1: `Character::getScreenPos`
- `Enemy` vtable at `0x100094078`
  - slot 0: `Enemy::tick`
  - slot 1: `Enemy::getScreenPos`

When `_main` calls `enemy->tick(...)`, it loads the vtable pointer, then slot 0,
then uses `blr`:

```asm
ldr  x8, [sp, #0xf0]   ; vptr of goblin
ldr  x8, [x8]          ; vptr[0] = Enemy::tick
add  x0, sp, #0xf0     ; this = &goblin
blr  x8
```

---

## 4. RTTI strings survive stripping

`strip` removes the symbol table, but it **cannot remove RTTI type names**
because the C++ runtime uses them for `dynamic_cast` and exceptions.

In `game-stripped`:

```
0x1000715b0  "13BaseCharacter"
0x1000715c0  "9Character"
0x1000715d8  "5Enemy"
```

These are gold in a stripped binary:

1. Search strings for `Character` or `Enemy`.
2. Follow the XREF to the `type_info` structure.
3. The vtable sits immediately before the `type_info` pointer.
4. Follow vtable slots to find `tick`, `getScreenPos`, etc.

This is often the fastest way to recover class structure from a stripped C++
binary.

---

## 5. `C1` and `C2` constructors

The Itanium C++ ABI emits two constructors:

- **`C2`** — base object constructor (the real implementation).
- **`C1`** — complete object constructor (for the most-derived object).

For non-virtual inheritance, `C1` often just jumps to `C2`:

```asm
__ZN9CharacterC1Eii:
    b __ZN9CharacterC2Eii
```

Sometimes both are emitted separately (`Enemy` has both). When reversing, treat
`C1` and `C2` as the same constructor unless you are studying ABI edge cases.

---

## 6. `std::string` small-string optimization

On macOS arm64, `libc++`’s `std::string` is 24 bytes and uses **Small String
Optimization (SSO)**:

- Strings **22 bytes or fewer** are stored directly inside the 24-byte object.
- Byte 23 stores the length, with bit 7 = `0` for short mode.
- Longer strings set bit 7 of byte 23 to `1` and store a heap pointer at
  offset `0`.

Example from `_main`:

```asm
strb w24, [sp, #0x17]   ; length = 8, short mode
str  x25, [sp]          ; first 8 bytes = "Health: "
strb wzr, [sp, #0x8]    ; null terminator
```

Later, the code checks whether the string is short or long:

```asm
ldrsb w8, [sp, #0x17]   ; length byte, sign-extended
ldr   x9, [sp]          ; heap pointer (only valid in long mode)
cmp   w8, #0
csel  x0, x9, x23, lt   ; choose heap pointer or inline buffer
```

This is why short string literals sometimes do not appear in `__cstring`: the
compiler may build them directly in registers with `mov`/`movk`.

---

## 7. Name mangling

C++ symbols are mangled using the Itanium ABI. Examples:

```
_ZN9Character10takeDamageEf
```

Decode:

- `_ZN` — nested name
- `9Character` — class name of length 9
- `10takeDamage` — method name of length 10
- `E` — end of nested name
- `f` — parameter type `float`

Use `c++filt`:

```sh
echo __ZN9Character10takeDamageEf | c++filt
```

```
Character::takeDamage(float)
```

When symbols are present, `nm` + `c++filt` instantly gives you the class
structure. When they are stripped, RTTI and vtables are your backup.

---

## 8. A complete example

`Character::takeDamage` in C++:

```cpp
void Character::takeDamage(float damage) {
    health -= damage;
    if (health <= 0.0f) {
        alive = false;
    }
}
```

In assembly:

```asm
ldr   s1, [x0, #0xb0]   ; this->health
fsub  s0, s1, s0        ; health - damage
str   s0, [x0, #0xb0]   ; this->health = result
fcmp  s0, #0.0
b.hi  done
strb  wzr, [x0, #0x80]  ; this->alive = false
done:
ret
```

Everything you need to know is here: `x0` is `this`, `s0` is `damage`,
`0xb0` is `health`, `0x80` is `alive`. The rest is just ABI.

---

## 9. Key takeaways

- Classes are structs; methods take `this` in `x0`.
- Member access is a constant offset from `x0`.
- Virtual calls load the vptr at `[x0]` and call through the table.
- RTTI class-name strings survive stripping and reveal vtables.
- `C1`/`C2` are the two constructor variants.
- `libc++` `std::string` uses SSO; short literals may live in registers.
- `c++filt` demangles symbols when they exist.

---

## Exercises

1. If `x0` is `this`, what does `ldr s1, [x0, #0xb0]` mean?
2. How would you find a class’s vtable in a stripped binary?
3. Why can’t `strip` remove RTTI strings?
4. What is the difference between `C1` and `C2`?
5. In SSO, what does bit 7 of byte 23 mean?

---

**Next:** [Preamble 10 — System Calls and Mach-O](preamble-10-syscalls-and-mach-o.md)
