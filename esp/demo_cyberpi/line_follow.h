/*
 *  白地の黒線を追う制御（ハードウェアに触らない。ホストテストは test_line_follow.c）
 *
 *  Quad RGB センサーの offset に比例した速度差を左右に付ける。比率は純正の
 *  「白地に黒線」の例（出力 30 ∓ 0.6 × offset[%]）と同じ。ただし純正はモータの出力，
 *  ここは速度（rpm）を指令する。
 */
#ifndef LINE_FOLLOW_H
#define LINE_FOLLOW_H

#include <stdint.h>

#define LINE_BASE_RPM		30
#define LINE_MAX_RPM		60			/* 走行試験で確かめた範囲 */
#define LINE_OFFSET_FULL	512			/* 純正ドライバが 100% とする値 */
#define LINE_ALL_WHITE		0x0FU
#define LINE_ALL_BLACK		0x00U
#define LINE_LOST_MS		500U		/* 線の端が見えないまま走り続けてよい時間 */

typedef enum {
	LINE_RUN,
	LINE_LOST,			/* 4 個とも白のまま: 線から外れた */
	LINE_BLACK			/* 4 個とも黒のまま: 太い横線か，持ち上げられた */
} line_result_t;

typedef struct {
	int32_t		offset;		/* 最後に線が見えていたときの値 */
	uint32_t	white_ms, black_ms;
} line_follow_t;

extern void	line_follow_init(line_follow_t *lf);
/*
 *  white は 4 個の白黒（1=白）を並べた 4 ビット，dt_ms は前回からの時間。
 *  LINE_RUN 以外では左右とも 0 を返す。
 */
extern line_result_t	line_follow_step(line_follow_t *lf, uint32_t white, int32_t offset,
										uint32_t dt_ms, int *left_rpm, int *right_rpm);

#endif /* LINE_FOLLOW_H */
