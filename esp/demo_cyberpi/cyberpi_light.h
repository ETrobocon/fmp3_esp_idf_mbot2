/*
 *  CyberPi 内蔵の光センサー（アナログ出力，GPIO33 = ADC1 の 5 番）
 *
 *  ADC1 を RTC の制御器から 1 回ずつ動かす。割込みも DMA も使わない。
 *  Wi-Fi が使うのは ADC2 なので，ADC1 は取り合いにならない。
 *  排他はしない。呼ぶタスクは 1 つだけにすること。
 */
#ifndef CYBERPI_LIGHT_H
#define CYBERPI_LIGHT_H

#include <stdbool.h>
#include <stdint.h>

#define CYBERPI_LIGHT_MAX	4095

extern void	cyberpi_light_init(void);
/*
 *  明るさ（0〜CYBERPI_LIGHT_MAX。明るいほど大きい。照度には直していない）。実機では手で覆うと 0，
 *  部屋の明かりで 20〜65，スマートフォンのライトで 4094 だった。変換が終わらなければ false
 */
extern bool	cyberpi_light_read(int32_t *val);

#endif /* CYBERPI_LIGHT_H */
