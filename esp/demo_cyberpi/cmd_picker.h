/*
 *  コマンド選択（CyberPi にはキーボードが無いので，sample1 の 1 文字コマンドを
 *  ジョイスティックで選んで送る）。描画も I2C も知らない純粋な状態機械。
 *
 *    左右: 1 つ移動（押し続けると繰り返す。端で反対側へ回る）
 *    上下: PICKER_JUMP 個移動      A・ジョイスティック押込み: 送る
 *    B: 先頭へ戻る
 */
#ifndef CMD_PICKER_H
#define CMD_PICKER_H

#include <stdint.h>

#define PICKER_JUMP			5
#define PICKER_REPEAT_FIRST	400U	/* 繰返しが始まるまで [ms] */
#define PICKER_REPEAT_NEXT	120U	/* 繰返しの間隔 [ms] */

typedef struct {
	int			index;		/* 選んでいるコマンド */
	uint16_t	prev;		/* 前回のボタン */
	uint32_t	hold_ms;	/* 次の繰返しまでの残り */
} picker_t;

extern void			picker_init(picker_t *p);
/* 前回から elapsed_ms 後のボタン（CYBERPI_KEY_*）を渡す。送る文字か 0 を返す */
extern int			picker_step(picker_t *p, uint16_t keys, uint32_t elapsed_ms);
extern int			picker_count(void);
extern char			picker_char(int index);		/* 範囲外は ' ' */
extern const char	*picker_desc(int index);	/* 21 文字以内の説明 */

#endif /* CMD_PICKER_H */
