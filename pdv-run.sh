#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")"
umask 077
exec ./PDVAKD "${1:-CAIXA-01}" "${2:-}"
