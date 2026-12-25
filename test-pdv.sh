#!/usr/bin/env bash
# Reproducible, no operational database is read or modified.
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")"
: "${AKDLANGC:=akdlangc}" "${CC:=cc}"
out="${1:-evidencias-pdv-local/$(date -u +%Y%m%dT%H%M%SZ)}"
mkdir -p "$out"; out="$(realpath "$out")"
tmp="$(mktemp -d)"; trap 'rm -rf -- "$tmp"' EXIT
mkdir -p "$tmp/cache"
export XDG_CACHE_HOME="$tmp/cache"
{
 "$AKDLANGC" --version
 sha256sum "$(command -v "$AKDLANGC")"
 "$CC" --version | head -1
} > "$out/ambiente.log"
./build.sh 2>&1 | tee "$out/build.log"
python3 -u testes/test_pdv.py --stress "${PDV_STRESS:-1000}" --saida "$out" 2>&1 | tee "$out/integracao.log"
read -r -a cflags <<< "${GTK_CFLAGS:-$(pkg-config --cflags gtk+-3.0)}"
read -r -a libs <<< "${GTK_LIBS:-$(pkg-config --libs gtk+-3.0)}"
"$CC" -Wall -Wextra "${cflags[@]}" testes/test_pdv_headless.c "${libs[@]}" -o "$tmp/pdv-headless"
(cd "$tmp" && ./pdv-headless) 2>&1 | tee "$out/gtk-headless.log"
cp "$tmp/comprovante-teste.pdf" "$out/"
python3 testes/test_pdv_lab.py 2>&1 | tee "$out/laboratorio.log"
./test-pdv-add.sh 2>&1 | tee "$out/adicionar-assincrono.log"
sha256sum lib/pdv.akdl pdv_worker.akdl pdv_main.akdl native/pdv.akdl native/pdv.c native/supermarket.c build.sh pdv-run.sh pdv-lab.sh test-pdv.sh testes/test_pdv.py testes/test_pdv_headless.c testes/test_pdv_lab.py test-pdv-add.sh testes/test_pdv_add.c homologar.py > "$out/fontes.sha256"
sha256sum PDVAKD pdv-worker native/libpdv.so > "$out/binarios.sha256"
echo "Gate PDV automatizado aprovado | testes gráficos interativos pendentes" | tee "$out/gate.txt"
