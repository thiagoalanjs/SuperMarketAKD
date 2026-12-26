#!/usr/bin/env bash
# AKQUALY: nao usa banco operacional, nem rede ou GTK.
set -euo pipefail
umask 077
cd -- "$(dirname -- "${BASH_SOURCE[0]}")"
: "${AKDLANGC:=akdlangc}"
compiler="$(command -v "$AKDLANGC")"
compiler="$(realpath "$compiler")"
out="${1:-evidencias-akqualy-local/$(date -u +%Y%m%dT%H%M%SZ)-$$}"
mkdir -p "$out"
out="$(realpath "$out")"
# Evita sobrescrever evidencias de uma execucao anterior.
mkdir "$out/normal" "$out/stress"
tmp="$(mktemp -d)"
trap 'rm -rf -- "$tmp"' EXIT
{
    "$compiler" --version
    sha256sum "$compiler"
    sha256sum testes/test_akqualy.akdl lib/estoque.akdl lib/precos.akdl lib/pdv.akdl
} > "$out/ambiente.log"
"$compiler" testes/test_akqualy.akdl -o "$tmp/test-akqualy" 2>&1 | tee "$out/build.log"
result=0
for mode in normal stress; do
    rc=0
    if [[ "$mode" == stress ]]; then
        (cd "$out/$mode" && AKDLANG_GC_STRESS=1 "$tmp/test-akqualy") 2>&1 | tee "$out/$mode/execucao.log" || rc=$?
    else
        (cd "$out/$mode" && env -u AKDLANG_GC_STRESS "$tmp/test-akqualy") 2>&1 | tee "$out/$mode/execucao.log" || rc=$?
    fi
    printf '%s\n' "$rc" > "$out/$mode/exit-code.txt"
    if [[ "$rc" != 0 ]]; then result=1; fi
done
echo "Evidencias: $out"
exit "$result"
