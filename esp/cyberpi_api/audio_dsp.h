/**
 * @file
 * \~english
 * @brief Sound generation and analysis (integer arithmetic only, independent of the hardware).
 * \~japanese
 * @brief 音の生成と分析（整数演算だけ。ハードウェアに依存しない）
 */
#ifndef AUDIO_DSP_H
#define AUDIO_DSP_H

#include <stdint.h>

/**
 * \~english  @defgroup audio_dsp Sound generation and analysis
 * \~japanese @defgroup audio_dsp 音の生成と分析
 * \~
 * @ingroup cyberpi
 * \~english
 * To generate a tone, add audio_step() to a 32-bit phase for every sample and pass its upper 16 bits to audio_sin().
 * @code
 * uint32_t phase = 0U, step = audio_step(1000U, CYBERPI_AUDIO_RATE);
 * int8_t   s[CYBERPI_AUDIO_BLOCK];
 *
 * for (int i = 0; i < CYBERPI_AUDIO_BLOCK; i++) {
 * s[i] = (int8_t) (audio_sin((uint16_t) (phase >> 16)) * 40 / 32767);
 * phase += step;
 * }
 * @endcode
 * \~japanese
 * 音を作るには，1 標本ごとに audio_step() の値を 32 ビットの位相に足し，その上位 16 ビットを audio_sin() に渡す。
 * @code
 * uint32_t phase = 0U, step = audio_step(1000U, CYBERPI_AUDIO_RATE);
 * int8_t   s[CYBERPI_AUDIO_BLOCK];
 *
 * for (int i = 0; i < CYBERPI_AUDIO_BLOCK; i++) {
 * s[i] = (int8_t) (audio_sin((uint16_t) (phase >> 16)) * 40 / 32767);
 * phase += step;
 * }
 * @endcode
 * \~
 * @{
 */

/**
 * \~english
 * @brief Sine.
 *
 * @param[in] phase Phase. One turn is 65536.
 * @return Value of the sine, -32767 to 32767.
 * \~japanese
 * @brief 正弦
 *
 * @param[in] phase 位相。1 周が 65536
 * @return 正弦の値（±32767）
 * \~
 * @hwtested
 */
extern int32_t	audio_sin(uint16_t phase);

/**
 * \~english
 * @brief Get the phase step for one sample.
 *
 * @param[in] hz   Frequency (Hz).
 * @param[in] rate Sampling rate (Hz), for example #CYBERPI_AUDIO_RATE.
 * @return Value to add to a 32-bit phase. The upper 16 bits of the sum are the phase for audio_sin().
 * \~japanese
 * @brief 1 標本ごとの位相の進みを求める
 *
 * @param[in] hz   周波数（Hz）
 * @param[in] rate 標本化周波数（Hz）。 #CYBERPI_AUDIO_RATE など
 * @return 32 ビットの位相に足す値。足した結果の上位 16 ビットが audio_sin() に渡す位相になる
 * \~
 * @hwtested
 */
extern uint32_t	audio_step(uint32_t hz, uint32_t rate);

/**
 * \~english
 * @brief Get the RMS value after subtracting the average.
 *
 * @param[in] s Samples.
 * @param[in] n Number of samples (1 or more).
 * @return RMS value in the unit of the samples.
 * \~japanese
 * @brief 平均を引いた実効値を求める
 *
 * @param[in] s 標本
 * @param[in] n 標本の数（1 以上）
 * @return 実効値（標本と同じ単位）
 * \~
 * @hwtested
 */
extern int32_t	audio_rms(const int16_t *s, int n);

/**
 * \~english
 * @brief Get the largest distance from the average.
 *
 * @param[in] s Samples.
 * @param[in] n Number of samples (1 or more).
 * @return Largest absolute distance in the unit of the samples.
 * \~japanese
 * @brief 平均からの最大のずれを求める
 *
 * @param[in] s 標本
 * @param[in] n 標本の数（1 以上）
 * @return ずれの絶対値の最大（標本と同じ単位）
 * \~
 * @hwtested
 */
extern int32_t	audio_peak(const int16_t *s, int n);

/**
 * \~english
 * @brief Get the amplitude of one frequency component.
 *
 * Choose the length so that `hz * n / rate` is an integer.
 *
 * @param[in] s    Samples.
 * @param[in] n    Number of samples (1 or more).
 * @param[in] hz   Frequency (Hz).
 * @param[in] rate Sampling rate (Hz), for example #CYBERPI_AUDIO_RATE.
 * @return Amplitude in the unit of the samples.
 * \~japanese
 * @brief 1 つの周波数の成分の振幅を求める
 *
 * `hz * n / rate` が整数になる長さで使う。
 *
 * @param[in] s    標本
 * @param[in] n    標本の数（1 以上）
 * @param[in] hz   周波数（Hz）
 * @param[in] rate 標本化周波数（Hz）。 #CYBERPI_AUDIO_RATE など
 * @return 振幅（標本と同じ単位）
 * \~
 * @hwtested
 */
extern int32_t	audio_tone_level(const int16_t *s, int n, uint32_t hz, uint32_t rate);

/** @} */

#endif /* AUDIO_DSP_H */
