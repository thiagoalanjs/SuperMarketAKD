#!/usr/bin/env bash
# Real worker and optional GTK callback test, with disposable catalogue.
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")"
: "${CC:=cc}"
tmp="$(mktemp -d)"; trap 'rm -rf -- "$tmp"' EXIT
export TMPDIR="$tmp"
read -r -a cflags <<< "${GTK_CFLAGS:-$(pkg-config --cflags gtk+-3.0)}"
read -r -a libs <<< "${GTK_LIBS:-$(pkg-config --libs gtk+-3.0)}"
"$CC" -Wall -Wextra "${cflags[@]}" testes/test_pdv_add.c "${libs[@]}" -o "$tmp/test-add"
LAB="$(./pdv-lab.sh)"
(cd "$LAB" && "$tmp/test-add" "$@")
