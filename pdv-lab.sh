#!/usr/bin/env bash
# Prepare a separate, throwaway installation with explicitly labelled test stock.
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")"
umask 077
for f in SuperMarketAKD supermarket-worker PDVAKD pdv-worker native/libsupermarket.so native/libpdv.so; do
    test -x "$f" || { echo "Execute ./build.sh antes de preparar o laboratório." >&2; exit 1; }
done
lab="$(mktemp -d "${TMPDIR:-/tmp}/pdvakd-lab.XXXXXX")"
mkdir -p "$lab/native" "$lab/dados/imagens"
cp SuperMarketAKD supermarket-worker PDVAKD pdv-worker run.sh pdv-run.sh "$lab/"
cp native/libsupermarket.so native/libpdv.so "$lab/native/"
cp dados/catalogo.csv "$lab/dados/"
# Copy only public catalog pictures, not local photos or operational database.
python3 - "$lab" <<'PY'
from pathlib import Path
import csv, shutil, sys
lab=Path(sys.argv[1])
with open('dados/catalogo.csv',encoding='utf-8',newline='') as f:
    images={r['imagem'] for r in csv.DictReader(f)}
images.add('placeholder.jpg')
for name in images:
    if Path(name).name != name: raise ValueError('nome de imagem inválido')
    shutil.copy2(Path('dados/imagens')/name,lab/'dados/imagens'/name)
PY
(
 cd "$lab"
 ./pdv-worker init
 ./supermarket-worker move SKU-0001 in 1 "LAB: única unidade"
 ./supermarket-worker price SKU-0001 1299
 ./supermarket-worker move SKU-0002 in 10 "LAB: massa de teste"
 ./supermarket-worker price SKU-0002 899
 ./supermarket-worker move 7896791904336 in 3 "LAB: leitura EAN"
 ./supermarket-worker price 7896791904336 1099
) >&2
echo "Laboratório criado em: $lab" >&2
printf '%s\n' "$lab"
