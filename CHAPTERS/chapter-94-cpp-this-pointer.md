# Chapter 94 — C++ The this Pointer

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_this.asp>
>
> **Learning objectives**
> - Use `this` to refer to the current object.
> - See `this` arrive in `x0`.
> - Chain methods by returning `*this`.
> - Patch a method argument in Ghidra and re-sign.

---

## Part A — The Lesson

Inside a method, `this` is a pointer to the object the method was
called on. It disambiguates a parameter from a member:

```cpp
class Player {
public:
    int score;

    Player(int score) {
        this->score = score;    // member = parameter
    }

    Player& add(int n) {
        this->score += n;
        return *this;           // return the object itself
    }

    void show() {
        cout << "Score: " << score << endl;
    }
};
```

Returning `Player&` allows chaining:

```cpp
Player p(10);
p.add(5).add(5);   // score 20
```

At the ABI level `this` is simply the first argument. For a method
`Player::add(Player* this, int n)`, `x0` holds the object address and
`w1` holds `n`. Returning `*this` returns the same `x0` value, which is
why the second call can use the result directly.

At `-O0` clang stores the incoming argument and reloads it for the
second call, so both `add` calls in the chain receive the same value.
That matters when you patch the immediate.

---

## Part B — Build and Run

Use `book/examples/ch94/this_pointer.cpp`:

```cpp
Player p(10);
p.add(5).add(5);
p.show();
```

Build and run:

```sh
cd book/examples/ch94
clang++ -g -O0 -o this_pointer this_pointer.cpp
./this_pointer
```

Output:

```
Score: 20
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch94
lldb ./this_pointer
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
```

The first stop is `main` entry. Continue to the line breakpoint:

```
(lldb) breakpoint set --file this_pointer.cpp --line 25
Breakpoint 2: where = this_pointer`main + 68 at this_pointer.cpp:25:7, address = 0x000000010000052c
(lldb) continue
(lldb) frame variable p
```

```
(Player) p = (score = 20)
```

### Disassemble

```
(lldb) disassemble --name main
```

```
0x100000508  mov   w1, #0xa        ; 10
0x10000050c  bl    0x100000540    ; Player::Player(int)
0x100000514  mov   w1, #0x5        ; 5
0x100000518  str   w1, [sp, #0x4]
0x10000051c  bl    0x100001054    ; Player::add(int)
0x100000520  ldr   w1, [sp, #0x4]  ; same 5 again
0x100000524  bl    0x100001054    ; Player::add(int)
```

The method itself:

```
0x100000574  Player::add(int):
0x100000580  ldr   x0, [sp, #0x8]  ; this
0x100000584  ldr   w9, [sp, #0x4]  ; n
0x100000588  ldr   w8, [x0]        ; this->score
0x10000058c  add   w8, w8, w9
0x100000590  str   w8, [x0]        ; this->score = ...
0x100000598  ret                   ; x0 still this
```

### Change the score at runtime

```
(lldb) expression p.score = 0
(lldb) continue
```

Output:

```
Score: 0
```

Quit:

```
(lldb) quit
```

---

## Part D — Ghidra Static Hacking

### Step 1: Launch Ghidra

```sh
~/ghidra-launch.sh
```

### Step 2: New project

1. **File → New Project → Non-Shared Project → Next**.
2. Directory `~/book`, name `ch94`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch94/this_pointer`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `this_pointer`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `Score: `.
2. Follow the reference to `main`.
3. `Player::add(int)` starts at `0x100000574`.

### Step 6: Patch `add(5)` to `add(20)`

1. Press `G` → `0x100000514`.
2. Right-click `mov w1, #0x5`.
3. **Patch Instruction** → `mov w1, #0x14`.
4. Press Enter.

The Python equivalent:

```python
data[0x514:0x518] = bytes.fromhex("81028052")   # mov w1, #0x14
```

Because the chained call reloads `w1`, both additions use 20:
`10 + 20 + 20 = 50`.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch94/this_pointer-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch94
chmod +x this_pointer-patched
codesign --remove-signature this_pointer-patched
codesign -s - this_pointer-patched
xattr -d com.apple.quarantine this_pointer-patched 2>/dev/null
./this_pointer-patched
```

Output:

```
Score: 50
```

---

## Key takeaways

- `this` is the hidden first argument, passed in `x0`.
- `this->member` and `member` compile identically.
- Returning `*this` returns the object address for chaining.
- Argument reloads at `-O0` can make one patch affect several calls.

---

## Exercises

1. Patch `Player p(10)` to `Player p(100)`.
2. Patch the second `add` call instead of the first.
3. Break in `add` and print `this` and `n`.
4. Why is `x0` unchanged on return?

---

**Next:** [Chapter 95 — C++ Access Specifiers](chapter-95-cpp-access-specifiers.md)
