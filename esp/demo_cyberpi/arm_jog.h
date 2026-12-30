/*
 *  サーボ 1 個を 2 つのキーで少しずつ動かすときの判断。
 *  ハードウェアにも OS にも触れないので，ホストで単体テストできる
 *  （esp/console/test/test_arm_jog.c）。
 */
#ifndef ARM_JOG_H
#define ARM_JOG_H

#include <stdbool.h>

typedef struct {
	int		min, max;	/* 指令してよい角度の範囲（両端を含む） */
	int		first;		/* いまの角度が分からないときに，はじめに指令する角度 */
	int		deg;		/* 指令した角度。負: 分からない（力が抜けている） */
	bool	wait;		/* キーを離すまで動かさない */
} arm_jog_t;

/* 力が抜けた状態にする。押しているキーは，いったん離すまで効かない */
extern void	arm_jog_init(arm_jog_t *j);
/*
 *  一定の周期で呼ぶ。角度を指令すべきなら true（j->deg に入っている）。
 *  角度が分からないときの 1 回目は first へ一気に動くので，そこで止めて，
 *  キーを離すまで続きを動かさない。
 */
extern bool	arm_jog_step(arm_jog_t *j, bool inc, bool dec);

#endif /* ARM_JOG_H */
