#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")"
: "${AKDLANGC:=akdlangc}"
: "${CC:=cc}"
umask 077
"$AKDLANGC" exec testes/test_core.akdl
python3 testes/test_integration.py
tmp="$(mktemp -d)"
trap 'rm -rf -- "$tmp"' EXIT
mkdir -p "$tmp/dados"
cp supermarket-worker "$tmp/"
cp dados/catalogo.csv "$tmp/dados/"
ln -s "$PWD/dados/imagens" "$tmp/dados/imagens"
read -r -a cflags <<< "${GTK_CFLAGS:-$(pkg-config --cflags gtk+-3.0)}"
read -r -a libs <<< "${GTK_LIBS:-$(pkg-config --libs gtk+-3.0)}"
"$CC" -Wall -Wextra "${cflags[@]}" testes/test_gui_headless.c "${libs[@]}" -o "$tmp/test-ui"
(cd "$tmp" && ./test-ui)
