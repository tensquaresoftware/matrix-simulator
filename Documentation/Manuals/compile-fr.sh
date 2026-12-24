#!/usr/bin/env bash
# Compile the French user manual (Typst → PDF).
# Usage (from this directory or repo root):
#   Documentation/Manuals/compile-fr.sh
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${ROOT}/../.." && pwd)"
OUT_DIR="${ROOT}/PDF"
OUT="${OUT_DIR}/Matrix-Simulator-Manuel-Utilisateur.pdf"
SRC="${ROOT}/Source/Matrix-Simulator-Manuel-Utilisateur.typ"
CMAKE_LISTS="${REPO_ROOT}/CMakeLists.txt"
mkdir -p "${OUT_DIR}"

if ! command -v typst >/dev/null 2>&1; then
  echo "Error: typst is not installed. Try: brew install typst" >&2
  exit 1
fi

PRODUCT_VERSION="$(
  sed -n 's/^project(Matrix-Simulator VERSION \([^ )]*\).*/\1/p' "${CMAKE_LISTS}" | head -n1
)"
if [[ -z "${PRODUCT_VERSION}" ]]; then
  echo "Error: could not read project(Matrix-Simulator VERSION …) from ${CMAKE_LISTS}" >&2
  exit 1
fi
REVISION_DATE="$(date +%d/%m/%Y)"

typst compile \
  --root "${ROOT}" \
  --font-path "${ROOT}/Fonts" \
  --ignore-system-fonts \
  --input "product-version=${PRODUCT_VERSION}" \
  --input "revision-date=${REVISION_DATE}" \
  "${SRC}" \
  "${OUT}"

echo "Wrote ${OUT} (product ${PRODUCT_VERSION}, revision ${REVISION_DATE})"
ls -lh "${OUT}"
