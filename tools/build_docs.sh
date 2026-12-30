#!/usr/bin/env bash
# Rebuild all assignment PDFs and the skills index from their LaTeX sources.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

build() {
  local dir="$1" file="$2" log
  log="$(mktemp)"
  if ! ( cd "$dir" && pdflatex -interaction=nonstopmode -halt-on-error -file-line-error "$file" >"$log" 2>&1 \
         && pdflatex -interaction=nonstopmode -halt-on-error -file-line-error "$file" >"$log" 2>&1 ); then
    echo "FAILED: $dir/$file" >&2
    tail -30 "$log" >&2
    rm -f "$log"
    exit 1
  fi
  rm -f "$log"
}

for m in 01-core 02-tools 03-machine 04-concurrency 05-domain 06-side; do
  build "$ROOT/$m/docs" assignment.tex
  echo "built $m/docs/assignment.pdf"
done
build "$ROOT/docs" skills-index.tex
echo "built docs/skills-index.pdf"

find "$ROOT" -type f \( -name '*.aux' -o -name '*.log' -o -name '*.toc' -o -name '*.synctex.gz' -o -name '*.fls' -o -name '*.fdb_latexmk' -o -name 'assignment.out' -o -name 'skills-index.out' \) -delete
