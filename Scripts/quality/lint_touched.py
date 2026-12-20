#!/usr/bin/env python3
"""C++ quality gate — anti-drift on the ticket diff.

Inspired by Matrix-Control Scripts/quality/lint_touched.py and
Unitor scripts/quality/lint-touched.py. Scopes and GUI/glue markers
come from quality-gate.json at the repo root.

Usage:
  python3 lint_touched.py
  python3 lint_touched.py --base origin/main
  python3 lint_touched.py --all
"""

from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
from collections import defaultdict
from dataclasses import dataclass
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

DEFAULTS = {
    "scopes": ["Source/", "Tests/", "src/", "tests/", "tools/"],
    "skip_path_parts": [
        "JuceLibraryCode",
        "juce_binarydata",
        "third_party",
        "third-party",
        "vendor",
    ],
    "gui_markers": ["Source/GUI/", "/GUI/", "/gui/"],
    "glue_markers": [],
    "param_allowlist": [
        "paintListBoxItem",
        "drawScrollbar",
        "drawComboBox",
        "drawButtonBackground",
        "drawTextEditorOutline",
        "fillTextEditorBackground",
        "getLabelFont",
        "getTextButtonFont",
        "getComboBoxFont",
        "getPopupMenuFont",
    ],
    "max_nloc_core": 40,
    "max_nloc_gui": 50,
    "max_params": 4,
    "max_ccn_core": 10,
    "max_ccn_gui": 12,
    "max_nesting": 4,
    "max_cpp_useful_lines": 400,
}

CPP_SUFFIXES = {".h", ".hpp", ".hh", ".cpp", ".cc", ".cxx"}


@dataclass(frozen=True)
class Finding:
    path: str
    kind: str
    detail: str
    severity: str
    score: float


def load_config(root: Path) -> dict:
    cfg = dict(DEFAULTS)
    path = root / "quality-gate.json"
    if path.is_file():
        data = json.loads(path.read_text(encoding="utf-8"))
        cfg.update(data)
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


def is_relaxed_path(rel: str, cfg: dict) -> bool:
    norm = rel.replace("\\", "/")
    markers = list(cfg.get("gui_markers", [])) + list(cfg.get("glue_markers", []))
    return any(marker in norm or norm.startswith(marker.lstrip("/")) for marker in markers)


def useful_line_count(text: str) -> int:
    count = 0
    for raw in text.splitlines():
        line = raw.strip()
        if not line or line.startswith("//"):
            continue
        count += 1
    return count


def max_nesting_in_range(lines: list[str], start: int, end: int) -> int:
    depth = 0
    max_depth = 0
    for idx in range(start - 1, min(end, len(lines))):
        line = lines[idx]
        if "//" in line:
            line = line.split("//", 1)[0]
        for ch in line:
            if ch == "{":
                depth += 1
                max_depth = max(max_depth, depth)
            elif ch == "}":
                depth = max(0, depth - 1)
    return max(0, max_depth - 1)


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


def severity_for_nloc(nloc: int, limit: int) -> str:
    if nloc >= limit * 2:
        return "critical"
    if nloc >= int(limit * 1.4):
        return "serious"
    return "light"


def severity_for_ccn(ccn: int, limit: int) -> str:
    if ccn >= limit + 8:
        return "critical"
    if ccn >= limit + 3:
        return "serious"
    return "light"


def severity_for_file(useful: int) -> str:
    if useful >= 800:
        return "critical"
    if useful >= 550:
        return "serious"
    return "light"


def base_file_useful_lines(root: Path, rel: str, base: str) -> int | None:
    if not git_lines(root, ["git", "rev-parse", "--verify", base]):
        return None
    try:
        blob = subprocess.check_output(
            ["git", "show", f"{base}:{rel}"],
            cwd=root,
            text=True,
            stderr=subprocess.DEVNULL,
        )
    except (subprocess.CalledProcessError, FileNotFoundError):
        return None
    return useful_line_count(blob)


def analyse_file(
    root: Path,
    rel: str,
    cfg: dict,
    *,
    changed_lines: set[int] | None,
    base: str | None,
    full_tree: bool,
) -> list[Finding]:
    path = root / rel
    text = path.read_text(encoding="utf-8", errors="replace")
    lines = text.splitlines()
    findings: list[Finding] = []
    relaxed = is_relaxed_path(rel, cfg)
    max_nloc = int(cfg["max_nloc_gui"] if relaxed else cfg["max_nloc_core"])
    max_ccn = int(cfg["max_ccn_gui"] if relaxed else cfg["max_ccn_core"])
    max_params = int(cfg["max_params"])
    max_nesting = int(cfg["max_nesting"])
    max_useful = int(cfg["max_cpp_useful_lines"])
    allowlist = frozenset(cfg.get("param_allowlist", []))

    if path.suffix.lower() in {".h", ".hpp", ".hh", ".cpp", ".cc", ".cxx"}:
        useful = useful_line_count(text)
        if useful > max_useful:
            report_file = full_tree
            if not full_tree and base is not None:
                before = base_file_useful_lines(root, rel, base)
                if before is None:
                    report_file = True
                elif useful > before:
                    report_file = True
            elif not full_tree and base is None:
                report_file = True
            if report_file:
                findings.append(
                    Finding(
                        path=rel,
                        kind="file-size",
                        detail=f"useful lines {useful} > {max_useful}",
                        severity=severity_for_file(useful),
                        score=float(useful),
                    )
                )

    analysis = lizard.analyze_file(str(path))
    for fn in analysis.function_list:
        start = int(fn.start_line)
        end = int(fn.end_line)
        if not function_intersects(start, end, changed_lines):
            continue
        name = fn.name
        nloc = int(fn.nloc)
        ccn = int(fn.cyclomatic_complexity)
        params = int(fn.parameter_count)
        nesting = max_nesting_in_range(lines, start, end)
        if nloc > max_nloc:
            findings.append(
                Finding(
                    path=rel,
                    kind="function-length",
                    detail=f"{name} nloc={nloc} > {max_nloc} (L{start}-{end})",
                    severity=severity_for_nloc(nloc, max_nloc),
                    score=float(nloc),
                )
            )
        simple_name = name.split("::")[-1]
        if params > max_params and simple_name not in allowlist:
            findings.append(
                Finding(
                    path=rel,
                    kind="parameters",
                    detail=f"{name} params={params} > {max_params} (L{start})",
                    severity="serious" if params >= 7 else "light",
                    score=float(params),
                )
            )
        if ccn > max_ccn:
            findings.append(
                Finding(
                    path=rel,
                    kind="complexity",
                    detail=f"{name} ccn={ccn} > {max_ccn} (L{start})",
                    severity=severity_for_ccn(ccn, max_ccn),
                    score=float(ccn),
                )
            )
        if nesting > max_nesting:
            findings.append(
                Finding(
                    path=rel,
                    kind="nesting",
                    detail=f"{name} nesting≈{nesting} > {max_nesting} (L{start})",
                    severity="serious" if nesting >= 7 else "light",
                    score=float(nesting),
                )
            )
    return findings


def print_report(findings: list[Finding]) -> None:
    if not findings:
        print("Quality gate OK — no threshold violations.")
        return
    by_sev: dict[str, list[Finding]] = defaultdict(list)
    for finding in findings:
        by_sev[finding.severity].append(finding)
    for sev in ("critical", "serious", "light"):
        items = by_sev.get(sev, [])
        if not items:
            continue
        print(f"\n=== {sev.upper()} ({len(items)}) ===")
        for item in sorted(items, key=lambda x: (-x.score, x.path, x.detail)):
            print(f"  [{item.kind}] {item.path}: {item.detail}")


def main() -> int:
    parser = argparse.ArgumentParser(description="C++ quality gate on the diff")
    parser.add_argument("--root", default=".")
    parser.add_argument("--base", default="origin/main")
    parser.add_argument("--head", default="HEAD")
    parser.add_argument("--all", action="store_true")
    args = parser.parse_args()
    root = Path(args.root).resolve()
    cfg = load_config(root)

    in_git = bool(git_lines(root, ["git", "rev-parse", "--is-inside-work-tree"]))
    full_tree = args.all or not in_git
    if not full_tree and not git_lines(root, ["git", "rev-parse", "--verify", args.base]):
        print(f"Quality gate FAILED — git base ref not found: {args.base}", file=sys.stderr)
        return 1

    files = collect_all_files(root, cfg) if full_tree else collect_changed_files(
        root, cfg, args.base, args.head
    )
    if not files:
        print("No C++ files in gate scopes — quality gate OK.")
        return 0

    mode = "full tree" if full_tree else "touched files (hunk-aware)"
    print(f"Quality gate — {mode} ({len(files)} file(s))")
    if not full_tree:
        for rel in files:
            print(f"  - {rel}")

    line_map = None if full_tree else parse_diff_line_ranges(root, cfg, args.base, args.head)
    findings: list[Finding] = []
    for rel in files:
        changed = None if full_tree else line_map.get(rel, set())
        findings.extend(
            analyse_file(
                root,
                rel,
                cfg,
                changed_lines=changed,
                base=None if full_tree else args.base,
                full_tree=full_tree,
            )
        )

    print_report(findings)
    if findings:
        if full_tree:
            print(
                f"\nDiagnostic complete — {len(findings)} finding(s) in the tree (exit 0)."
            )
            return 0
        print(
            f"\nQuality gate FAILED — {len(findings)} finding(s). "
            "Fix signals on changed functions; do not redesign unrelated code.",
            file=sys.stderr,
        )
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
