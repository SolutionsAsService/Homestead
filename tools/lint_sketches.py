#!/usr/bin/env python3
"""A cheap syntax screen for the sketches (there is no Arduino compiler in CI): python3 tools/lint_sketches.py

Strips comments, string and character literals and raw strings, then checks that braces, parentheses and brackets balance, that every raw
string is closed, that no `case "text":` label is used (a switch on a String does not compile), that the secrets macros are only used
with `#include "secrets.h"`, that no secret-looking literal is committed, and that each sketch opens with a header comment.
It proves nothing about types or libraries: a clean run is not a compile.
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
MACROS = ("WIFI_SSID", "WIFI_PASSWORD", "OWM_API_KEY", "ALPHAVANTAGE_API_KEY", "FINNHUB_API_KEY", "AUTHOR_EMAIL", "AUTHOR_PASSWORD", "RECIPIENT_EMAIL")


def strip(src):
    out, i, n = [], 0, len(src)
    while i < n:
        c = src[i]
        if src.startswith("//", i):
            j = src.find("\n", i)
            i = n if j < 0 else j
        elif src.startswith("/*", i):
            j = src.find("*/", i + 2)
            if j < 0:
                raise ValueError("unterminated /* comment")
            out.append("\n" * src.count("\n", i, j))
            i = j + 2
        elif src.startswith('R"', i):
            m = re.match(r'R"([^(\s]{0,16})\(', src[i:])
            if not m:
                out.append(c); i += 1; continue
            end = ")" + m.group(1) + '"'
            j = src.find(end, i + len(m.group(0)))
            if j < 0:
                raise ValueError("unterminated raw string R\"" + m.group(1) + "(")
            out.append("\n" * src.count("\n", i, j))
            i = j + len(end)
        elif c == '"':
            j = i + 1
            while j < n and src[j] != '"':
                if src[j] == "\\":
                    j += 1
                if src[j] == "\n":
                    raise ValueError("unterminated string literal on line %d" % (src.count("\n", 0, i) + 1))
                j += 1
            i = j + 1
        elif c == "'":
            j = i + 1
            while j < n and src[j] != "'":
                if src[j] == "\\":
                    j += 1
                j += 1
            i = j + 1
        else:
            out.append(c)
            i += 1
    return "".join(out)


bad = []
files = sorted((ROOT / "sketches").rglob("*.ino"))
for f in files:
    rel = f.relative_to(ROOT)
    src = f.read_text(encoding="utf-8", errors="replace")
    try:
        s = strip(src)
    except ValueError as ex:
        bad.append(f"{rel}: {ex}")
        continue
    stack, line = [], 1
    pairs = {")": "(", "]": "[", "}": "{"}
    for ch in s:
        if ch == "\n":
            line += 1
        elif ch in "([{":
            stack.append((ch, line))
        elif ch in ")]}":
            if not stack or stack[-1][0] != pairs[ch]:
                bad.append(f"{rel}: unbalanced {ch!r} at line {line}")
                break
            stack.pop()
    else:
        if stack:
            bad.append(f"{rel}: unclosed {stack[-1][0]!r} opened at line {stack[-1][1]}")
    if re.search(r'\bcase\s+"', s) or re.search(r'\bcase\s+"', src):
        bad.append(f"{rel}: case label with a string (switch on String does not compile)")
    uses = [m for m in MACROS if re.search(rf"\b{m}\b", s)]
    if uses and '#include "secrets.h"' not in src and not re.search(r"#define\s+(%s)\b" % "|".join(MACROS), src):
        bad.append(f"{rel}: uses {uses[0]} without including secrets.h")
    if re.search(r'"[0-9a-f]{32}"', src) or re.search(r'(?i)api[_ ]?key\s*=\s*"[0-9A-Za-z]{20,}"', src):
        bad.append(f"{rel}: looks like a committed secret")
    head = src.lstrip()[:400]
    if not (head.startswith("/*") or head.startswith("//")):
        bad.append(f"{rel}: no header comment")
if bad:
    print("\n".join(bad))
    print(f"{len(bad)} problem(s) in {len(files)} sketches")
    sys.exit(1)
print(f"{len(files)} sketches: balanced, no string case labels, secrets macros included, header comment present (this is not a compile)")
