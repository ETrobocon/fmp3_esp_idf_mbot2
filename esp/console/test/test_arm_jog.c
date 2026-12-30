/*
 *  arm_jog.c のホスト単体テスト
 */
#include <stdio.h>
#include "arm_jog.h"

#define CHECK(c) do { if (!(c)) { printf("  %s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #c); return 1; } } while (0)

int
main(void)
{
	arm_jog_t	j = { 20, 149, 90, 0, false };
	int			i;

	arm_jog_init(&j);
	/* 入る前から倒していたら，離すまで動かない */
	for (i = 0; i < 5; i++) {
		CHECK(!arm_jog_step(&j, true, false) && j.deg < 0);
	}
	CHECK(!arm_jog_step(&j, false, false));
	/* 1 回目は 90 度へ。倒し続けても続きは動かない */
	CHECK(arm_jog_step(&j, false, true) && j.deg == 90);
	for (i = 0; i < 100; i++) {
		CHECK(!arm_jog_step(&j, false, true) && j.deg == 90);
	}
	/* 離して倒し直すと 1 度ずつ。両端で止まり，指令も出さない */
	CHECK(!arm_jog_step(&j, false, false));
	for (i = 89; i >= 20; i--) {
		CHECK(arm_jog_step(&j, false, true) && j.deg == i);
	}
	CHECK(!arm_jog_step(&j, false, true) && j.deg == 20);
	for (i = 21; i <= 149; i++) {
		CHECK(arm_jog_step(&j, true, false) && j.deg == i);
	}
	CHECK(!arm_jog_step(&j, true, false) && j.deg == 149);
	CHECK(!arm_jog_step(&j, true, true) && j.deg == 149);
	/* 力を抜いたら，はじめに戻る */
	arm_jog_init(&j);
	CHECK(!arm_jog_step(&j, true, false) && !arm_jog_step(&j, true, true) && !arm_jog_step(&j, true, false));
	CHECK(!arm_jog_step(&j, false, false) && arm_jog_step(&j, true, false) && j.deg == 90);
	return 0;
}
