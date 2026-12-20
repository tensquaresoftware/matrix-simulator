#!/usr/bin/env python3
"""Fail if a Core translation unit includes GUI, except createEditor files.

New gate: Matrix-Control had the layer rule, not this linter.
PluginProcessor.cpp including PluginEditor.h is allowed when listed in
quality-gate.json → create_editor_files.

Usage:
  python3 check_core_gui_includes.py
  python3 check_core_gui_includes.py --all
"""

from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
from pathlib import Path

INCLUDE_RE = re.compile(r'^\s*#\s*include\s+[<"]([^>"]+)[>"]')
DEFAULTS = {
    "profile": "juce",
    "core_roots": ["Source/Core/"],
    "gui_include_needles": ["GUI/", "PluginEditor.h"],
    "create_editor_files": ["Source/Core/PluginProcessor.cpp"],
}


def load_config(root: Path) -> dict:
    cfg = dict(DEFAULTS)
    path = root / "quality-gate.json"
    if path.is_file():
        cfg.update(json.loads(path.read_text(encoding="utf-8")))
    return cfg


def git_lines(root: Path, command: list[str]) -> list[str]:
    try:
        out = subprocess.check_output(
            command, cwd=root, text=True, stderr=subprocess.DEVNULL
        ).strip()
    except (subprocess.CalledProcessError, FileNotFoundError):
        return []
    return [line for line in out.splitlines() if line]


def collect_core_files(root: Path, cfg: dict, *, all_files: bool, base: str) -> list[str]:
    roots = tuple(cfg.get("core_roots", []))
    suffixes = {".h", ".hpp", ".hh", ".cpp", ".cc", ".cxx"}

    def ok(rel: str) -> bool:
        norm = rel.replace("\\", "/")
        return any(norm.startswith(r) for r in roots) and Path(norm).suffix.lower() in suffixes

    if all_files or not git_lines(root, ["git", "rev-parse", "--is-inside-work-tree"]):
        # Product tree is flat: core_roots are file prefixes, not Source/Core/ folders.
        # Keep startswith matches on tracked and untracked sources so --all is not a 0-file scan.
        tracked = git_lines(root, ["git", "ls-files"])
        untracked = git_lines(root, ["git", "ls-files", "--others", "--exclude-standard"])
        names = tracked + untracked
        if names:
            return sorted(n for n in names if ok(n) and (root / n).is_file())
        found: list[str] = []
        for path in root.rglob("*"):
            if not path.is_file():
                continue
            rel = str(path.relative_to(root)).replace("\\", "/")
            if ok(rel):
                found.append(rel)
        return sorted(found)

    names: set[str] = set()
    names.update(git_lines(root, ["git", "diff", "--name-only", "--diff-filter=ACMR", "HEAD"]))
    names.update(git_lines(root, ["git", "diff", "--name-only", "--diff-filter=ACMR", "--cached"]))
    names.update(git_lines(root, ["git", "ls-files", "--others", "--exclude-standard"]))
    if git_lines(root, ["git", "rev-parse", "--verify", base]):
        names.update(
            git_lines(root, ["git", "diff", "--name-only", "--diff-filter=ACMR", f"{base}...HEAD"])
        )
    return sorted(n for n in names if ok(n) and (root / n).is_file())


def gui_include(include: str, needles: list[str]) -> bool:
    return any(needle in include for needle in needles)


def main() -> int:
    parser = argparse.ArgumentParser(description="Core must not include GUI")
    parser.add_argument("--root", default=".")
    parser.add_argument("--base", default="origin/main")
    parser.add_argument("--all", action="store_true")
    args = parser.parse_args()
    root = Path(args.root).resolve()
    cfg = load_config(root)

    if cfg.get("profile") == "cmake-native" or not cfg.get("core_roots"):
        print("Core/GUI include gate skipped (native profile or no Core roots).")
        return 0

    files = collect_core_files(root, cfg, all_files=args.all, base=args.base)
    allowed = {p.replace("\\", "/") for p in cfg.get("create_editor_files", [])}
    needles = list(cfg.get("gui_include_needles", []))
    print(f"Core/GUI include gate — {len(files)} file(s)")
    findings: list[str] = []
    for rel in files:
        text = (root / rel).read_text(encoding="utf-8", errors="replace")
        for idx, line in enumerate(text.splitlines(), start=1):
            match = INCLUDE_RE.match(line)
            if not match:
                continue
            inc = match.group(1)
            if not gui_include(inc, needles):
                continue
            if rel in allowed and Path(rel).suffix.lower() in {".cpp", ".cc", ".cxx"}:
                continue
            findings.append(f"{rel}:{idx}: includes {inc}")

    if not findings:
        print("Core/GUI include gate OK.")
        return 0
    for item in findings:
        print(f"  {item}")
    print(
        "Core/GUI include gate FAILED — only createEditor translation units may include the editor.",
        file=sys.stderr,
    )
    return 1


if __name__ == "__main__":
    sys.exit(main())
