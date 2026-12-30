/*
 *  CyberPi のスピーカーとマイク（16kHz・モノラル。割込みを使わずポーリングで動く）
 *
 *    スピーカー  ESP32 内蔵 DAC（GPIO25，8 ビット）→ アンプ。I2S0 の DMA で送る
 *    マイク      ES8218E（I2C 0x10）→ I2S1（BCK=13 WS=14 データ=35 MCLK=0）
 *
 *  どの関数も排他をしない。cyberpi_port.h と同じ 1 つのタスクから呼ぶこと。
 *  先に cyberpi_board_init() を済ませておく。
 */
#ifndef CYBERPI_AUDIO_H
#define CYBERPI_AUDIO_H

#include <stdbool.h>
#include <stdint.h>

#define CYBERPI_AUDIO_RATE	16000U
#define CYBERPI_AUDIO_BLOCK	128		/* 読み書きの単位（8ms） */

extern bool	cyberpi_spk_start(void);
extern void	cyberpi_spk_stop(void);
/* BLOCK 個の値（±127）を送る。空きがなければ待つ。間に合わないと前の音を繰り返す */
extern bool	cyberpi_spk_write(const int8_t s[CYBERPI_AUDIO_BLOCK]);

/* alc: 音量の自動調整。音の大きさを比べるときは false にする */
extern bool	cyberpi_mic_start(bool alc);
extern void	cyberpi_mic_stop(void);
/* 左右のチャネルを BLOCK 個ずつ読む（使わないほうは NULL）。届くまで待つ */
extern bool	cyberpi_mic_read(int16_t *left, int16_t *right);
extern void	cyberpi_mic_flush(void);	/* たまっている分を捨てる */

#endif /* CYBERPI_AUDIO_H */
