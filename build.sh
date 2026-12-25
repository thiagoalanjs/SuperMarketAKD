#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")"
: "${AKDLANGC:=akdlangc}"
: "${CC:=cc}"
read -r -a cflags <<< "${GTK_CFLAGS:-$(pkg-config --cflags gtk+-3.0)}"
read -r -a libs <<< "${GTK_LIBS:-$(pkg-config --libs gtk+-3.0)}"
"$CC" -O2 -Wall -Wextra -fPIC -shared "${cflags[@]}" native/supermarket.c "${libs[@]}" -o native/libsupermarket.so
"$AKDLANGC" worker.akdl -o supermarket-worker
"$AKDLANGC" main.akdl -o SuperMarketAKD
"$CC" -O2 -Wall -Wextra -fPIC -shared "${cflags[@]}" native/pdv.c "${libs[@]}" -o native/libpdv.so
"$AKDLANGC" pdv_worker.akdl -o pdv-worker
"$AKDLANGC" pdv_main.akdl -o PDVAKD
echo "Pronto: ./run.sh ou ./pdv-run.sh CAIXA-01"
