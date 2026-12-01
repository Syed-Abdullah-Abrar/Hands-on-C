#!/usr/bin/env python3
"""Generate deterministic compile_commands.json for c_to_silicon (clangd & CLion)."""

from __future__ import annotations

import json
from pathlib import Path


def main() -> None:
    root = Path(__file__).resolve().parent.parent
    common_inc = str(root / "include")
    labs_dir = root / "labs"

    base_flags = [
        "gcc",
        "-std=c99",
        "-Wall",
        "-Wextra",
        "-Werror",
        "-pedantic",
        "-Wstrict-prototypes",
        "-Wmissing-prototypes",
        "-Wconversion",
        "-Wsign-conversion",
        "-Wshadow",
        "-Wundef",
        "-D_POSIX_C_SOURCE=200809L",
        "-D_DEFAULT_SOURCE",
        f"-I{common_inc}",
    ]

    entries: list[dict[str, object]] = []
    for c_file in sorted(labs_dir.rglob("*.c")):
        # Determine day directory (labs/day0N_...)
        rel = c_file.relative_to(labs_dir)
        day_dir = labs_dir / rel.parts[0]
        day_inc = day_dir / "include"

        args = list(base_flags)
        if day_inc.is_dir():
            args.append(f"-I{day_inc}")
        if c_file.name == "ref_nolibc_linux.c":
            args.extend(["-ffreestanding", "-fno-stack-protector"])
        args.extend(["-c", str(c_file)])

        entries.append(
            {
                "directory": str(day_dir),
                "arguments": args,
                "file": str(c_file),
            }
        )

    out_path = root / "compile_commands.json"
    out_path.write_text(json.dumps(entries, indent=2) + "\n", encoding="utf-8")
    print(f"[COMPDB] Wrote {len(entries)} translation units to {out_path}")


if __name__ == "__main__":
    main()
