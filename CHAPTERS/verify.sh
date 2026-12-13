#!/bin/bash

#
# FILE: verify.sh
#
# DESCRIPTION:
# Verify that every book chapter contains the required sections.
#
# BRIEF:
# Checks every chapter file for the "LLDB Hacking", "Ghidra Static
# Hacking", and "codesign --remove-signature" sections, then counts the
# syllabus rows and reports the total. Any chapter missing a section
# marks the run as failed.
#
# Examples:
#   ./verify.sh
#
# Exit status: 0 = every chapter passes. 1 = a section is missing.
#
# AUTHOR: Kevin Thomas
# CREATION DATE: December 15, 2026
# UPDATE DATE: December 15, 2026
#

# Change to the script directory
cd "$(dirname "$0")" || exit 1

# Check every chapter for the required sections
fail=0
for f in chapter-*.md; do
    l=$(grep -c "LLDB Hacking" "$f")
    g=$(grep -c "Ghidra Static Hacking" "$f")
    c=$(grep -c "codesign --remove-signature" "$f")
    if [ "$l" -eq 0 ] || [ "$g" -eq 0 ] || [ "$c" -eq 0 ]; then
        echo "MISSING in $f: LLDB=$l Ghidra=$g codesign=$c"
        fail=1
    fi
done

# Count the syllabus rows
rows=$(grep -c '^| [0-9]' cpp-syllabus.md)
echo "Syllabus chapters: $rows"

# Report the verdict
if [ "$fail" -eq 0 ]; then
    echo "All chapter files contain LLDB Hacking, Ghidra Static Hacking, and codesign."
else
    echo "Some chapters are missing required sections."
    exit 1
fi
