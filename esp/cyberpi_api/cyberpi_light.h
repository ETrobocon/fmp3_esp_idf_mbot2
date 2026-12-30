/**
 * @file
 * \~english
 * @brief Light sensor of CyberPi (analog output, GPIO33 = channel 5 of ADC1).
 *
 * ADC1 is started one conversion at a time from the RTC controller. Neither interrupts nor DMA are used.
 * Wi-Fi uses ADC2, so there is no conflict over ADC1.
 * \~japanese
 * @brief CyberPi 内蔵の光センサー（アナログ出力，GPIO33 = ADC1 の 5 番）
 *
 * ADC1 を RTC の制御器から 1 回ずつ動かす。割込みも DMA も使わない。
 * Wi-Fi が使うのは ADC2 なので，ADC1 は取り合いにならない。
 */
#ifndef CYBERPI_LIGHT_H
#define CYBERPI_LIGHT_H

#include <stdbool.h>
#include <stdint.h>

/**
 * \~english  @defgroup cyberpi_light Light sensor
 * \~japanese @defgroup cyberpi_light 光センサー
 * \~
 * @ingroup cyberpi
 * \~
 * @{
 */

/** \~english  @brief Largest value of cyberpi_light_read().
 *  \~japanese @brief cyberpi_light_read() の最大値 */
#define CYBERPI_LIGHT_MAX	4095

/**
 * \~english
 * @brief Prepare the pin and the ADC.
 * \~japanese
 * @brief ピンと ADC を使えるようにする
 * \~
 * @hwtested
 */
extern void	cyberpi_light_init(void);

/**
 * \~english
 * @brief Read the brightness.
 *
 * The value is the average of 16 conversions. It is not converted to illuminance.
 * On the unit tested it was 0 when covered by a hand, 20 to 65 in room light, and 4094 under a smartphone light.
 *
 * @param[out] val Brightness, 0 to #CYBERPI_LIGHT_MAX. Brighter is larger.
 * @retval true  Success.
 * @retval false The conversion did not finish. @p val is left unchanged.
 * \~japanese
 * @brief 明るさを読む
 *
 * 16 回の変換の平均で，照度には直していない。
 * 実機では手で覆うと 0，部屋の明かりで 20〜65，スマートフォンのライトで 4094 だった。
 *
 * @param[out] val 明るさ（0〜 #CYBERPI_LIGHT_MAX ）。明るいほど大きい
 * @retval true  成功した。
 * @retval false 変換が終わらなかった。@p val は書き換えない。
 * \~
 * @hwtested
 */
extern bool	cyberpi_light_read(int32_t *val);

/** @} */

#endif /* CYBERPI_LIGHT_H */
