#!/usr/bin/env bash
#
# scripts/gen_cyberpi_api_docs.sh
#
# CyberPi + mBot2 の C 言語 API（esp/cyberpi_api/*.h）と C++ API（esp/cyberpi_api_cpp/*.h）の
# 説明書を doxygen で作る。
#
#   bash scripts/gen_cyberpi_api_docs.sh          英語と日本語の両方
#   bash scripts/gen_cyberpi_api_docs.sh ja       日本語だけ（en なら英語だけ）
#
# 出力先は build/cyberpi_api_docs/{en,ja}/index.html（C 言語）と
# build/cyberpi_cpp_api_docs/{en,ja}/index.html（C++）。説明の抜けがあれば失敗する。
#
set -eu
ROOT="$(cd "$(dirname "$0")/.." && pwd)"

[ $# -gt 0 ] || set -- en ja
for lang in "$@"; do
	case "$lang" in
	en | ja) ;;
	*) echo "usage: $0 [en] [ja]" >&2; exit 2 ;;
	esac
done
command -v doxygen >/dev/null || {
	echo "doxygen が見つかりません（macOS: brew install doxygen，Debian・Ubuntu: sudo apt install doxygen）" >&2
	exit 1
}

# generate ソースのフォルダー 出力先 言語...
generate() {
	local src="$ROOT/esp/$1/doxygen" out="$ROOT/build/$2" lang
	shift 2
	mkdir -p "$out"
	cd "$src"
	for lang in "$@"; do
		rm -rf "${out:?}/$lang"
		doxygen "Doxyfile.$lang"
		echo "$out/$lang/index.html"
	done
}
generate cyberpi_api cyberpi_api_docs "$@"
generate cyberpi_api_cpp cyberpi_cpp_api_docs "$@"
