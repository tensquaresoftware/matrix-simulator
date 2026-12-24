#!/usr/bin/env bash
# Local quality gate — same commands as the CI quality-gate job.
#
# Usage:
#   bash Scripts/quality/run_quality_gate.sh
#   bash Scripts/quality/run_quality_gate.sh --base origin/main
#
# From the catalogue (before Phase 3 install), pass --root to a project tree
# and keep this script next to the C++ gates. Common scripts are resolved from
# the catalogue layout or from Scripts/quality/ after install.

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT=""
BASE=""
ALL=false

usage() {
  cat <<'EOF'
Usage: run_quality_gate.sh [options]

  --root DIR    Project root (default: git toplevel, else cwd)
  --base REF    Diff base (default: origin/main, else main, else HEAD~1)
                Missing base: first-import fallback (comments blocking)
  --all         Full-tree diagnostic for lizard / comments (exit 0 on those)
  -h, --help    Show this help
EOF
}

while [ $# -gt 0 ]; do
  case "$1" in
    --root)
      ROOT="$2"
      shift 2
      ;;
    --base)
      BASE="$2"
      shift 2
      ;;
    --all)
      ALL=true
      shift
      ;;
    -h | --help)
      usage
      exit 0
      ;;
    *)
      echo "Unknown option: $1" >&2
      usage >&2
      exit 2
      ;;
  esac
done

if [ -z "$ROOT" ]; then
  ROOT="$(git rev-parse --show-toplevel 2>/dev/null || pwd)"
fi
ROOT="$(cd "$ROOT" && pwd)"

resolve_common() {
  local name="$1"
  if [ -f "$SCRIPT_DIR/$name" ]; then
    echo "$SCRIPT_DIR/$name"
    return
  fi
  if [ -f "$SCRIPT_DIR/../../common/quality/$name" ]; then
    echo "$SCRIPT_DIR/../../common/quality/$name"
    return
  fi
  echo "Missing common gate script: $name" >&2
  exit 2
}

LINT_COMMENTS="$(resolve_common lint_comments.py)"
CHECK_PATHS="$(resolve_common check_machine_paths.py)"
LINT_CPP="$SCRIPT_DIR/lint_touched.py"
CHECK_LAYERS="$SCRIPT_DIR/check_core_gui_includes.py"
CHECK_REALTIME="$SCRIPT_DIR/check_realtime.py"

if [ ! -f "$LINT_CPP" ] || [ ! -f "$CHECK_REALTIME" ]; then
  echo "Missing C++ gate script next to run_quality_gate.sh" >&2
  exit 2
fi

if ! python3 -c "import lizard" 2>/dev/null; then
  echo "Missing dependency: lizard." >&2
  echo "Install with: python3 -m pip install -r Scripts/quality/requirements.txt" >&2
  exit 2
fi

if [ -z "$BASE" ]; then
  if git -C "$ROOT" rev-parse --verify origin/main >/dev/null 2>&1; then
    BASE="origin/main"
  elif git -C "$ROOT" rev-parse --verify main >/dev/null 2>&1; then
    BASE="main"
  else
    BASE="HEAD~1"
  fi
fi

FIRST_IMPORT=false
if [ "$ALL" != true ] && ! git -C "$ROOT" rev-parse --verify "$BASE" >/dev/null 2>&1; then
  FIRST_IMPORT=true
fi

echo "== quality gate root: $ROOT =="
echo "== base: $BASE =="
if [ "$FIRST_IMPORT" = true ]; then
  echo "== base not found — first-import fallback (comments blocking, metrics diagnostic) =="
fi

python3 "$CHECK_PATHS" --root "$ROOT"

if [ "$ALL" = true ]; then
  python3 "$LINT_COMMENTS" --root "$ROOT" --all
  python3 "$LINT_CPP" --root "$ROOT" --all
  python3 "$CHECK_LAYERS" --root "$ROOT" --all
  python3 "$CHECK_REALTIME" --root "$ROOT" --all
  PACKER_TESTS="$ROOT/Scripts/release/tests"
  if [ ! -d "$PACKER_TESTS" ]; then
    echo "Missing packer unit tests: $PACKER_TESTS" >&2
    exit 2
  fi
  echo
  echo "== packer unit tests =="
  python3 -m unittest discover -s "$PACKER_TESTS" -v
  exit 0
fi

python3 "$LINT_COMMENTS" --root "$ROOT" --base "$BASE"
if [ "$FIRST_IMPORT" = true ]; then
  python3 "$LINT_CPP" --root "$ROOT" --all
  python3 "$CHECK_LAYERS" --root "$ROOT" --all
else
  python3 "$LINT_CPP" --root "$ROOT" --base "$BASE"
  python3 "$CHECK_LAYERS" --root "$ROOT" --base "$BASE"
fi
python3 "$CHECK_REALTIME" --root "$ROOT" --base "$BASE"

PACKER_TESTS="$ROOT/Scripts/release/tests"
if [ ! -d "$PACKER_TESTS" ]; then
  echo "Missing packer unit tests: $PACKER_TESTS" >&2
  exit 2
fi
echo
echo "== packer unit tests =="
python3 -m unittest discover -s "$PACKER_TESTS" -v

echo
echo "Quality gate OK."
