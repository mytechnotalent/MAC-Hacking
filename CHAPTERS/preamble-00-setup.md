# Setup — Build Your Reverse Engineering Lab

> **Goal:** Install and verify every tool used in this book:
> VS Code, the C/C++ and CodeLLDB extensions, Apple’s `clang++` and `lldb`,
> Ghidra, Java, and a few command-line utilities.

This chapter is written for **macOS on Apple Silicon** (M1/M2/M3/M4). Linux
notes are included where they differ. Windows users should use **WSL2** and
follow the Linux path.

Take your time here. A correct setup saves hours of confusing errors later.

---

## 1. Check your machine

Open **Terminal** (Applications → Utilities → Terminal, or press `Cmd+Space`
and type `Terminal`).

```sh
uname -m
sw_vers
```

Expected on Apple Silicon:

```
arm64
ProductName:    macOS
ProductVersion: 14.x or newer
```

If `uname -m` prints `x86_64`, you are either on an Intel Mac (most of the book
still works) or running Terminal under Rosetta. For an Apple Silicon Mac, make
sure Terminal is not set to “Open using Rosetta” in Finder → Get Info.

---

## 2. Install the Xcode Command Line Tools

`clang++`, `lldb`, `otool`, `codesign`, `xcrun`, and the macOS SDK all come from
the **Xcode Command Line Tools**. You do **not** need the full Xcode app.

```sh
xcode-select --install
```

A dialog appears. Click **Install** and wait (several minutes). When it
finishes, verify:

```sh
xcode-select -p
```

Expected:

```
/Library/Developer/CommandLineTools
```

Then check the compiler and debugger:

```sh
clang++ --version
lldb --version
```

Expected (version numbers may differ):

```
Apple clang version 17.0.0 (clang-1700.0.13.3)
Target: arm64-apple-darwin24.0.0
lldb-1700.0.13.3
```

If you see `xcrun: error: invalid active developer path`, run
`xcode-select --install` again and complete the installer.

---

## 3. Install Homebrew (recommended)

Homebrew makes it easy to install Java, Ghidra dependencies, and useful
utilities.

```sh
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
```

Follow the printed instructions to add Homebrew to your `PATH` (the installer
prints two `echo` commands for Apple Silicon; run them).

Verify:

```sh
brew --version
```

---

## 4. Install VS Code

Download from <https://code.visualstudio.com/> and drag **Visual Studio Code**
into `/Applications`.

Verify the `code` command works:

```sh
code --version
```

If `code` is not found:

1. Open VS Code.
2. Press `Cmd+Shift+P`.
3. Type **Shell Command: Install 'code' command in PATH** and select it.
4. Close and reopen Terminal, then run `code --version` again.

---

## 5. Install the VS Code extensions

Open VS Code and press `Cmd+Shift+X` (Extensions view). Install these:

| Extension | ID | Why |
|---|---|---|
| **C/C++** | `ms-vscode.cpptools` | IntelliSense, syntax highlighting, debugging support |
| **CodeLLDB** | `vadimcn.vscode-lldb` | Native lldb debugging on macOS (replaces the deprecated `cppdbg` setup) |
| **Hex Editor** | `ms-vscode.hexeditor` | View and edit binary files byte by byte |
| **Makefile Tools** (optional) | `ms-vscode.makefile-tools` | Build integration for the sample game’s Makefile |

You can also install them from the command line:

```sh
code --install-extension ms-vscode.cpptools
code --install-extension vadimcn.vscode-lldb
code --install-extension ms-vscode.hexeditor
code --install-extension ms-vscode.makefile-tools
```

Restart VS Code after installing.

### Verify the extensions

1. Press `Cmd+Shift+P`.
2. Type **Extensions: Show Installed Extensions**.
3. Confirm **C/C++**, **CodeLLDB**, and **Hex Editor** are listed.

---

## 6. Install Java 21 (required by Ghidra)

Ghidra 11.3 and newer require **JDK 21**. Install it with Homebrew:

```sh
brew install openjdk@21
```

Homebrew prints instructions for linking it. For Apple Silicon, add it to your
shell profile:

```sh
echo 'export PATH="/opt/homebrew/opt/openjdk@21/bin:$PATH"' >> ~/.zshrc
source ~/.zshrc
```

Verify:

```sh
java -version
```

Expected:

```
openjdk version "21.0.x" ...
```

If macOS still uses an older Java, check:

```sh
/usr/libexec/java_home -V
```

You can force Ghidra to use the Homebrew JDK by exporting `JAVA_HOME`:

```sh
export JAVA_HOME="$(brew --prefix openjdk@21)"
```

---

## 7. Install Ghidra

1. Go to <https://github.com/NationalSecurityAgency/ghidra/releases>.
2. Download the latest `ghidra_<version>_PUBLIC.zip`.
3. Unzip it into `/Applications` (or `~/Applications`).
4. Set a variable pointing at your Ghidra folder. This works for any version:

   ```sh
   export GHIDRA_HOME="$(ls -d /Applications/ghidra_*_PUBLIC 2>/dev/null | sort -V | tail -1)"
   echo "$GHIDRA_HOME"
   ```

   If you installed Ghidra somewhere else, set it explicitly:

   ```sh
   export GHIDRA_HOME="$HOME/Applications/ghidra_<version>_PUBLIC"
   ```

### Remove the quarantine flag

macOS marks downloaded apps as quarantined. Clear it:

```sh
xattr -dr com.apple.quarantine "$GHIDRA_HOME"
```

### Launch Ghidra

```sh
"$GHIDRA_HOME/ghidraRun"
```

The first launch asks you to accept the license and select a theme.

### If the Ghidra GUI locks up or hides windows

On some macOS/Java combinations, Java2D’s OpenGL rendering path crashes the
CodeBrowser or places windows off-screen. Launch Ghidra with software rendering
and more memory instead.

Create a launcher script:

```sh
cat > ~/ghidra-launch.sh <<'EOF'
#!/bin/bash
killall -9 java 2>/dev/null
sleep 1
export GHIDRA_GUI_MAXMEM=8G
export GHIDRA_GUI_JAVA_OPTIONS="-Dsun.java2d.opengl=false -Dsun.java2d.xrender=false"

# Locate Ghidra: honor GHIDRA_HOME, then ghidraRun in PATH, then the newest
# /Applications/ghidra_*_PUBLIC installation.
if [ -n "${GHIDRA_HOME:-}" ] && [ -x "$GHIDRA_HOME/ghidraRun" ]; then
    GHIDRA_RUN="$GHIDRA_HOME/ghidraRun"
elif command -v ghidraRun >/dev/null 2>&1; then
    GHIDRA_RUN="$(command -v ghidraRun)"
else
    GHIDRA_RUN="$(ls -d /Applications/ghidra_*_PUBLIC/ghidraRun 2>/dev/null | sort -V | tail -1)"
fi

if [ -z "$GHIDRA_RUN" ]; then
    echo "Ghidra not found. Set GHIDRA_HOME to your Ghidra folder." >&2
    exit 1
fi

exec "$GHIDRA_RUN" "$@"
EOF
chmod +x ~/ghidra-launch.sh
```

Run it:

```sh
~/ghidra-launch.sh
```

Use this launcher for the rest of the book.

### If Ghidra says the decompiler is missing

On Apple Silicon, some Ghidra releases do not ship the native decompiler
binary. Check:

```sh
ls "$GHIDRA_HOME/Ghidra/Features/Decompiler/os/mac_arm_64/decompile"
```

If the file is missing, either:

- download a prebuilt `mac_arm_64` decompiler for your Ghidra version, or
- build it from the matching Ghidra source tag.

Without this binary, the Ghidra decompiler window will be empty.

---

## 8. Install command-line utilities

`xxd`, `strings`, `otool`, and `codesign` are already present after the Xcode
Command Line Tools install. Verify:

```sh
xxd -h 2>&1 | head -2
strings -h 2>&1 | head -2
otool -h 2>&1 | head -2
codesign -h 2>&1 | head -2
```

Install Python 3 if it is not already available (macOS usually includes it):

```sh
python3 --version
```

Optional but useful:

```sh
brew install ripgrep        # rg: fast text search
brew install binutils       # objdump, readelf-style tools
```

---

## 9. Configure VS Code for C++ debugging

We will use the exact files in `book/examples/ch01/.vscode/`. You can copy them
into any new project.

### `.vscode/tasks.json` — build with `clang++`

```json
{
    "version": "2.0.0",
    "tasks": [
        {
            "label": "build hello (debug)",
            "type": "process",
            "command": "clang++",
            "args": ["-g", "-O0", "-o", "hello", "hello.cpp"],
            "group": { "kind": "build", "isDefault": true },
            "problemMatcher": ["$gcc"]
        }
    ]
}
```

Press `Cmd+Shift+B` to build.

### `.vscode/launch.json` — debug with CodeLLDB

```json
{
    "version": "0.2.0",
    "configurations": [
        {
            "name": "Debug hello (CodeLLDB)",
            "type": "lldb",
            "request": "launch",
            "program": "${workspaceFolder}/hello",
            "args": [],
            "cwd": "${workspaceFolder}",
            "preLaunchTask": "build hello (debug)"
        }
    ]
}
```

Press `F5` to build and debug.

### `.vscode/c_cpp_properties.json` — IntelliSense

```json
{
    "configurations": [
        {
            "name": "macOS",
            "includePath": ["${workspaceFolder}/**"],
            "defines": [],
            "compilerPath": "/usr/bin/clang++",
            "cStandard": "c17",
            "cppStandard": "c++14",
            "intelliSenseMode": "macos-clang-arm64"
        }
    ],
    "version": 4
}
```

> **Note:** In Chapter 1 we use the command line (`clang++`, `lldb`) so you see
> every step. VS Code’s build and debug buttons are conveniences layered on top
> of the same tools.

---

## 10. Smoke test: build, run, and debug

Create a folder and a file:

```sh
mkdir -p ~/book/setup-test
cd ~/book/setup-test
code .
```

Create `hello.cpp`:

```cpp
#include <iostream>

int main()
{
    std::cout << "Setup works!" << std::endl;
    return 0;
}
```

Build and run from the terminal:

```sh
clang++ -g -O0 -o hello hello.cpp
./hello
```

Expected:

```
Setup works!
```

Start lldb:

```sh
lldb ./hello
```

Inside lldb:

```
(lldb) breakpoint set --name main
(lldb) run
(lldb) continue
(lldb) quit
```

You should hit the breakpoint and then see `Setup works!`.

Open Ghidra:

```sh
~/ghidra-launch.sh
```

Create a project, import `hello`, and confirm analysis completes. You do not
need to reverse anything yet; just confirm the tool opens your binary.

---

## 11. Directory layout used in this book

```
book/
├── preamble-00-setup.md          ← you are here
├── preamble-01-how-cpus-run-code.md
├── ...
├── chapter-01-hello-world.md
└── examples/
    └── ch01/
        ├── hello.cpp
        ├── hello
        ├── hello-patched
        ├── PatchString.java
        └── .vscode/
            ├── tasks.json
            ├── launch.json
            └── c_cpp_properties.json
```

Create a working folder outside the book for your own experiments:

```sh
mkdir -p ~/re-lab
```

---

## 12. Troubleshooting

| Symptom | Cause | Fix |
|---|---|---|
| `clang++: command not found` | Xcode CLT not installed | `xcode-select --install` |
| `xcrun: error: invalid active developer path` | CLT path broken | `sudo xcode-select --reset` or reinstall CLT |
| VS Code `F5` does nothing | CodeLLDB missing | Install `vadimcn.vscode-lldb` |
| `code` command not found | Shell command not installed | VS Code → **Shell Command: Install 'code' command in PATH** |
| Ghidra won’t start | Wrong Java version | Install `openjdk@21`, set `JAVA_HOME` |
| Ghidra opens but CodeBrowser crashes | Java2D OpenGL issue | Use `~/ghidra-launch.sh` |
| Ghidra decompiler window empty | Native decompiler missing | Install `mac_arm_64/decompile` for your version |
| Patched binary exits with 137 | Invalid code signature | `codesign --remove-signature` then `codesign -s -` |
| `strings: command not found` | CLT missing | `xcode-select --install` |

---

## 13. Checklist

Before starting Chapter 1, confirm all of these:

- [ ] `uname -m` prints `arm64`
- [ ] `xcode-select -p` prints the Command Line Tools path
- [ ] `clang++ --version` works
- [ ] `lldb --version` works
- [ ] `code --version` works
- [ ] VS Code has **C/C++**, **CodeLLDB**, and **Hex Editor** installed
- [ ] `java -version` shows Java 21
- [ ] `ghidraRun` (or `~/ghidra-launch.sh`) opens Ghidra
- [ ] You built and ran `hello.cpp`
- [ ] You hit a breakpoint in lldb
- [ ] You imported a binary into Ghidra and analysis completed

When every box is checked, you are ready for **Preamble 1**.

---

**Next:** [Preamble 1 — How a CPU Runs Your Code](preamble-01-how-cpus-run-code.md)
