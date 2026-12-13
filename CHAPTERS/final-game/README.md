# Final Game — Source and Build Instructions

> **Credits**
>
> The game source in this directory is based on the **C++ Fundamentals**
> course:
> <https://www.udemy.com/course/cpp-fundamentals>
>
> Original project repository:
> <https://gitlab.com/GameDevTV/CPPCourse/top-down-section>
>
> All credit for the original game design and C++ code belongs to the course
> authors. This copy has been lightly adapted for this book:
> - all PNG assets are embedded into the executable so it runs standalone;
> - the Makefile targets macOS Apple Silicon and Homebrew raylib;
> - the icon and app-bundle targets were added;
> - a `stripped` target was added for the reverse-engineering chapter.

---

## 1. What is in this directory

| File / folder | Purpose |
|---|---|
| `main.cpp` | game loop, window, textures, enemies, props |
| `BaseCharacter.cpp/.h` | shared character state and animation |
| `Character.cpp/.h` | the player (knight), health, sword |
| `Enemy.cpp/.h` | goblin and slime AI and damage |
| `Prop.cpp/.h` | rocks and logs |
| `embedded_assets.h` | loads PNGs from memory |
| `characters/` | player, enemy, weapon, icon PNGs |
| `nature_tileset/` | map, rock, log PNGs |
| `Makefile` | build, app bundle, stripped binary, clean |
| `Info.plist` | macOS app bundle metadata |
| `ghidra-launch.sh` | crash-safe Ghidra launcher |

---

## 2. Requirements

- macOS on Apple Silicon (M1/M2/M3/M4)
- Xcode Command Line Tools (`clang++`, `strip`, `codesign`, `otool`)
- Homebrew raylib:

  ```sh
  brew install raylib
  ```

Check:

```sh
clang++ --version
brew --prefix raylib
```

---

## 3. Build and run

From this directory:

```sh
cd ~/MAC-Hacking/CHAPTERS/final-game
make
./bin/game
```

You should see the game window. Move with `WASD`; left-click when the sword
touches an enemy to kill it.

Useful targets:

```sh
make            # build bin/game
make run        # build and run
make app        # build bin/game.app with icon
make run app    # build and open the app bundle
make clean      # remove build/ and bin/
```

---

## 4. Build the stripped binary

This is the binary used in **Chapter 106 — Reverse Engineering the Top-Down
Game**:

```sh
make stripped
```

Output:

```
bin/game-stripped
```

Verify that symbols are gone:

```sh
nm bin/game-stripped | head
file bin/game-stripped
```

`nm` should show only undefined/imported symbols. `file` should say:

```
Mach-O 64-bit executable arm64
```

The stripped binary still contains all code and data at the same addresses as
`bin/game`; only the symbol table is removed.

---

## 5. Follow Chapter 106

Open:

```sh
open ../chapter-106-final-game.md
```

or read it in the book. It walks through:

1. Finding `Character::takeDamage` at `0x100001644` in the unstripped build.
2. Confirming the same address in `bin/game-stripped`.
3. LLDB runtime patching of health (`+0xb0`) and alive (`+0x80`).
4. Ghidra static patching:
   - `0x100001658` — `strb wzr, [x0, #0x80]` → `nop`
   - `0x10000164c` — `str s0, [x0, #0xb0]` → `nop` for clean invincibility
5. Exporting `bin/game-patched`.
6. Code-signing and running:

   ```sh
   chmod +x bin/game-patched
   codesign --remove-signature bin/game-patched
   codesign -s - bin/game-patched
   xattr -d com.apple.quarantine bin/game-patched 2>/dev/null
   ./bin/game-patched
   ```

---

## 6. Important: addresses can change

The addresses in Chapter 106 are for the current build of this directory. If
you modify the source or compiler flags, re-find them:

```sh
nm bin/game | grep -E "takeDamage|_main"
otool -tv -p __ZN9Character10takeDamageEf bin/game
```

The function pattern is:

```asm
ldr   s1, [x0, #0xb0]
fsub  s0, s1, s0
str   s0, [x0, #0xb0]
fcmp  s0, #0.0
b.hi  ...
strb  wzr, [x0, #0x80]
ret
```

---

## 7. Troubleshooting

| Symptom | Fix |
|---|---|
| `raylib.h` not found | `brew install raylib` |
| `clang++: command not found` | `xcode-select --install` |
| patched binary exits with `137` | re-sign: `codesign --remove-signature` then `codesign -s -` |
| Ghidra GUI hangs | use `./ghidra-launch.sh` |
| assets fail to load | build and run from this directory; embedded assets are in the binary |
| wrong addresses | rebuild and re-run `nm`/`otool`; addresses may shift |

---

## 8. Original repository

If you want the original, unmodified course project, use:

```sh
git clone https://gitlab.com/GameDevTV/CPPCourse/top-down-section
```

This book’s copy is adapted for macOS and for the reverse-engineering
exercises. The original remains the authoritative source for the game code.
