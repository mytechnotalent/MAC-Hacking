# Reverse Engineering CTF Tutorial: Mastering `game-stripped` from Scratch in Ghidra

This tutorial is a complete, zero-abstraction reverse engineering course built around **`bin/game-stripped`**.

You are given **only a stripped macOS ARM64 binary** — all function names, class names, and local variable names have been removed from the symbol table. By the end of this guide, you will understand **every single line of assembly** in the game, how the compiler laid out every C++ object in memory, **why naive patches fail** (such as health dropping into negative numbers or the player disappearing from the world), and how to mod the binary to make the game do anything you want.

> **Prerequisite Reference:** Keep [`MAC-ARM-ASSEMBLER.md`](./MAC-ARM-ASSEMBLER.md) open alongside this guide for deep explanations of ARM64 registers, instructions, calling conventions, IEEE-754 floats, and Mach-O structure.

---

## Table of Contents

1. [Part 1: Building the Target & Launching Ghidra Without Crashes](#part-1-building-the-target--launching-ghidra-without-crashes)
2. [Part 2: First Contact — Finding `_main` in a Stripped Binary](#part-2-first-contact--finding-_main-in-a-stripped-binary)
3. [Part 3: Why Naive Patches Fail (Negative Health & The Disappearing Player)](#part-3-why-naive-patches-fail-negative-health--the-disappearing-player)
4. [Part 4: Discovering the Entire Game Architecture Without Symbols](#part-4-discovering-the-entire-game-architecture-without-symbols)
5. [Part 5: Exact Memory Map — Stack Frame & C++ Class Layouts](#part-5-exact-memory-map--stack-frame--c-class-layouts)
6. [Part 6: Complete Line-by-Line Assembly Walkthrough of the Game](#part-6-complete-line-by-line-assembly-walkthrough-of-the-game)
7. [Part 7: The Master Modding & Patching Guide (7 Complete Hacks)](#part-7-the-master-modding--patching-guide-7-complete-hacks)
8. [Part 8: Exporting, Re-Signing, and Verifying Your Patched Binary](#part-8-exporting-re-signing-and-verifying-your-patched-binary)

---

## Part 1: Building the Target & Launching Ghidra Without Crashes

### Step 1.1: Build the Standalone Stripped Binary
In your terminal, inside the project directory:
```sh
make stripped
```
This compiles all C++ source files, embeds all 10 PNG textures directly into the binary's `__DATA,__data` section, statically links `libraylib.a`, and runs `strip -o bin/game-stripped bin/game`.

Verify that all function symbols are gone:
```sh
nm bin/game-stripped
```
You will see **only `U` (Undefined)** external operating system symbols (`_CFRelease`, `_objc_msgSend`, etc.) and **zero `T` (Text/Code)** symbols.

### Step 1.2: Launch Ghidra Using the Crash-Safe Launcher
On macOS with Apple Silicon and Java 21, Ghidra's CodeBrowser GUI can lock up or hide windows if Java2D attempts hardware-accelerated OpenGL rendering. Always launch Ghidra using the provided script:
```sh
./ghidra-launch.sh
```
*(This sets `GHIDRA_GUI_MAXMEM=8G` and `-Dsun.java2d.opengl=false -Dsun.java2d.xrender=false` before calling `ghidraRun`.)*

### Step 1.3: Create a Project and Import `game-stripped`
1. In the Ghidra Project window, click **File → New Project… → Non-Shared Project → Next**.
2. Choose a Project Directory (e.g., `~/ghidra-projects`) and Project Name (e.g., `A`), then click **Finish**.
3. Click **File → Import File…** and select `bin/game-stripped` (or `~/ghidra-projects/game-stripped`).
4. Verify the Format is **Mach-O** and Language is **`AARCH64:LE:64:AppleSilicon` (default)**. Click **OK**, then click **OK** on the Import Results summary.
5. Double-click **`game-stripped`** in the Active Project tree to open it in the **CodeBrowser**.

### Step 1.4: Configure Auto-Analysis (Crucial!)
When the CodeBrowser opens, Ghidra asks: *"game-stripped has not been analyzed. Would you like to analyze it now?"*
1. Click **Yes**.
2. In the **Analyzers** list on the left, scroll down and **UNCHECK** these two analyzers:
   - **`Decompiler Switch Analyzer`**
   - **`Objective-C Message Analyzer`**
   *(Why? Because `libraylib.a` is statically linked and includes Cocoa/GLFW windowing code. Those two analyzers get stuck walking GLFW's Objective-C selectors and switch tables and emit `VarnodeContext: out of address spaces` errors. Your C++ game code does not use Objective-C.)*
3. Click **Analyze** and wait ~9 seconds for analysis to complete in the bottom-right progress bar.

---

## Part 2: First Contact — Finding `_main` in a Stripped Binary

When you open `game-stripped`, the Symbol Tree on the left shows thousands of unnamed functions (`FUN_100000fd0`, `FUN_100001034`, …, up to `FUN_10006eee4`) because raylib is statically linked into the binary. How do you find **your game's code** among thousands of library functions?

### Step 2.1: Use Defined Strings as Anchors
Play the game once (`./bin/game`). You immediately observe two pieces of text:
- The window title bar says **`"Stephen's Top Down"`**.
- When enemies kill you, the screen says **`"Game Over!"`**.

Even when a binary is stripped with `strip`, **string literals inside `__TEXT,__cstring` cannot be removed** because the CPU needs those ASCII bytes at runtime to draw text on the screen!

1. In Ghidra, click **Window → Defined Strings**.
2. In the Filter box at the bottom of the Defined Strings tab, type **`Game Over!`**.
3. You will see:
   - Address: **`1000765f0`** | Value: **`"Game Over!"`**
4. Also filter for **`Stephen`**:
   - Address: **`1000765dd`** | Value: **`"Stephen's Top Down"`**
5. Double-click the row for `"Game Over!"` (`1000765f0`). The Listing view jumps to `__TEXT,__cstring` at `1000765f0`.
6. Look at the **`XREF[1]:`** label on the right side of line `1000765f0` (or right-click `s_Game_Over!_1000765f0` → **References → Show References to s_Game_Over!_1000765f0**):
   - It has **one Cross-Reference**: **`FUN_100001978` at `100001ccc` / `100001cd0`**!
7. Double-click that reference to jump to **`0x100001ccc`** inside **`FUN_100001978`**.
8. Notice that `"Stephen's Top Down"` (`1000765dd`) is ALSO referenced at the top of the **exact same function** (`0x1000019b4`–`0x1000019b8`, passed to `InitWindow` at `0x1000019c4`)!

**Conclusion:** `FUN_100001978` is **`main()`**! Right-click `FUN_100001978` in the Listing or Decompiler, choose **Rename Function** (hotkey **`L`**), and rename it to **`main_game`**.

---

### Step 2.2: The Mystery of the Missing `"Health: "` String (And Where It Actually Went!)
When playing the game while alive, the top-left corner displays `"Health: 100.0"`.
Yet if you search Ghidra's Defined Strings for `"Health"`, **nothing comes up!** Why?

Look at `_main` in the Listing view just above `0x100001ccc` (where `"Game Over!"` is loaded), at addresses **`0x100001cb0`–`0x100001cc0`**:

```asm
0000000100001cb0: mov   w24, #0x8                 ; w24 = 8 (string length = 8 bytes)
0000000100001cb4: mov   x25, #0x6548              ; bits [15:0]  = 0x6548 -> 'H' (0x48), 'e' (0x65)
0000000100001cb8: movk  x25, #0x6c61, lsl #16     ; bits [31:16] = 0x6c61 -> 'a' (0x61), 'l' (0x6c)
0000000100001cbc: movk  x25, #0x6874, lsl #32     ; bits [47:32] = 0x6874 -> 't' (0x74), 'h' (0x68)
0000000100001cc0: movk  x25, #0x203a, lsl #48     ; bits [63:48] = 0x203a -> ':' (0x3a), ' ' (0x20)
```

Read those ASCII bytes in Little-Endian order (lowest byte first):
`48` (`'H'`), `65` (`'e'`), `61` (`'a'`), `6c` (`'l'`), `74` (`'t'`), `68` (`'h'`), `3a` (`':'`), `20` (`' '`) = **`"Health: "`**!

Because `"Health: "` is exactly 8 bytes long (164-bit register) and is used to initialize a `std::string` (`std::string knightsHealth = "Health: ";`), Clang's `-O2` optimizer combined with `libc++`'s **Small String Optimization (SSO)** didn't bother storing `"Health: "` in the string table at all! Instead, it constructed the 8 ASCII bytes as a 64-bit integer in register `x25` before the game loop, and on every frame (`0x100001d58`–`0x100001d60`) it dumps `x25` directly onto the stack (`str x25, [sp]`)!

---

## Part 3: Why Naive Patches Fail (Negative Health & The Disappearing Player)

Before we patch anything, let's examine the two classic traps that trip up reverse engineers on this binary — including **why your health went into negative numbers and why the player disappeared from the world!**

### Trap 1: Why Patching the `"Game Over!"` Branch in `_main` (`0x100001d54`) Makes the Player Disappear!

Look at how `_main` decides whether to draw `"Game Over!"` or `"Health: ..."` at **`0x100001d50`–`0x100001d64`**:

```asm
0000000100001d50: ldrb  w8, [sp, #0x210]          ; load 1 byte: knight.alive (sp + 0x190 + 0x80)
0000000100001d54: tbz   w8, #0x0, 0x100001f78     ; Test Bit 0 and Branch if Zero -> jump to 0x100001f78 ("Game Over!")
0000000100001d58: strb  w24, [sp, #0x17]          ; (Alive path): initialize SSO length = 8
0000000100001d5c: str   x25, [sp]                 ; write "Health: " onto stack
0000000100001d60: strb  wzr, [sp, #0x8]           ; null-terminate "Health: "
0000000100001d64: ldr   s0, [sp, #0x240]          ; load float: knight.health (sp + 0x190 + 0xb0)
0000000100001d68: sub   x8, x29, #0xe0            ; destination for std::to_string(health)
0000000100001d6c: bl    0x10006f308               ; call std::to_string(float)
```

And look at the target of that `tbz` jump at **`0x100001f78`**:
```asm
LAB_100001f78:
0000000100001f78: mov   x0, x19                   ; x0 = "Game Over!" (loaded into x19 at 0x100001cd0)
0000000100001f7c: mov   w1, #0x37                 ; posX = 55 (0x37)
0000000100001f80: mov   w2, #0x2d                 ; posY = 45 (0x2d)
0000000100001f84: mov   w3, #0x28                 ; fontSize = 40 (0x28)
0000000100001f88: mov   w4, #0x29e6               ; color RED lower 16 bits (R=230=0xe6, G=41=0x29)
0000000100001f8c: movk  w4, #0xff37, lsl #16      ; color RED upper 16 bits (B=55=0x37, A=255=0xff)
0000000100001f90: bl    0x100034730               ; call DrawText("Game Over!", 55, 45, 40, RED)
0000000100001f94: bl    0x10002026c               ; call EndDrawing()
0000000100001f98: bl    0x10001d604               ; call WindowShouldClose()
0000000100001f9c: tbz   w0, #0x0, 0x100001cd4     ; if window not closing (w0 == 0), loop back to BeginDrawing!
```

**What happens if a student simply NOPs the `tbz` branch at `0x100001d54` so the game never jumps to `LAB_100001f78`?**
1. When an enemy drains your health to `0.0`, the damage function (`0x100001644`) **still sets `knight.alive` (`[sp, #0x210]`, which is offset `0x80` of `knight`) to `0` (`false`)**!
2. At `0x100001d54`, because you NOPed the `tbz`, `_main` ignores the fact that `knight.alive == 0` and falls through to draw `"Health: -..."`.
3. Four lines later (`0x100001dd4`), `_main` calls `Character::tick` (`FUN_1000013e0`) to move and draw the knight.
4. **Look at the very first three instructions of `Character::tick` (`0x1000013e0`):**
   ```asm
   00000001000013e0: ldrb  w8, [x0, #0x80]        ; load knight.alive (offset 0x80)
   00000001000013e4: cmp   w8, #0x1               ; is knight.alive == 1?
   00000001000013e8: b.ne  0x100001640            ; if NOT 1 (dead!), jump straight to ret at 0x100001640!
   ```
   Because `knight.alive` is `0`, `Character::tick` **immediately returns at `0x1000013e8` without checking WASD keys, without calling `BaseCharacter::tick` (which draws the knight sprite), and without drawing the sword!**
   **Result:** The knight and sword **completely vanish from the world**, you cannot move, and the enemies sit on your invisible corpse driving `"Health: -..."` into negative numbers forever!

---

### Trap 2: Why Only NOPing `strb wzr, [x0, #0x80]` (`0x100001658`) Causes Negative Health & Glitchy Text!

Now look at the damage function `Character::takeDamage` (`FUN_100001644`):
```asm
0000000100001644: ldr   s1, [x0, #0xb0]           ; 1. s1 = this->health (offset 0xb0)
0000000100001648: fsub  s0, s1, s0                ; 2. s0 = this->health - damage
000000010000164c: str   s0, [x0, #0xb0]           ; 3. this->health = s0  <-- WRITES REDUCED HEALTH!
0000000100001650: fcmp  s0, #0.0                  ; 4. compare new health with 0.0
0000000100001654: b.hi  0x10000165c               ; 5. if new health > 0.0, jump to ret
0000000100001658: strb  wzr, [x0, #0x80]          ; 6. this->alive = 0    <-- KILLS THE PLAYER!
000000010000165c: ret                             ; 7. return
```

**What happens if you ONLY NOP line 6 (`0x100001658: strb wzr, [x0, #0x80]`)?**
- Line 2 (`fsub s0, s1, s0`) and Line 3 (`str s0, [x0, #0xb0]`) **still execute every single frame an enemy touches you!**
- Your health drops below `0.0` into negative numbers (`-10.0`, `-100.0`, `-1000.0`), and because `_main` only appends the first 5 characters of `std::to_string(health)` (`mov w3, #0x5` at `0x100001d7c`), the HUD displays ugly truncated negative numbers like `"Health: -123."`!
- Furthermore, if someone accidentally NOPed `0x1000015e4` (an older address from before assets were embedded), `0x1000015e4` is now `scvtf.2s v1, v1` inside `Character::tick`, which corrupts the sword rendering and breaks the player!

**How to Achieve True, Clean Invincibility:**
To make the knight **truly invincible** so that `Health: 100.0` **never decreases at all** and `alive` **never becomes 0**, you must stop `FUN_100001644` from writing the decreased health to `[x0, #0xb0]` in the first place!
As we will see in Part 7, you can do this with a **single 4-byte instruction change**:
- **Put `ret` (`c0 03 5f d6`) at `0x100001644`** (the first instruction of `FUN_100001644`) so `takeDamage` returns immediately without doing anything, **OR**
- **Put `nop` (`1f 20 03 d5`) at `0x10000164c` (`str s0, [x0, #0xb0]`) AND `0x100001658` (`strb wzr, [x0, #0x80]`)** so `this->health` at `[x0, #0xb0]` is never overwritten and stays `100.0` forever!

---

## Part 4: Discovering the Entire Game Architecture Without Symbols

Let's prove how a student starting with **zero prior knowledge of the source code** can discover every class, every function, and every struct offset in `game-stripped` using two independent methods in Ghidra.

### Discovery Method 1: Tracing from `_main` (`0x100001978`)

In `_main`, look at the two lines we found in Part 3 (`0x100001d50` and `0x100001d64`):
```asm
0000000100001d50: ldrb  w8, [sp, #0x210]          ; loads alive flag (1 byte)
...
0000000100001d64: ldr   s0, [sp, #0x240]          ; loads health (4-byte float)
```
Now scroll down 25 lines in `_main` to **`0x100001dd0`–`0x100001dd4`**:
```asm
0000000100001dcc: bl    0x10001db80               ; GetFrameTime() -> returns float deltaTime in s0
0000000100001dd0: add   x0, sp, #0x190            ; x0 = sp + 0x190 (pointer to the knight object on the stack!)
0000000100001dd4: bl    0x1000013e0               ; call FUN_1000013e0(x0 = &knight, s0 = deltaTime)
```
Look at the math:
- The knight object starts on `_main`'s stack at **`sp + 0x190`**.
- The alive byte is at **`sp + 0x210`**. Subtract the base address:
  $$\text{0x210} - \text{0x190} = \text{\textbf{0x80}}$$
  So offset **`+0x80`** inside the knight object is the **`alive` byte**!
- The health float is at **`sp + 0x240`**. Subtract the base address:
  $$\text{0x240} - \text{0x190} = \text{\textbf{0xb0}}$$
  So offset **`+0xb0`** inside the knight object is the **`health` float**!

Now scroll down in `_main` to **`0x100001eec`–`0x100001f10`**:
```asm
0000000100001eec: bl    0x10001db80               ; GetFrameTime() -> s0 = deltaTime
0000000100001ef0: ldr   x8, [sp, #0xf0]           ; x8 = vptr of Enemy #1 (goblin at sp + 0xf0)
0000000100001ef4: ldr   x8, [x8]                  ; x8 = vptr[0] (virtual function #0)
0000000100001ef8: add   x0, sp, #0xf0             ; x0 = &goblin
0000000100001efc: blr   x8                        ; virtual call: goblin.tick(deltaTime)
0000000100001f00: bl    0x10001db80               ; GetFrameTime() -> s0 = deltaTime
0000000100001f04: ldr   x8, [sp, #0x40]           ; x8 = vptr of Enemy #2 (slime at sp + 0x40)
0000000100001f08: ldr   x8, [x8]                  ; x8 = vptr[0] (virtual function #0)
0000000100001f0c: add   x0, sp, #0x40             ; x0 = &slime
0000000100001f10: blr   x8                        ; virtual call: slime.tick(deltaTime)
```
Where was the object at `sp + 0xf0` (goblin) constructed? Scroll up in `_main` to **`0x100001bb4`–`0x100001bc0`**:
```asm
0000000100001bb4: add   x0, sp, #0xf0             ; x0 = &goblin
0000000100001bb8: sub   x1, x29, #0xe0            ; x1 = &goblin_idle_texture
0000000100001bbc: add   x2, sp, #0xdc             ; x2 = &goblin_run_texture
0000000100001bc0: bl    0x100001704               ; call Enemy constructor (FUN_100001704)!
```
Double-click `FUN_100001704` (`Enemy::Enemy`). Look at lines `0x100001728`–`0x100001730`:
```asm
0000000100001728: adrp  x8, 147 ; 0x100094000
000000010000172c: add   x8, x8, #0x78             ; x8 = 0x100094078 (Enemy's vptr!)
0000000100001730: str   x8, [x0]                  ; store vptr at offset +0x00 of Enemy!
```
Double-click **`0x100094078`** in Ghidra to view the `Enemy` vtable in `__DATA_CONST,__const`:
- At `0x100094078` (`vptr[0]`): pointer to **`0x1000017a8`** (`Enemy::tick`)!
- At `0x100094080` (`vptr[1]`): pointer to **`0x1000018b4`** (`Enemy::getScreenPos`)!

Now double-click **`0x1000017a8`** (`Enemy::tick`) and look at the bottom of that function (`0x100001870`–`0x100001898`):
```asm
0000000100001870: bl    0x100046a50               ; CheckCollisionRecs(targetRec, enemyRec)
0000000100001874: cbz   w0, 0x10000189c           ; if w0 == 0 (not touching player), jump to epilogue
0000000100001878: ldr   x0, [x19, #0x88]          ; x0 = this->target (pointer to the knight!)
000000010000187c: ldr   s0, [x19, #0x90]          ; s0 = this->damagePerSec (10.0f)
0000000100001880: fmul  s0, s8, s0                ; s0 = deltaTime * damagePerSec
... (epilogue restores registers) ...
0000000100001898: b     0x100001644               ; TAIL-CALL to FUN_100001644 (Character::takeDamage)!
```
You just traced from `"Game Over!"` -> `_main` -> `Enemy` constructor -> `Enemy` vtable -> `Enemy::tick` -> **`0x100001644` (`Character::takeDamage`)** without needing a single symbol!

---

### Discovery Method 2: Using Unstrippable C++ RTTI Strings (`0x1000715b0`)

There is an even faster shortcut for any C++ binary with virtual functions!
Open **Window → Defined Strings** and filter for **`Character`** or **`Enemy`**:
1. At **`0x1000715b0`**: `"13BaseCharacter"`
2. At **`0x1000715c0`**: `"9Character"`
3. At **`0x1000715d8`**: `"5Enemy"`

Why are those class names in a stripped binary? Because C++ Run-Time Type Information (`type_info`) stores the mangled class name in `__TEXT,__const`, and `strip` only removes the symbol table, never constant data!
- Follow the XREF from `"9Character"` (`0x1000715c0`) -> `0x100094058` (`__ZTI9Character` typeinfo) -> right above it at `0x100094040` is the **`Character` vtable** (`0x1000013e0` = `Character::tick`, `0x1000013b8` = `Character::getScreenPos`)!
- Follow the XREF from `"5Enemy"` (`0x1000715d8`) -> `0x100094090` (`__ZTI5Enemy` typeinfo) -> right above it at `0x100094078` is the **`Enemy` vtable** (`0x1000017a8` = `Enemy::tick`, `0x1000018b4` = `Enemy::getScreenPos`)!

---

## Part 5: Exact Memory Map — Stack Frame & C++ Class Layouts

### 5.1 Complete Function Address Table (`0x100000fd0` – `0x100001fec`)

Rename these 15 functions in Ghidra (press **`L`** on each function) to turn the stripped binary into a fully labeled program:

| Virtual Address | Stripped Name | Original C++ Method Signature | Size | Purpose |
|---|---|---|---|---|
| `0x100000fd0` | `FUN_100000fd0` | `BaseCharacter::BaseCharacter()` | 96 B | Initializes base character fields, speed=`4.0f`, scale=`4.0f`, alive=`1`. |
| `0x100001034` | `FUN_100001034` | `BaseCharacter::undoMovement()` | 12 B | Copies `worldPosLastFrame` (`+0x4c`) back into `worldPos` (`+0x44`). |
| `0x100001040` | `FUN_100001040` | `BaseCharacter::getCollisionRec()` | 88 B | Returns `{ screenPos.x, screenPos.y, width*scale, height*scale }` in `s0..s3`. |
| `0x100001098` | `FUN_100001098` | `BaseCharacter::tick(float)` | 372 B | Advances animation frame, normalizes & scales `velocity`, updates `worldPos`, draws sprite. |
| `0x10000120c` | `FUN_10000120c` | `Character::Character(int, int)` (`C2`) | 424 B | Calls `BaseCharacter()`, sets `health=100.0f`, loads embedded sword & knight textures. |
| `0x1000013b4` | `FUN_1000013b4` | `Character::Character(int, int)` (`C1`) | 4 B | Single instruction `b 0x10000120c` (complete object constructor alias). |
| `0x1000013b8` | `FUN_1000013b8` | `Character::getScreenPos()` | 40 B | Centers knight in window: `winSize*0.5 - scale*(0.5*spriteSize)`. |
| `0x1000013e0` | `FUN_1000013e0` | `Character::tick(float)` | 612 B | Returns if `!alive`; reads WASD keys; calls `BaseCharacter::tick`; computes & draws sword. |
| `0x100001644` | `FUN_100001644` | `Character::takeDamage(float)` | 28 B | Subtracts `damage` from `health` (`+0xb0`); if `<= 0.0f`, sets `alive` (`+0x80`) to `0`. |
| `0x100001660` | `FUN_100001660` | `Enemy::Enemy(Vector2, Texture2D, Texture2D)` (`C2`) | 164 B | Base constructor for `Enemy`; sets `damagePerSec=10.0f`, `radius=25.0f`, `speed=3.5f`. |
| `0x100001704` | `FUN_100001704` | `Enemy::Enemy(Vector2, Texture2D, Texture2D)` (`C1`) | 164 B | Complete constructor for `Enemy` (called by `_main` for goblin and slime). |
| `0x1000017a8` | `FUN_1000017a8` | `Enemy::tick(float)` | 268 B | Returns if `!alive`; chases `target`; calls `BaseCharacter::tick`; damages knight on collision. |
| `0x1000018b4` | `FUN_1000018b4` | `Enemy::getScreenPos()` | 24 B | Returns `worldPos - target->worldPos` using SIMD `fsub.2s`. |
| `0x1000018cc` | `FUN_1000018cc` | `Prop::Prop(Vector2, Texture2D)` (`C2`) | 32 B | Initializes prop `texture`, `worldPos`, and `scale=4.0f`. |
| `0x1000018ec` | `FUN_1000018ec` | `Prop::Prop(Vector2, Texture2D)` (`C1`) | 32 B | Complete constructor for `Prop` (called by `_main` for Rock and Log). |
| `0x10000190c` | `FUN_10000190c` | `Prop::Render(Vector2)` | 72 B | Computes `worldPos - knightPos` and calls `DrawTextureEx`. |
| `0x100001954` | `FUN_100001954` | `Prop::getCollisionRec(Vector2)` | 36 B | Returns `{ screenPos.x, screenPos.y, tex.width*scale, tex.height*scale }`. |
| `0x100001978` | `FUN_100001978` | `main()` | 1656 B | Initializes window, loads embedded textures, runs 60 FPS game loop. |

---

### 5.2 Complete Byte-for-Byte C++ Object Layouts

#### `BaseCharacter` (Size: `0x84` = 132 bytes, padded to `0x88` in `Enemy`)
| Offset | Size | Type | Field Name | Initial Value | How It Is Accessed in Assembly |
|---|---|---|---|---|---|
| `+0x00` | 8 B | `void**` | `vptr` | `0x100094010` | `ldr x8, [x0]` |
| `+0x08` | 20 B | `Texture2D` | `texture` | `{0}` (id, width, height, mipmaps, format) | `stur q0, [x0, #0x8]` + `str w8, [x0, #0x18]` |
| `+0x1c` | 20 B | `Texture2D` | `idle` | `{0}` | `stur q0, [x0, #0x1c]` + `str w8, [x0, #0x2c]` |
| `+0x30` | 20 B | `Texture2D` | `run` | `{0}` | `str q0, [x0, #0x30]` + `str w8, [x0, #0x40]` |
| `+0x44` | 8 B | `Vector2` | `worldPos` | `{0.0f, 0.0f}` | `ldur x8, [x0, #0x44]` / `stur d1, [x19, #0x44]` |
| `+0x4c` | 8 B | `Vector2` | `worldPosLastFrame` | `{0.0f, 0.0f}` | `ldur x8, [x0, #0x4c]` |
| `+0x54` | 4 B | `float` | `rightLeft` | `1.0f` (`0x3f800000`) | `ldr s0, [x19, #0x54]` |
| `+0x58` | 4 B | `float` | `runningTime` | `0.0f` | `ldr s1, [x0, #0x58]` |
| `+0x5c` | 4 B | `int` | `frame` | `0` | `ldp w9, w10, [x19, #0x5c]` |
| `+0x60` | 4 B | `int` | `maxFrames` | `6` | `ldr w10, [x19, #0x60]` |
| `+0x64` | 4 B | `float` | `updateTime` | `1.0f/12.0f` (`0x3daaaaab`) | `ldr s1, [x0, #0x64]` |
| `+0x68` | 4 B | `float` | `speed` | `4.0f` (`0x40800000`) | `ldr s2, [x19, #0x68]` |
| `+0x6c` | 4 B | `float` | `width` | `16.0f` (`tex.width / 6`) | `ldr s2, [x19, #0x6c]` |
| `+0x70` | 4 B | `float` | `height` | `16.0f` (`tex.height`) | `ldp s2, s0, [x19, #0x70]` |
| `+0x74` | 4 B | `float` | `scale` | `4.0f` (`0x40800000`) | `ldr s1, [x0, #0x74]` |
| `+0x78` | 8 B | `Vector2` | `velocity` | `{0.0f, 0.0f}` (`+0x78`=x, `+0x7c`=y) | `ldr d0, [x19, #0x78]` / `str xzr, [x19, #0x78]` |
| `+0x80` | 1 B | `bool` | `alive` | `1` (`true`) | `ldrb w8, [x0, #0x80]` / `strb wzr, [x0, #0x80]` |
| `+0x81` | 3 B | padding | — | — | Aligns next 4-byte field to `+0x84` |

#### `Character` (Inherits `BaseCharacter` `+0x00..+0x83`; Total Size: `0xb8` = 184 bytes)
| Offset | Size | Type | Field Name | Initial Value | How It Is Accessed in Assembly |
|---|---|---|---|---|---|
| `+0x00` | 8 B | `void**` | `vptr` | `0x100094040` | Overwrites `BaseCharacter` vptr in `Character::Character` |
| `+0x84` | 4 B | `int` | `windowWidth` | `384` (`0x180`) | `stp w21, w20, [x0, #0x84]` |
| `+0x88` | 4 B | `int` | `windowHeight` | `384` (`0x180`) | `ldur d0, [x0, #0x84]` (loads both ints at once!) |
| `+0x8c` | 20 B | `Texture2D` | `weapon` | `weapon_sword.png` (`16x16`) | `stur q0, [x19, #0x8c]` + `str w8, [x19, #0x9c]` |
| `+0xa0` | 16 B | `Rectangle` | `weaponCollisionRec` | `{0, 0, 0, 0}` | `stp s9, s1, [x19, #0xa0]` + `str d0, [x19, #0xa8]` |
| **`+0xb0`** | **4 B** | **`float`** | **`health`** | **`100.0f` (`0x42c80000`)** | **`ldr s1, [x0, #0xb0]` / `str s0, [x0, #0xb0]`** |

#### `Enemy` (Inherits `BaseCharacter` `+0x00..+0x83`; Total Size: `0x98` = 152 bytes)
| Offset | Size | Type | Field Name | Initial Value | How It Is Accessed in Assembly |
|---|---|---|---|---|---|
| `+0x00` | 8 B | `void**` | `vptr` | `0x100094078` | Overwrites `BaseCharacter` vptr in `Enemy::Enemy` |
| `+0x84` | 4 B | padding | — | — | Aligns 8-byte pointer `target` to `+0x88` |
| `+0x88` | 8 B | `Character*` | `target` | `&knight` (`sp + 0x190`) | `ldr x0, [x19, #0x88]` |
| `+0x90` | 4 B | `float` | `damagePerSec` | `10.0f` (`0x41200000`) | `ldr s0, [x19, #0x90]` |
| `+0x94` | 4 B | `float` | `radius` | `25.0f` (`0x41c80000`) | `ldr s1, [x19, #0x94]` |

#### `Prop` (No virtual functions, so NO `vptr` at `+0x00`! Total Size: `0x20` = 32 bytes)
| Offset | Size | Type | Field Name | Initial Value | How It Is Accessed in Assembly |
|---|---|---|---|---|---|
| `+0x00` | 20 B | `Texture2D` | `texture` | Rock or Log texture | `str q2, [x0]` + `str w8, [x0, #0x10]` |
| `+0x14` | 8 B | `Vector2` | `worldPos` | `{600, 300}` or `{400, 500}` | `stp s0, s1, [x0, #0x14]` |
| `+0x1c` | 4 B | `float` | `scale` | `4.0f` (`0x40800000`) | `str w8, [x0, #0x1c]` |

#### `_main` Stack Frame Layout (`sp` inside `_main`)
In `_main` (`0x100001978`), `sp` is decremented by `0x90` + `0x2c0` = `0x350` (848 bytes), with `x29 = sp + 0x340`:
- `sp + 0x00` .. `sp + 0x17`: Temporary space / `std::string knightsHealth` (24 bytes)
- `sp + 0x40` .. `sp + 0xd7`: **`Enemy slime`** (`0x98` bytes! Note: `slime.alive` is at `sp + 0x40 + 0x80` = **`sp + 0xc0`**, `slime.target` is at `sp + 0x40 + 0x88` = **`sp + 0xc8`**)
- `sp + 0xf0` .. `sp + 0x187`: **`Enemy goblin`** (`0x98` bytes! Note: `goblin.alive` is at `sp + 0xf0 + 0x80` = **`sp + 0x170`**, `goblin.target` is at `sp + 0xf0 + 0x88` = **`sp + 0x178`**)
- `sp + 0x190` .. `sp + 0x247`: **`Character knight`** (`0xb8` bytes! Note: `knight.worldPos` is at `sp + 0x190 + 0x44` = **`sp + 0x1d4`**, `knight.alive` is at `sp + 0x190 + 0x80` = **`sp + 0x210`**, `knight.weaponCollisionRec` is at `sp + 0x190 + 0xa0` = **`sp + 0x230`**, `knight.health` is at `sp + 0x190 + 0xb0` = **`sp + 0x240`**)
- `x29 - 0xc8` (`sp + 0x278`): **`Prop props[2]`** (`props[0]` Rock at `x20`, `props[1]` Log at `x20 + 0x20`)
- `x29 - 0xf4` (`sp + 0x24c`): **`Texture2D map`** (`x21`)

Look how every single stack offset in `_main` is now 100% accounted for:
- Why does `0x100001f40` do `strb wzr, [sp, #0x170]` when you click the mouse? Because `sp + 0x170` is `goblin.alive = false`!
- Why does `0x100001f64` do `strb wzr, [sp, #0xc0]` when you click the mouse? Because `sp + 0xc0` is `slime.alive = false`!
- Why did `0x100001c88` do `str x8, [sp, #0x178]` and `str x8, [sp, #0xc8]`? That's the loop `for (auto enemy : enemies) enemy->setTarget(&knight);` setting `goblin.target = &knight` and `slime.target = &knight`!

---

## Part 6: Complete Line-by-Line Assembly Walkthrough of the Game

Here is the complete annotated disassembly of the core game functions in `game-stripped`.

### 6.1 `BaseCharacter::BaseCharacter()` (`0x100000fd0` – `0x100001030`)
```asm
; Input: x0 = this (BaseCharacter*)
0000000100000fd0: adrp    x8, 148 ; 0x100094000         ; page of BaseCharacter vtable
0000000100000fd4: add     x8, x8, #0x10                 ; x8 = 0x100094010 (BaseCharacter vptr)
0000000100000fd8: str     x8, [x0]                      ; this->vptr = 0x100094010
0000000100000fdc: movi.2d v0, #0000000000000000         ; q0 = 16 bytes of zeros
0000000100000fe0: stur    q0, [x0, #0x8]                ; zero-initialize texture, idle, run, worldPos, worldPosLastFrame
0000000100000fe4: stur    q0, [x0, #0x18]
0000000100000fe8: stur    q0, [x0, #0x28]
0000000100000fec: stur    q0, [x0, #0x38]
0000000100000ff0: stur    q0, [x0, #0x44]
0000000100000ff4: adrp    x8, 113 ; 0x100071000         ; page of float constants (__TEXT,__const)
0000000100000ff8: ldr     d0, [x8, #0x580]              ; load 8 bytes from 0x100071580: {1.0f, 0.0f}
0000000100000ffc: stur    d0, [x0, #0x54]               ; this->rightLeft = 1.0f (+0x54), this->runningTime = 0.0f (+0x58)
0000000100001000: adrp    x8, 112 ; 0x100071000
0000000100001004: ldr     d0, [x8, #0x588]              ; load 8 bytes from 0x100071588: {int 0, int 6}
0000000100001008: stur    d0, [x0, #0x5c]               ; this->frame = 0 (+0x5c), this->maxFrames = 6 (+0x60)
000000010000100c: adrp    x8, 112 ; 0x100071000
0000000100001010: ldr     q0, [x8, #0x5a0]              ; load 16 bytes from 0x1000715a0: {1.0f/12.0f, 4.0f, 0.0f, 0.0f}
0000000100001014: stur    q0, [x0, #0x64]               ; updateTime=1/12 (+0x64), speed=4.0f (+0x68), width=0 (+0x6c), height=0 (+0x70)
0000000100001018: adrp    x8, 112 ; 0x100071000
000000010000101c: ldr     d0, [x8, #0x590]              ; load 8 bytes from 0x100071590: {4.0f, 0.0f}
0000000100001020: stur    d0, [x0, #0x74]               ; this->scale = 4.0f (+0x74), this->velocity.x = 0.0f (+0x78)
0000000100001024: str     wzr, [x0, #0x7c]              ; this->velocity.y = 0.0f (+0x7c)
0000000100001028: mov     w8, #0x1                      ; w8 = 1 (true)
000000010000102c: strb    w8, [x0, #0x80]               ; this->alive = true (+0x80)
0000000100001030: ret
```

### 6.2 `BaseCharacter::undoMovement()` (`0x100001034` – `0x10000103c`)
```asm
; Input: x0 = this (BaseCharacter*)
0000000100001034: ldur    x8, [x0, #0x4c]               ; load 8-byte Vector2 worldPosLastFrame (+0x4c) into x8
0000000100001038: stur    x8, [x0, #0x44]               ; store x8 into worldPos (+0x44)
000000010000103c: ret
```

### 6.3 `BaseCharacter::getCollisionRec()` (`0x100001040` – `0x100001094`)
```asm
; Input: x0 = this (BaseCharacter*)
; Output: Rectangle {x, y, width, height} in s0, s1, s2, s3
0000000100001040: stp     d9, d8, [sp, #-0x30]!         ; allocate 48B stack frame, save d8, d9
0000000100001044: stp     x20, x19, [sp, #0x10]         ; save x19, x20
0000000100001048: stp     x29, x30, [sp, #0x20]         ; save fp, lr
000000010000104c: add     x29, sp, #0x20                ; set fp
0000000100001050: mov     x19, x0                       ; save 'this' in callee-saved x19
0000000100001054: ldr     x8, [x0]                      ; x8 = this->vptr
0000000100001058: ldr     x8, [x8, #0x8]                ; x8 = vptr[1] (virtual getScreenPos)
000000010000105c: blr     x8                            ; call getScreenPos() -> returns s0 (x), s1 (y)
0000000100001060: mov.16b v8, v0                        ; save screenPos.x in s8
0000000100001064: ldr     x8, [x19]                     ; x8 = this->vptr
0000000100001068: ldr     x8, [x8, #0x8]                ; x8 = vptr[1] (virtual getScreenPos)
000000010000106c: mov     x0, x19                       ; x0 = this
0000000100001070: blr     x8                            ; call getScreenPos() again -> s1 = screenPos.y
0000000100001074: ldp     s3, s0, [x19, #0x70]          ; s3 = this->height (+0x70), s0 = this->scale (+0x74)
0000000100001078: ldr     s2, [x19, #0x6c]              ; s2 = this->width (+0x6c)
000000010000107c: fmul    s2, s2, s0                    ; s2 = width * scale (Rectangle.width)
0000000100001080: fmul    s3, s0, s3                    ; s3 = scale * height (Rectangle.height)
0000000100001084: mov.16b v0, v8                        ; s0 = screenPos.x (s1 already has screenPos.y)
0000000100001088: ldp     x29, x30, [sp, #0x20]
000000010000108c: ldp     x20, x19, [sp, #0x10]
0000000100001090: ldp     d9, d8, [sp], #0x30
0000000100001094: ret                                   ; returns Rectangle in s0, s1, s2, s3
```

### 6.4 `BaseCharacter::tick(float)` (`0x100001098` – `0x100001208`)
*(Wait — look closely at lines `0x1000010d4`–`0x1000010e8` below! In the original C++ code, `if (frame > maxFrames) frame = 0;` has an off-by-one bug: `maxFrames` is `6`, so valid 0-indexed frames on the 6-frame spritesheet are `0..5`. Because the source used `frame > maxFrames` instead of `frame >= maxFrames`, `frame` briefly reaches `6` (past the right edge of the texture), which is why the sprite flickers for 1/12th of a second if you watch closely!)*
```asm
; Input: x0 = this, s0 = deltaTime
0000000100001098: sub     sp, sp, #0x70
000000010000109c: stp     d11, d10, [sp, #0x30]
00000001000010a0: stp     d9, d8, [sp, #0x40]
00000001000010a4: stp     x20, x19, [sp, #0x50]
00000001000010a8: stp     x29, x30, [sp, #0x60]
00000001000010ac: add     x29, sp, #0x60
00000001000010b0: mov     x19, x0                       ; x19 = this
00000001000010b4: ldur    x8, [x0, #0x44]               ; x8 = this->worldPos
00000001000010b8: stur    x8, [x0, #0x4c]               ; this->worldPosLastFrame = this->worldPos
00000001000010bc: ldr     s1, [x0, #0x58]               ; s1 = this->runningTime
00000001000010c0: fadd    s0, s0, s1                    ; s0 = runningTime + deltaTime
00000001000010c4: str     s0, [x0, #0x58]               ; this->runningTime = s0
00000001000010c8: ldr     s1, [x0, #0x64]               ; s1 = this->updateTime (1/12s)
00000001000010cc: fcmp    s0, s1                        ; compare runningTime with updateTime
00000001000010d0: b.lt    0x1000010ec                   ; if runningTime < updateTime, skip frame advance
00000001000010d4: ldp     w9, w10, [x19, #0x5c]         ; w9 = frame (+0x5c), w10 = maxFrames (+0x60 = 6)
00000001000010d8: add     w11, w9, #0x1                 ; w11 = frame + 1
00000001000010dc: stp     wzr, w11, [x19, #0x58]        ; runningTime = 0.0f (+0x58), frame = frame + 1 (+0x5c)
00000001000010e0: cmp     w9, w10                       ; compare old_frame (w9) with maxFrames (6)
00000001000010e4: b.lt    0x1000010ec                   ; if old_frame < 6 (i.e. new frame <= 6), skip reset
00000001000010e8: str     wzr, [x19, #0x5c]             ; this->frame = 0
00000001000010ec: ldr     d0, [x19, #0x78]              ; d0 = this->velocity {x, y}
00000001000010f0: fmul.2s v1, v0, v0                    ; v1 = {vel.x^2, vel.y^2}
00000001000010f4: mov     s1, v1[1]                     ; s1 = vel.y^2
00000001000010f8: fmadd   s2, s0, s0, s1                ; s2 = vel.x^2 + vel.y^2
00000001000010fc: fcmp    s2, #0.0                      ; is velocity length == 0.0?
0000000100001100: b.eq    0x100001158                   ; if not moving, jump to idle texture branch (0x100001158)
... (normalizes velocity, scales by speed at +0x68, adds to worldPos at +0x44, sets rightLeft at +0x54, copies run texture +0x30 to texture +0x08) ...
000000010000116c: str     xzr, [x19, #0x78]             ; this->velocity = {0.0f, 0.0f}
... (calls virtual getScreenPos and DrawTexturePro to render character) ...
```

### 6.5 `Character::tick(float)` (`0x1000013e0` – `0x100001640`)
```asm
; Input: x0 = this (Character*), s0 = deltaTime
00000001000013e0: ldrb    w8, [x0, #0x80]               ; w8 = this->alive
00000001000013e4: cmp     w8, #0x1                      ; is alive == 1?
00000001000013e8: b.ne    0x100001640                   ; IF DEAD (alive != 1), JUMP TO RET AT 0x100001640!
...
0000000100001410: mov     w0, #0x41                     ; KEY_A = 65 (0x41)
0000000100001414: bl      0x10001bb98                   ; IsKeyDown(KEY_A)
0000000100001418: cbz     w0, 0x10000142c               ; if not pressed, skip
000000010000141c: ldr     s0, [x19, #0x78]              ; s0 = velocity.x
0000000100001420: fmov    s1, #-1.00000000
0000000100001424: fadd    s0, s0, s1                    ; velocity.x -= 1.0f
0000000100001428: str     s0, [x19, #0x78]
000000010000142c: mov     w0, #0x44                     ; KEY_D = 68 (0x44) -> velocity.x += 1.0f
...
0000000100001448: mov     w0, #0x57                     ; KEY_W = 87 (0x57) -> velocity.y -= 1.0f
...
0000000100001464: mov     w0, #0x53                     ; KEY_S = 83 (0x53) -> velocity.y += 1.0f
...
0000000100001480: mov     x0, x19
0000000100001484: mov.16b v0, v8
0000000100001488: bl      0x100001098                   ; call BaseCharacter::tick(deltaTime)
... (computes weaponCollisionRec at +0xa0 and draws weapon sword) ...
0000000100001640: ret
```

### 6.6 `Character::takeDamage(float)` (`0x100001644` – `0x10000165c`)
```asm
; Input: x0 = this (Character*), s0 = damage (float)
0000000100001644: ldr     s1, [x0, #0xb0]               ; Bytes: 01 b0 40 bd | s1 = this->health
0000000100001648: fsub    s0, s1, s0                    ; Bytes: 20 38 20 1e | s0 = s1 - s0 (health - damage)
000000010000164c: str     s0, [x0, #0xb0]               ; Bytes: 00 b0 00 bd | this->health = s0
0000000100001650: fcmp    s0, #0.0                      ; Bytes: 08 20 20 1e | compare new health with 0.0f
0000000100001654: b.hi    0x10000165c                   ; Bytes: 48 00 00 54 | if health > 0.0f, jump to ret
0000000100001658: strb    wzr, [x0, #0x80]              ; Bytes: 1f 00 02 39 | this->alive = 0 (false)
000000010000165c: ret                                   ; Bytes: c0 03 5f d6 | return to caller
```

### 6.7 `Enemy::tick(float)` (`0x1000017a8` – `0x1000018b0`)
```asm
; Input: x0 = this (Enemy*), s0 = deltaTime (float)
00000001000017a8: stp     d13, d12, [sp, #-0x50]!
... (saves registers) ...
00000001000017c0: ldrb    w8, [x0, #0x80]               ; w8 = enemy->alive
00000001000017c4: cmp     w8, #0x1                      ; is enemy alive?
00000001000017c8: b.ne    0x10000189c                   ; if dead, jump to epilogue and return!
00000001000017cc: mov.16b v8, v0                        ; s8 = deltaTime
00000001000017d0: mov     x19, x0                       ; x19 = this (enemy)
00000001000017d4: ldr     x0, [x0, #0x88]               ; x0 = this->target (&knight)
... (calls target->getScreenPos() and this->getScreenPos(), subtracts them into velocity at +0x78) ...
0000000100001810: fsqrt   s0, s0                        ; s0 = Vector2Length(velocity)
0000000100001814: ldr     s1, [x19, #0x94]              ; s1 = this->radius (25.0f)
0000000100001818: fcmp    s0, s1                        ; compare distance to target with radius (25.0f)
000000010000181c: b.pl    0x100001824                   ; if distance >= 25.0f, keep moving
0000000100001820: str     xzr, [x19, #0x78]             ; else velocity = {0, 0} (stop when on top of player)
0000000100001824: mov     x0, x19
0000000100001828: mov.16b v0, v8
000000010000182c: bl      0x100001098                   ; call BaseCharacter::tick(deltaTime)
0000000100001830: ldr     x0, [x19, #0x88]              ; x0 = this->target (&knight)
0000000100001834: bl      0x100001040                   ; target->getCollisionRec() -> s0..s3
...
0000000100001848: mov     x0, x19                       ; x0 = this (enemy)
000000010000184c: bl      0x100001040                   ; this->getCollisionRec() -> moved into s4..s7
...
0000000100001870: bl      0x100046a50                   ; CheckCollisionRecs(targetRec, enemyRec)
0000000100001874: cbz     w0, 0x10000189c               ; if no collision (w0 == 0), jump to epilogue
0000000100001878: ldr     x0, [x19, #0x88]              ; x0 = this->target (&knight)
000000010000187c: ldr     s0, [x19, #0x90]              ; s0 = this->damagePerSec (10.0f)
0000000100001880: fmul    s0, s8, s0                    ; s0 = deltaTime * damagePerSec
... (restores stack frame) ...
0000000100001898: b       0x100001644                   ; TAIL-CALL to Character::takeDamage(&knight, damage)!
```

---

## Part 7: The Master Modding & Patching Guide (7 Complete Hacks)

To patch any instruction in Ghidra:
1. Press **`G`** in the Listing view and type the Virtual Address (e.g., `0x100001644`).
2. Right-click the instruction → **Patch Instruction** (or press **`Cmd+Shift+G`** / **`P`** depending on your keybindings).
3. Type the replacement mnemonic and operands, then press **Enter**.

---

### Hack 1: True Invincibility — Health Stays `100.0` Forever (Recommended CTF Solution)

Instead of letting health drop into negative numbers, stop `takeDamage` (`0x100001644`) before it ever modifies `[x0, #0xb0]` or `[x0, #0x80]`.

**Way 1A (Fastest — 1 Instruction): Early Return at `0x100001644`**
- Jump to **`0x100001644`** (`ldr s1, [x0, #0xb0]`).
- Patch it to:
  ```asm
  ret
  ```
  *(Bytes change from `01 b0 40 bd` to `c0 03 5f d6`.)*
- **Why it works:** Because `takeDamage` has no stack frame prologue (`sp` has not been modified), executing `ret` on the first line immediately returns to the caller! `health` stays `100.0` forever and `alive` stays `1` forever.

**Way 1B (Surgical — NOP the Store to Health and Alive):**
- Jump to **`0x10000164c`** (`str s0, [x0, #0xb0]`) and patch it to **`nop`** (`1f 20 03 d5`).
- Jump to **`0x100001658`** (`strb wzr, [x0, #0x80]`) and patch it to **`nop`** (`1f 20 03 d5`).
- **Why it works:** `ldr s1, [x0, #0xb0]` always loads `100.0f`, `fsub` computes `~99.83f` in temporary register `s0`, the `nop` at `0x10000164c` prevents `s0` from ever being written back to `this->health` in RAM, and `this->alive` is never cleared.

---

### Hack 2: Vampire Mode — Enemy Attacks HEAL You Instead of Hurting You!

Look at `0x100001648` inside `takeDamage`:
```asm
0000000100001648: fsub  s0, s1, s0      ; Bytes: 20 38 20 1e (health = health - damage)
```
- Jump to **`0x100001648`**, right-click → **Patch Instruction**, and change `fsub` to **`fadd`**:
  ```asm
  fadd  s0, s1, s0
  ```
  *(Bytes change from `20 38 20 1e` to `20 28 20 1e` — literally a 1-bit change!)*
- **Result:** Every second an enemy touches you, your health **increases** by `+10.0` (`100.0` -> `110.0` -> `250.0`...)!

---

### Hack 3: God Health — Start the Game with `1000.0` or `9984.0` Health

Where is `knight.health` initialized to `100.0f`?
Jump to `Character::Character` at **`0x10000124c`–`0x100001250`**:
```asm
000000010000124c: mov   x8, #0x42c8000000000000 ; upper 32 bits = 0x42c80000 (100.0f), lower 32 bits = 0
0000000100001250: stur  x8, [x0, #0xac]         ; stores 0 to +0xac and 100.0f to +0xb0 (this->health)!
```
- Patch **`0x10000124c`** from `mov x8, #0x42c8000000000000` to:
  ```asm
  mov   x8, #0x461c000000000000
  ```
  *(In IEEE-754 float, `0x461c0000` is **`9984.0f`**, or use `#0x447a000000000000` for **`1000.0f`**!)*

---

### Hack 4: Super Speed — Multiply Player Movement Speed

Where does `BaseCharacter` initialize `this->speed` (`+0x68`) to `4.0f`?
In `BaseCharacter::BaseCharacter` (`0x100001010`), it loads 16 bytes from the constant pool at **`0x1000715a0`**:
- `0x1000715a0`: `ab aa aa 3d` (`1.0f / 12.0f` = `updateTime` at `+0x64`)
- **`0x1000715a4`**: `00 00 80 40` (`4.0f` = `speed` at `+0x68`)
- If you change the 4 bytes at **`0x1000715a4`** from `00 00 80 40` (`4.0f`) to **`00 00 20 41`** (`10.0f`) or **`00 00 80 41`** (`16.0f`), the knight runs 2.5× or 4× faster! (Note: `Enemy` overwrites its own `speed` at `+0x68` with `3.5f` at `0x1000016f0` and `0x100001794`, so changing `0x1000715a4` speeds up **only the player**, not the enemies!).

---

### Hack 5: Freeze All Enemies in Place

In `Enemy::Enemy` (`C1` constructor called by `_main`), look at **`0x100001790`–`0x100001794`**:
```asm
0000000100001790: mov   w8, #0x40600000         ; 0x40600000 = 3.5f (enemy speed)
0000000100001794: str   w8, [x0, #0x68]         ; this->speed = 3.5f
```
- Patch **`0x100001794`** to:
  ```asm
  str   wzr, [x0, #0x68]
  ```
- **Result:** Every enemy's `speed` is set to `0.0f` (`wzr`). They still animate in place, but can never chase you!

---

### Hack 6: Auto-Kill Aura — Kill Enemies Just by Touching Them With Your Sword (No Clicking!)

Look at `_main` at **`0x100001f14`–`0x100001f64`**:
```asm
0000000100001f14: mov   w0, #0x0                ; MOUSE_LEFT_BUTTON = 0
0000000100001f18: bl    0x10001bbd0             ; IsMouseButtonPressed(0)
0000000100001f1c: cbz   w0, 0x100001f68         ; if NOT clicked, skip enemy sword collision checks!
```
- Patch **`0x100001f1c`** (`cbz w0, 0x100001f68`) to **`nop`** (`1f 20 03 d5`)!
- **Result:** The game checks sword collision **every single frame** even without clicking the mouse! Any enemy that touches your sword dies instantly!

---

### Hack 7: No-Clip / Ghost Mode — Walk Through Rocks, Logs, and Map Borders

Whenever you hit the edge of the map (`0x100001e24`) or collide with a `Prop` (`0x100001e88` and `0x100001ee8`), `_main` calls `BaseCharacter::undoMovement()` at **`0x100001034`**:
```asm
0000000100001034: ldur  x8, [x0, #0x4c]         ; load worldPosLastFrame
0000000100001038: stur  x8, [x0, #0x44]         ; overwrite worldPos
000000010000103c: ret
```
- Jump to **`0x100001034`** and patch it to **`ret`** (`c0 03 5f d6`)!
- **Result:** `undoMovement()` becomes a no-op — you can walk straight through rocks, logs, and right off the edge of the world!

---

## Part 8: Exporting, Re-Signing, and Verifying Your Patched Binary

### Step 8.1: Export from Ghidra
1. In Ghidra's CodeBrowser, click **File → Export Program…**.
2. Set **Format** to **`Original File`** (this writes your patched bytes directly into a valid Mach-O executable).
3. Set **Output File** to `~/MAC-Hacking/CHAPTERS/final-game/bin/game-patched` (or `~/ghidra-projects/game-patched`).
4. Click **OK**.

### Step 8.2: Fix Permissions and Re-Sign for Apple Silicon
Because modifying even 1 byte of `__TEXT,__text` invalidates the Mach-O SHA-256 page hashes in `LC_CODE_SIGNATURE`, macOS will immediately kill the binary with `SIGKILL (Code Signature Invalid)` until you replace the signature:

```sh
chmod +x bin/game-patched
codesign --remove-signature bin/game-patched
codesign -s - bin/game-patched
xattr -d com.apple.quarantine bin/game-patched 2>/dev/null
```

### Step 8.3: Run and Verify!
```sh
./bin/game-patched
```
Walk into the goblin and slime:
- Your health displays **`Health: 100.0`** and never drops into negative numbers.
- Your knight never disappears from the world.
- Left-clicking when your sword overlaps an enemy still kills the enemy.
