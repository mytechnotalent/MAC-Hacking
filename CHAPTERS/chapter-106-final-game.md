# Final Chapter — Reverse Engineering the Top-Down Game

> **Credits**
>
> The game used in this chapter is based on the **C++ Fundamentals** course:
> <https://www.udemy.com/course/cpp-fundamentals>
>
> The original game source comes from **GameDev.tv’s top-down-section**
> repository:
> <https://gitlab.com/GameDevTV/CPPCourse/top-down-section>
>
> All credit for the original game design and C++ code belongs to the course
> authors. This chapter uses their project as a legal reverse-engineering
> target for education.

> **Learning objectives**
> - Build the real game and its stripped binary.
> - Use lldb to find the player object, health, and alive flag at runtime.
> - Use Ghidra to patch the stripped game permanently.
> - Understand why naive patches fail (negative health, disappearing player).
> - Apply clean invincibility and several bonus hacks.
> - Re-sign the patched game for Apple Silicon.

---

## Part 0 — The target

The project is a small top-down game written in C++ with **raylib**:

- A knight moves with `WASD`.
- Enemies (a goblin and a slime) chase the knight.
- Left-clicking when the sword overlaps an enemy kills it.
- Enemies deal damage on contact.
- At 0 health, the game shows `"Game Over!"`.

The project’s game code is in:

```
BaseCharacter.cpp/.h
Character.cpp/.h
Enemy.cpp/.h
Prop.cpp/.h
main.cpp
```

`Character::takeDamage(float)` is the function that reduces health and kills
the player.

---

## Part 1 — Build and run

The complete game source, assets, Makefile, and build instructions live in:

```
CHAPTERS/final-game/
```

See [`final-game/README.md`](final-game/README.md) for the full setup and
troubleshooting guide.

From that directory:

```sh
cd ~/MAC-Hacking/CHAPTERS/final-game
make
./bin/game
```

Build the stripped binary used for reverse engineering:

```sh
make stripped
```

Outputs:

```
bin/game           # normal build, with symbols
bin/game-stripped  # stripped build, no symbols
```

Verify the stripped binary:

```sh
nm bin/game-stripped | head
file bin/game-stripped
```

`nm` shows only imported symbols (no game function names). `file` shows a
64-bit arm64 Mach-O executable.

---

## Part 2 — Understand the binary before patching

On the **unstripped** `bin/game`, get the real addresses:

```sh
nm bin/game | grep -E "takeDamage|_main|Enemy4tick|Character4tick"
```

Example:

```
0000000100001644 T __ZN9Character10takeDamageEf
00000001000017a8 T __ZN5Enemy4tickEf
00000001000013e0 T __ZN9Character4tickEf
0000000100001978 T _main
```

Decode the mangled name:

```sh
echo __ZN9Character10takeDamageEf | c++filt
```

```
Character::takeDamage(float)
```

Disassemble the damage function:

```sh
otool -tv -p __ZN9Character10takeDamageEf bin/game
```

```
0000000100001644  ldr   s1, [x0, #0xb0]   ; load health
0000000100001648  fsub  s0, s1, s0        ; health - damage
000000010000164c  str   s0, [x0, #0xb0]   ; store health
0000000100001650  fcmp  s0, #0.0          ; compare with 0
0000000100001654  b.hi  0x10000165c       ; if > 0, skip
0000000100001658  strb  wzr, [x0, #0x80]  ; alive = false
000000010000165c  ret
```

Key facts:

- `x0` is `this` (the `Character` object).
- `s0` is the `damage` argument.
- `0xb0` is the offset of `health`.
- `0x80` is the offset of `alive`.
- `0x100001658` is the “kill” store.

These addresses are the same in the stripped build (stripping removes names,
not code).

---

## Part 3 — LLDB Hacking

### Step 1: Launch the stripped game in lldb

```sh
cd ~/MAC-Hacking/CHAPTERS/final-game
lldb ./bin/game-stripped
```

### Step 2: Disable ASLR and break on the damage function

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --address 0x100001644
(lldb) run
```

The game window opens. Walk the knight into an enemy with `WASD`. When the
enemy touches you, lldb stops at `takeDamage`.

### Step 3: Inspect the player object

```
(lldb) register read x0
(lldb) register read s0
```

`x0` is the knight’s address; `s0` is the damage for this frame.

Read health and alive:

```
(lldb) expression *(float *)($x0 + 0xb0)
(lldb) expression *(unsigned char *)($x0 + 0x80)
```

Health is around `100.0` and alive is `1`.

### Step 4: Patch health at runtime

Set health to a huge value:

```
(lldb) expression *(float *)($x0 + 0xb0) = 100000.0f
(lldb) continue
```

The knight now survives for a very long time. This is temporary: restarting
the game resets it.

### Step 5: Patch the alive flag at runtime

When health reaches 0, lldb stops at `0x100001658`. Before the store executes,
change the alive byte:

```
(lldb) expression *(unsigned char *)($x0 + 0x80) = 1
(lldb) continue
```

The game continues instead of showing `"Game Over!"`.

### Step 6: Quit

```
(lldb) quit
```

Runtime patching proves the offsets. Now make it permanent.

---

## Part 4 — Ghidra Static Hacking

### Step 1: Launch Ghidra

```sh
~/ghidra-launch.sh
```

### Step 2: Create a project

1. **File → New Project → Non-Shared Project → Next**.
2. Project directory: `~/book`.
3. Project name: `final-game`.
4. Click **Finish**.

### Step 3: Import the stripped binary

1. **File → Import File…**.
2. Select:

   ```
   ~/MAC-Hacking/CHAPTERS/final-game/bin/game-stripped
   ```

3. Confirm **Mach-O** and **AARCH64:LE:64:AppleSilicon**.
4. Click **OK**, then **OK**.

### Step 4: Analyze

1. Double-click `game-stripped`.
2. Click **Yes** to analyze.
3. **Uncheck**:
   - `Objective-C Message Analyzer`
   - `Decompiler Switch Analyzer`
4. Click **Analyze** and wait (~2 minutes).

The `VarnodeContext: out of address spaces` error may appear once; it is
non-fatal.

### Step 5: Go to the damage function

Press **`G`** and enter:

```
0x100001644
```

If Ghidra has not created a function there, press **`F`** to create one.
The decompiler shows:

```c
void FUN_100001644(float param_1, long param_2)
{
  param_1 = *(float *)(param_2 + 0xb0) - param_1;
  *(float *)(param_2 + 0xb0) = param_1;
  if (param_1 <= 0.0) {
    *(undefined1 *)(param_2 + 0x80) = 0;
  }
  return;
}
```

### Step 6: Patch the kill store

1. Press **`G`** → `0x100001658`.
2. Right-click `strb wzr, [x0, #0x80]`.
3. Choose **Patch Instruction**.
4. Type:

   ```asm
   nop
   ```

5. Press Enter.

The instruction is now `nop` (`1f 20 03 d5`).

### Step 7: Export the patched binary

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output:

   ```
   ~/MAC-Hacking/CHAPTERS/final-game/bin/game-patched
   ```

4. Click **OK**.

### Step 8: Code-sign and run

Apple Silicon refuses to run a modified Mach-O until it is re-signed:

```sh
cd ~/MAC-Hacking/CHAPTERS/final-game
chmod +x bin/game-patched
codesign --remove-signature bin/game-patched
codesign -s - bin/game-patched
xattr -d com.apple.quarantine bin/game-patched 2>/dev/null
./bin/game-patched
```

The knight no longer dies. Health can still drop below zero, so the HUD may
show negative numbers. Part 5 fixes that cleanly.

---

## Part 5 — Why naive patches fail

### 5.1 Negative health

If you patch only `0x100001658` (`strb wzr, [x0, #0x80]`), the store at
`0x10000164c` still runs every frame:

```asm
str s0, [x0, #0xb0]   ; health = health - damage
```

Health becomes negative. The HUD prints the first 5 characters of the number,
so you see `Health: -123.`.

### 5.2 The disappearing player

Do **not** patch `_main`’s “Game Over” branch at `0x100001d54`:

```asm
tbz w8, #0, 0x100001f78   ; if alive == 0, draw Game Over
```

`Character::tick` starts with:

```asm
ldrb w8, [x0, #0x80]   ; alive
cmp  w8, #0x1
b.ne 0x100001640       ; if not alive, return immediately
```

If you skip the Game Over branch but leave `alive = 0`, `Character::tick`
returns immediately. The knight and sword disappear, and you cannot move.

### 5.3 Clean invincibility

To keep health at `100.0` and the knight visible forever, NOP both stores:

- `0x10000164c` — `str s0, [x0, #0xb0]` (health store)
- `0x100001658` — `strb wzr, [x0, #0x80]` (alive store)

Now `health` is never written after initialization, and `alive` is never
cleared. The HUD stays at `Health: 100.0`.

In Ghidra:

1. `G` → `0x10000164c`, patch `str s0, [x0, #0xb0]` → `nop`.
2. `G` → `0x100001658`, patch `strb wzr, [x0, #0x80]` → `nop`.
3. Export, code-sign, run as above.

This is the recommended final patch.

---

## Part 6 — Bonus hacks

### 6.1 Vampire mode

At `0x100001648`, change:

```asm
fsub s0, s1, s0
```

to:

```asm
fadd s0, s1, s0
```

Enemies now heal you instead of damaging you.

### 6.2 Super speed

At `0x1000715a4` in `__TEXT,__const` is the player’s speed constant `4.0f`
(`00 00 80 40`). Patch it to `10.0f` (`00 00 20 41`) or `16.0f`
(`00 00 80 41`).

This affects the player, not the enemies (`Enemy` overwrites its own speed).

### 6.3 Freeze enemies

In the `Enemy` constructor at `0x100001794`:

```asm
str w8, [x0, #0x68]   ; speed = 3.5f
```

Patch it to:

```asm
str wzr, [x0, #0x68]
```

Enemies stop moving.

### 6.4 Auto-kill aura

At `0x100001f1c`, `_main` checks whether the mouse was clicked:

```asm
cbz w0, 0x100001f68
```

Patch it to `nop`. The sword collision check now runs every frame, so touching
an enemy with the sword kills it without clicking.

### 6.5 No-clip

Patch the first instruction of `BaseCharacter::undoMovement` at `0x100001034`:

```asm
ldur x8, [x0, #0x4c]
```

to:

```asm
ret
```

You can now walk through rocks, logs, and map borders.

---

## Part 7 — Full memory map

### 7.1 Functions

| Address | Function |
|---|---|
| `0x100000fd0` | `BaseCharacter::BaseCharacter()` |
| `0x100001034` | `BaseCharacter::undoMovement()` |
| `0x100001040` | `BaseCharacter::getCollisionRec()` |
| `0x100001098` | `BaseCharacter::tick(float)` |
| `0x10000120c` | `Character::Character(int, int)` |
| `0x1000013b8` | `Character::getScreenPos()` |
| `0x1000013e0` | `Character::tick(float)` |
| `0x100001644` | `Character::takeDamage(float)` |
| `0x100001660` | `Enemy::Enemy(...)` (`C2`) |
| `0x100001704` | `Enemy::Enemy(...)` (`C1`) |
| `0x1000017a8` | `Enemy::tick(float)` |
| `0x1000018b4` | `Enemy::getScreenPos()` |
| `0x1000018cc` | `Prop::Prop(...)` |
| `0x10000190c` | `Prop::Render(Vector2)` |
| `0x100001954` | `Prop::getCollisionRec(Vector2)` |
| `0x100001978` | `main()` |

### 7.2 Object offsets

`BaseCharacter`:

| Offset | Field |
|---|---|
| `+0x00` | vptr |
| `+0x08` | `texture` |
| `+0x1c` | `idle` |
| `+0x30` | `run` |
| `+0x44` | `worldPos` |
| `+0x4c` | `worldPosLastFrame` |
| `+0x54` | `rightLeft` |
| `+0x58` | `runningTime` |
| `+0x5c` | `frame` |
| `+0x60` | `maxFrames` |
| `+0x64` | `updateTime` |
| `+0x68` | `speed` |
| `+0x6c` | `width` |
| `+0x70` | `height` |
| `+0x74` | `scale` |
| `+0x78` | `velocity` |
| `+0x80` | `alive` |

`Character` adds:

| Offset | Field |
|---|---|
| `+0x84` | `windowWidth` |
| `+0x88` | `windowHeight` |
| `+0x8c` | `weapon` |
| `+0xa0` | `weaponCollisionRec` |
| `+0xb0` | `health` |

`Enemy` adds:

| Offset | Field |
|---|---|
| `+0x88` | `target` |
| `+0x90` | `damagePerSec` |
| `+0x94` | `radius` |

---

## Part 8 — Finding the code without addresses

If the build changes, do not rely on the addresses. Rediscover them:

1. **Window → Defined Strings** → search `Game Over!`.
2. Follow the reference to `main`.
3. In `main`, find the enemy update loop.
4. `Enemy::tick` tail-calls the damage function.
5. The damage function is the tiny function with:
   - `ldr s1, [x0, #0xb0]`
   - `fsub s0, s1, s0`
   - `str s0, [x0, #0xb0]`
   - `strb wzr, [x0, #0x80]`

You can also use the RTTI strings `"13BaseCharacter"`, `"9Character"`, and
`"5Enemy"` to find the vtables, then follow slot 0 (`tick`) and slot 1
(`getScreenPos`).

---

## Part 9 — Challenge

Produce a patched binary that:

1. Keeps `Health: 100.0` forever.
2. Never shows `Game Over!`.
3. Lets the knight move normally.
4. Still lets you kill enemies with the sword.

Recommended solution:

- NOP `0x10000164c` (`str s0, [x0, #0xb0]`).
- NOP `0x100001658` (`strb wzr, [x0, #0x80]`).
- Export, code-sign, and run.

Write a short report with:

- the original disassembly of `takeDamage`,
- the two patched instructions,
- the `codesign` commands,
- a screenshot or terminal output proving the knight survives while health
  stays at `100.0`.

---

## Key takeaways

- The game’s damage logic is a 7-instruction function.
- `x0` is `this`, `0xb0` is `health`, `0x80` is `alive`.
- `0x100001658` is the kill store; `0x10000164c` is the health store.
- Patching only the kill store allows negative health.
- Patching the Game Over branch makes the player disappear.
- Clean invincibility patches both stores.
- Always re-sign patched binaries on Apple Silicon.

---

## Exercises

1. Patch `fsub` to `fadd` and verify that enemies heal you.
2. Change the player speed constant from `4.0f` to `10.0f`.
3. Freeze the enemies by patching their speed store.
4. NOP the mouse-click check and verify auto-kill.
5. Patch `undoMovement` to `ret` and walk through a rock.
6. Rebuild the game, strip it again, and find `takeDamage` from scratch using
   only `"Game Over!"` and the assembly pattern.
