/*
 *  音の生成と分析（整数演算だけ。ハードウェアに依存しない）
 */
#ifndef AUDIO_DSP_H
#define AUDIO_DSP_H

#include <stdint.h>

/* 1 周 = 65536 とした位相の正弦。±32767 */
extern int32_t	audio_sin(uint16_t phase);
/* 位相の進み。1 標本ごとに足す */
extern uint32_t	audio_step(uint32_t hz, uint32_t rate);		/* 上位 16 ビットが位相 */

/* 平均を引いた実効値 */
extern int32_t	audio_rms(const int16_t *s, int n);
/* 平均からの最大のずれ */
extern int32_t	audio_peak(const int16_t *s, int n);
/* 周波数 hz の成分の振幅。hz * n / rate が整数になる長さで使う */
extern int32_t	audio_tone_level(const int16_t *s, int n, uint32_t hz, uint32_t rate);

#endif /* AUDIO_DSP_H */
