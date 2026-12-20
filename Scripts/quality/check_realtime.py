#!/usr/bin/env python3
"""Realtime gate: short denylist inside touched processBlock (or configured callbacks).

Does not scan the whole file. Does not prove lock-free correctness.
Dated NOLINT or realtime-exceptions.txt required for exceptions.

Usage:
  python3 check_realtime.py
  python3 check_realtime.py --base origin/main
  python3 check_realtime.py --all
"""

from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
from collections import defaultdict
from pathlib import Path

try:
    import lizard
except ImportError:
    print(
        "Missing dependency: lizard. Install with:\n"
        "  python3 -m pip install -r Scripts/quality/requirements.txt",
        file=sys.stderr,
    )
    sys.exit(2)

CPP_SUFFIXES = {".h", ".hpp", ".hh", ".cpp", ".cc", ".cxx"}
DEFAULTS = {
    "scopes": ["Source/", "Tests/", "src/", "tests/", "tools/"],
    "skip_path_parts": [
        "JuceLibraryCode",
        "juce_binarydata",
        "third_party",
        "third-party",
        "vendor",
    ],
    "realtime_callbacks": ["processBlock"],
}

ALLOC_RE = re.compile(
    r"\bnew\b|\bmalloc\s*\(|\bcalloc\s*\(|\brealloc\s*\(|"
    r"\bmake_unique\b|\bmake_shared\b|\bHeapBlock\b|\.setSize\s*\("
)
LOCK_RE = re.compile(
    r"\bstd::mutex\b|\block_guard\b|\bunique_lock\b|"
    r"\bCriticalSection\b|\bScopedLock\b|\.lock\s*\("
)
LOG_RE = re.compile(r"\bDBG\s*\(|\bLogger::|\bstd::cout\b|\bprintf\s*\(")
DATE_RE = re.compile(r"\d{4}-\d{2}-\d{2}")
NOLINT_RE = re.compile(r"\bNOLINT(NEXTLINE)?\b")
EXCEPTION_RE = re.compile(
    r"^(?P<path>[^:]+):(?P<line>\d+)\s+(?P<date>\d{4}-\d{2}-\d{2})\s+(?P<reason>.+)$"
)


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


def is_gate_target(root: Path, rel: str, cfg: dict) -> bool:
    norm = rel.replace("\\", "/")
    if not any(norm.startswith(p) for p in cfg["scopes"]):
        return False
    path = Path(norm)
    if path.suffix.lower() not in CPP_SUFFIXES:
        return False
    if any(skip in path.parts for skip in cfg["skip_path_parts"]):
        return False
    return (root / norm).is_file()


def collect_changed_files(root: Path, cfg: dict, base: str, head: str) -> list[str]:
    sets: list[list[str]] = []
    if head == "HEAD":
        sets.extend(
            [
                git_lines(root, ["git", "diff", "--name-only", "--diff-filter=ACMR", "HEAD"]),
                git_lines(
                    root, ["git", "diff", "--name-only", "--diff-filter=ACMR", "--cached"]
                ),
                git_lines(root, ["git", "ls-files", "--others", "--exclude-standard"]),
            ]
        )
    if git_lines(root, ["git", "rev-parse", "--verify", base]) and git_lines(
        root, ["git", "rev-parse", "--verify", head]
    ):
        sets.append(
            git_lines(
                root,
                ["git", "diff", "--name-only", "--diff-filter=ACMR", f"{base}...{head}"],
            )
        )
    return sorted({f for batch in sets for f in batch if is_gate_target(root, f, cfg)})


def collect_all_files(root: Path, cfg: dict) -> list[str]:
    tracked = git_lines(root, ["git", "ls-files"])
    if tracked:
        return sorted(f for f in tracked if is_gate_target(root, f, cfg))
    files: list[str] = []
    for prefix in cfg["scopes"]:
        folder = root / prefix.rstrip("/")
        if not folder.exists():
            continue
        for path in folder.rglob("*"):
            if path.is_file():
                rel = str(path.relative_to(root)).replace("\\", "/")
                if is_gate_target(root, rel, cfg):
                    files.append(rel)
    return sorted(set(files))


def parse_diff_line_ranges(root: Path, cfg: dict, base: str, head: str) -> dict[str, set[int]]:
    ranges: dict[str, set[int]] = defaultdict(set)
    hunk_re = re.compile(r"^@@ -\d+(?:,\d+)? \+(\d+)(?:,(\d+))? @@")

    def ingest(diff_text: str) -> None:
        current: str | None = None
        for line in diff_text.splitlines():
            if line.startswith("+++ b/"):
                current = line[6:]
                continue
            if line.startswith("+++ /dev/null"):
                current = None
                continue
            match = hunk_re.match(line)
            if not match or current is None:
                continue
            start = int(match.group(1))
            count = int(match.group(2) or "1")
            if count == 0:
                continue
            for n in range(start, start + count):
                ranges[current].add(n)

    blobs: list[str] = []
    if head == "HEAD":
        for cmd in (["git", "diff", "-U0", "HEAD"], ["git", "diff", "-U0", "--cached"]):
            try:
                blobs.append(
                    subprocess.check_output(
                        cmd, cwd=root, text=True, stderr=subprocess.DEVNULL
                    )
                )
            except (subprocess.CalledProcessError, FileNotFoundError):
                pass
    if git_lines(root, ["git", "rev-parse", "--verify", base]) and git_lines(
        root, ["git", "rev-parse", "--verify", head]
    ):
        try:
            blobs.append(
                subprocess.check_output(
                    ["git", "diff", "-U0", f"{base}...{head}"],
                    cwd=root,
                    text=True,
                    stderr=subprocess.DEVNULL,
                )
            )
        except (subprocess.CalledProcessError, FileNotFoundError):
            pass
    for blob in blobs:
        ingest(blob)

    if head == "HEAD":
        for rel in git_lines(root, ["git", "ls-files", "--others", "--exclude-standard"]):
            if not is_gate_target(root, rel, cfg):
                continue
            text = (root / rel).read_text(encoding="utf-8", errors="replace")
            ranges[rel] = set(range(1, len(text.splitlines()) + 1))
    return ranges


def function_intersects(start: int, end: int, changed: set[int] | None) -> bool:
    if changed is None:
        return True
    if not changed:
        return False
    return any(line in changed for line in range(start, end + 1))


def load_exceptions(root: Path) -> set[tuple[str, int]]:
    path = root / "realtime-exceptions.txt"
    allowed: set[tuple[str, int]] = set()
    if not path.is_file():
        return allowed
    for raw in path.read_text(encoding="utf-8", errors="replace").splitlines():
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        match = EXCEPTION_RE.match(line)
        if not match:
            print(
                f"realtime-exceptions.txt: undated or malformed line: {raw}",
                file=sys.stderr,
            )
            sys.exit(2)
        allowed.add((match.group("path").replace("\\", "/"), int(match.group("line"))))
    return allowed


def strip_line_comment(line: str) -> str:
    if "//" in line:
        return line.split("//", 1)[0]
    return line


def line_excepted(raw: str, prev: str) -> bool:
    blob = f"{prev}\n{raw}"
    if not NOLINT_RE.search(blob):
        return False
    return bool(DATE_RE.search(blob))


def classify(code: str) -> str | None:
    if ALLOC_RE.search(code):
        return "realtime-alloc"
    if LOCK_RE.search(code):
        return "realtime-lock"
    if LOG_RE.search(code):
        return "realtime-log"
    return None


def analyse_file(
    root: Path,
    rel: str,
    cfg: dict,
    changed: set[int] | None,
    exceptions: set[tuple[str, int]],
) -> list[str]:
    callbacks = {name for name in cfg.get("realtime_callbacks", []) if name}
    if not callbacks:
        return []
    path = root / rel
    lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
    findings: list[str] = []
    analysis = lizard.analyze_file(str(path))
    for fn in analysis.function_list:
        simple = fn.name.split("::")[-1]
        if simple not in callbacks:
            continue
        start = int(fn.start_line)
        end = int(fn.end_line)
        if not function_intersects(start, end, changed):
            continue
        for idx in range(start, min(end, len(lines)) + 1):
            raw = lines[idx - 1]
            prev = lines[idx - 2] if idx >= 2 else ""
            if (rel, idx) in exceptions or line_excepted(raw, prev):
                continue
            kind = classify(strip_line_comment(raw))
            if kind:
                findings.append(f"[{kind}] {rel}:{idx}: {raw.strip()[:100]}")
    return findings


def main() -> int:
    parser = argparse.ArgumentParser(description="Realtime denylist on touched callbacks")
    parser.add_argument("--root", default=".")
    parser.add_argument("--base", default="origin/main")
    parser.add_argument("--head", default="HEAD")
    parser.add_argument("--all", action="store_true")
    args = parser.parse_args()
    root = Path(args.root).resolve()
    cfg = load_config(root)
    exceptions = load_exceptions(root)

    in_git = bool(git_lines(root, ["git", "rev-parse", "--is-inside-work-tree"]))
    full_tree = args.all or not in_git
    first_import = False
    if not full_tree and not git_lines(root, ["git", "rev-parse", "--verify", args.base]):
        print(
            f"Realtime gate — git base ref not found: {args.base}; "
            "scanning current tree as first import (blocking)."
        )
        full_tree = True
        first_import = True

    files = (
        collect_all_files(root, cfg)
        if full_tree
        else collect_changed_files(root, cfg, args.base, args.head)
    )
    line_map = None if full_tree else parse_diff_line_ranges(root, cfg, args.base, args.head)
    if first_import:
        mode = "first import"
    elif full_tree:
        mode = "full tree"
    else:
        mode = "touched callbacks"
    print(f"Realtime gate — {mode} ({len(files)} file(s))")

    findings: list[str] = []
    for rel in files:
        changed = None if full_tree else line_map.get(rel, set())
        findings.extend(analyse_file(root, rel, cfg, changed, exceptions))

    if not findings:
        print("Realtime gate OK.")
        return 0
    for item in findings:
        print(f"  {item}")
    if args.all:
        print(f"Diagnostic complete — {len(findings)} finding(s) (exit 0).")
        return 0
    print(f"Realtime gate FAILED — {len(findings)} finding(s).", file=sys.stderr)
    return 1


if __name__ == "__main__":
    sys.exit(main())
