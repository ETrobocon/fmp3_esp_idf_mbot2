#!/usr/bin/env bash
#
# scripts/gen_cyberpi_api_docs.sh
#
# CyberPi + mBot2 の C 言語 API（esp/cyberpi_api/*.h）の説明書を doxygen で作る。
#
#   bash scripts/gen_cyberpi_api_docs.sh          英語と日本語の両方
#   bash scripts/gen_cyberpi_api_docs.sh ja       日本語だけ（en なら英語だけ）
#
# 出力先は build/cyberpi_api_docs/{en,ja}/index.html。説明の抜けがあれば失敗する。
#
set -eu
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="$ROOT/build/cyberpi_api_docs"

[ $# -gt 0 ] || set -- en ja
for lang in "$@"; do
	case "$lang" in
	en | ja) ;;
	*) echo "usage: $0 [en] [ja]" >&2; exit 2 ;;
	esac
done
command -v doxygen >/dev/null || {
	echo "doxygen が見つかりません（macOS: brew install doxygen）" >&2
	exit 1
}

mkdir -p "$OUT"
cd "$ROOT/esp/cyberpi_api/doxygen"
for lang in "$@"; do
	rm -rf "${OUT:?}/$lang"
	doxygen "Doxyfile.$lang"
	echo "$OUT/$lang/index.html"
done
