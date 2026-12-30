/*
 *  CyberPi の偽物（cyberpi_port.h の実装）。I2C の 2 本線をビット単位で追って
 *  AW9523B 2 個とモーションセンサーを，SPI の送信を受けて ST7735 の画面メモリを模擬する。
 *  D/C は本物と同じくエキスパンダ 0x58 のポート 1 の出力から取る。
 */
#ifndef FAKE_CYBERPI_H
#define FAKE_CYBERPI_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
	uint8_t		aw[3][256];			/* [0]=0x58, [1]=0x5B, [2]=0x69 のレジスタ */
	uint8_t		in0, in1;			/* 0x58 の入力ピンのレベル（1 = 離している） */
	bool		absent;				/* どの番地も応答しない */
	int			nack_next;			/* この回数だけ番地に NACK を返す */
	int			stretch;			/* SCL を放してもこの回数は L に見える */
	int			sda_stuck_clocks;	/* この数の SCL パルスまで SDA を L に握る */
	int			writes;				/* 完了したレジスタ書込みの数 */
	int			i2c_errors;			/* 規格外の波形（H の間の余計な SDA 変化など） */

	uint16_t	gram[132][132];		/* [行][列]。パネルの原点は (2, 3) */
	int			spi_errors;			/* リセット中の送信・範囲外の書込みなど */
	uint8_t		madctl, colmod;
	bool		display_on, awake;
	uint32_t	ms;					/* 待った時間の合計 */
	uint8_t		shake;				/* 待つたびに z まわりの角速度の上位バイトと XOR する */
} fake_t;

extern fake_t	fake;
extern void		fake_reset(void);
extern uint16_t	fake_px(int x, int y);		/* 画面座標の画素 */

#endif /* FAKE_CYBERPI_H */
