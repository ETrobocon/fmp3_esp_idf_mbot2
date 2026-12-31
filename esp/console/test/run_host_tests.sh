#!/bin/bash
#
#  esp/console と esp/demo_tab5 の純ロジックをホストの gcc で単体テストする。
#  使い方: bash esp/console/test/run_host_tests.sh   （rc=0 で ALL PASS）
#
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
CON="$(cd "$HERE/.." && pwd)"
DEMO="$(cd "$CON/../demo_tab5" 2>/dev/null && pwd || echo "$CON/../demo_tab5")"
OUT="${OUT:-$(mktemp -d)}"
CC="${HOSTCC:-gcc}"
CFLAGS="-std=c99 -Wall -Wextra -Werror -O0 -g -DCONSOLE_HOST_TEST -I$HERE -I$CON -I$DEMO"
fail=0

run() {	# run <name> <sources...>
	local name="$1"; shift
	if ! $CC $CFLAGS -o "$OUT/$name" "$@" >"$OUT/$name.build.log" 2>&1; then
		echo "BUILD FAIL: $name"; sed -n 1,20p "$OUT/$name.build.log"; fail=1; return
	fi
	if ! "$OUT/$name"; then
		echo "FAIL: $name"; fail=1; return
	fi
	echo "PASS: $name"
}

run test_console_sio "$HERE/test_console_sio.c" "$HERE/host_stubs.c" \
	"$CON/console_sio.c" "$CON/sio_mux.c"
[ -f "$HERE/test_term_model.c" ] && run test_term_model "$HERE/test_term_model.c" "$CON/term_model.c"
[ -f "$HERE/test_kbd_layout.c" ] && run test_kbd_layout "$HERE/test_kbd_layout.c" "$DEMO/kbd_layout.c"
CP="$(cd "$CON/../demo_cardputer" 2>/dev/null && pwd || echo "$CON/../demo_cardputer")"
[ -f "$HERE/test_cardputer_keymap.c" ] && CFLAGS="$CFLAGS -I$CP" run test_cardputer_keymap "$HERE/test_cardputer_keymap.c" "$CP/cardputer_keymap.c"
[ -f "$HERE/test_tca8418.c" ] && CFLAGS="$CFLAGS -I$CP" run test_tca8418 "$HERE/test_tca8418.c" "$CP/tca8418.c"
CY="$(cd "$CON/../demo_cyberpi" && pwd)"
API="$(cd "$CON/../cyberpi_api" && pwd)"
CFLAGS="$CFLAGS -I$API -I$CY" run test_cmd_picker "$HERE/test_cmd_picker.c" "$CY/cmd_picker.c"
CFLAGS="$CFLAGS -I$API" run test_mbot2_shield "$HERE/test_mbot2_shield.c" "$API/neurons.c" "$API/mbot2_dev.c" "$API/mbot2_shield.c" "$API/mbot2_sensor.c"
CFLAGS="$CFLAGS -I$API" run test_line_follow "$HERE/test_line_follow.c" "$API/line_follow.c" -lm
CFLAGS="$CFLAGS -I$API" run test_arm_jog "$HERE/test_arm_jog.c" "$API/arm_jog.c"
CFLAGS="$CFLAGS -I$API" run test_audio_dsp "$HERE/test_audio_dsp.c" "$API/audio_dsp.c" -lm
#  フォント（glcdfont.h）は M5GFX サブモジュールから借りている
M5GFX="$(cd "$CON/../../m5/M5GFX/src" 2>/dev/null && pwd || true)"
if [ -f "$M5GFX/lgfx/Fonts/glcdfont.h" ]; then
	CFLAGS="$CFLAGS -I$API -I$CY -I$M5GFX" run test_cyberpi_board "$HERE/test_cyberpi_board.c" \
		"$HERE/fake_cyberpi.c" "$API/cyberpi_i2c.c" "$API/cyberpi_board.c" "$API/cyberpi_imu.c" "$API/cyberpi_lcd.c" "$CY/cmd_picker.c" -lm
	#  C++ API は，カーネルの偽物（cpp_host/）と一緒に C++ でコンパイルする
	CPP="$(cd "$CON/../cyberpi_api_cpp" && pwd)"
	for f in neurons audio_dsp line_follow; do
		$CC $CFLAGS -I"$API" -c -o "$OUT/cpp_$f.o" "$API/$f.c" || fail=1
	done
	CC="${HOSTCXX:-g++}" CFLAGS="-std=gnu++17 -Wall -Wextra -Werror -O0 -g -I$HERE/cpp_host -I$CPP -I$CPP/src -I$API -I$M5GFX -I$CY/app/sample_cpp5 -I$CY/app/sample_cpp5/LineTracer" \
		run test_cyberpi_cpp "$HERE/test_cyberpi_cpp.cpp" "$CPP"/src/*.cpp "$CY/app/sample_cpp5/LineTracer/LineTracer.cpp" "$OUT/cpp_neurons.o" "$OUT/cpp_audio_dsp.o" "$OUT/cpp_line_follow.o"
else
	echo "FAIL: test_cyberpi_board・test_cyberpi_cpp（m5/M5GFX が未取得: git submodule update --init m5/M5GFX）"; fail=1
fi

if [ $fail -eq 0 ]; then echo "ALL PASS"; exit 0; fi
echo "SOME FAILED"; exit 1
