#!/usr/bin/env python3
"""Copy secrets.example.h to secrets.h in every sketch folder whose .ino includes "secrets.h". Never overwrites an existing secrets.h.

    python3 scripts/setup_secrets.py
"""
import pathlib
import shutil

root = pathlib.Path(__file__).resolve().parent.parent
example = root / "secrets.example.h"
made = 0
for ino in sorted(root.rglob("*.ino")):
    if '#include "secrets.h"' not in ino.read_text(encoding="utf-8", errors="replace"):
        continue
    target = ino.parent / "secrets.h"
    if not target.exists():
        shutil.copy(example, target)
        made += 1
        print("created", target.relative_to(root))
print(f"{made} secrets.h file(s) created; edit them before uploading a sketch")
