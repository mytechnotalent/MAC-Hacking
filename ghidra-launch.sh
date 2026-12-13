#!/bin/bash

#
# FILE: ghidra-launch.sh
#
# DESCRIPTION:
# Launch Ghidra on macOS with software rendering to avoid GUI crashes.
#
# BRIEF:
# Stops any stale Ghidra/java processes, disables hardware-accelerated
# OpenGL/XRender in Java2D (which crashes the CodeBrowser or hides its
# window on macOS), grants Ghidra 8 GB of heap, then launches it. The
# Ghidra installation is located through GHIDRA_HOME first, then
# ghidraRun on the PATH, then the newest /Applications/ghidra_*_PUBLIC
# folder. Any extra arguments are forwarded to Ghidra.
#
# Environment variables:
#   GHIDRA_HOME   Directory containing the Ghidra installation. Optional;
#                 when unset, ghidraRun on the PATH and the newest
#                 /Applications install are tried in that order.
#
# Examples:
#   ./ghidra-launch.sh
#   GHIDRA_HOME="$HOME/ghidra_11.0_PUBLIC" ./ghidra-launch.sh
#
# Exit status: 0 = Ghidra ran. 1 = Ghidra not found.
#
# AUTHOR: Kevin Thomas
# CREATION DATE: December 15, 2026
# UPDATE DATE: December 15, 2026
#

# Kill any running Ghidra/java instances to avoid stale processes
killall -9 java 2>/dev/null
sleep 1

# Disable hardware-accelerated OpenGL/XRender in Java2D (fixes CodeBrowser
# crashes and hidden windows on macOS) and give Ghidra 8 GB of heap
export GHIDRA_GUI_MAXMEM=8G
export GHIDRA_GUI_JAVA_OPTIONS="-Dsun.java2d.opengl=false -Dsun.java2d.xrender=false"

# Locate Ghidra: honor GHIDRA_HOME, then ghidraRun in PATH, then the newest
# /Applications/ghidra_*_PUBLIC installation
if [ -n "${GHIDRA_HOME:-}" ] && [ -x "$GHIDRA_HOME/ghidraRun" ]; then
    GHIDRA_RUN="$GHIDRA_HOME/ghidraRun"
elif command -v ghidraRun >/dev/null 2>&1; then
    GHIDRA_RUN="$(command -v ghidraRun)"
else
    GHIDRA_RUN="$(ls -d /Applications/ghidra_*_PUBLIC/ghidraRun 2>/dev/null | sort -V | tail -1)"
fi

# Report a missing installation clearly
if [ -z "$GHIDRA_RUN" ]; then
    echo "Ghidra not found. Set GHIDRA_HOME to your Ghidra folder." >&2
    exit 1
fi

# Launch Ghidra, forwarding any extra arguments
exec "$GHIDRA_RUN" "$@"
