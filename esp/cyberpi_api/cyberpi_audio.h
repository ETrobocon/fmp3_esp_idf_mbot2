/**
 * @file
 * \~english
 * @brief Speaker and microphone of CyberPi (16 kHz, mono, polling without interrupts).
 *
 * - Speaker: DAC of the ESP32 (GPIO25, 8 bits) to the amplifier, sent by DMA of I2S0
 * - Microphone: ES8218E (I2C 0x10) to I2S1 (BCK=13, WS=14, data=35, MCLK=0)
 * \~japanese
 * @brief CyberPi のスピーカーとマイク（16kHz・モノラル。割込みを使わずポーリングで動く）
 *
 * - スピーカー: ESP32 内蔵 DAC（GPIO25，8 ビット）→ アンプ。I2S0 の DMA で送る
 * - マイク: ES8218E（I2C 0x10）→ I2S1（BCK=13，WS=14，データ=35，MCLK=0）
 */
#ifndef CYBERPI_AUDIO_H
#define CYBERPI_AUDIO_H

#include <stdbool.h>
#include <stdint.h>

/**
 * \~english  @defgroup cyberpi_audio Speaker and microphone
 * \~japanese @defgroup cyberpi_audio スピーカーとマイク
 * \~
 * @ingroup cyberpi
 * \~english
 * Call cyberpi_board_init() first. No function does any locking: call them from the same single task as cyberpi_port.h.
 * \~japanese
 * 先に cyberpi_board_init() を済ませておく。どの関数も排他をしない。cyberpi_port.h と同じ 1 つのタスクから呼ぶこと。
 * \~
 * @{
 */

/** \~english  @brief Sampling rate (Hz).
 *  \~japanese @brief 標本化周波数（Hz） */
#define CYBERPI_AUDIO_RATE	16000U
/** \~english  @brief Number of samples read or written at a time (8 ms).
 *  \~japanese @brief 1 回に読み書きする標本の数（8ms） */
#define CYBERPI_AUDIO_BLOCK	128

/**
 * \~english
 * @brief Start the speaker and turn on the amplifier.
 *
 * @retval true  Success.
 * @retval false The amplifier could not be turned on (I2C failure).
 * \~japanese
 * @brief スピーカーを動かし，アンプを入れる
 *
 * @retval true  成功した。
 * @retval false アンプを入れられなかった（I2C の失敗）。
 * \~
 * @hwtested
 */
extern bool	cyberpi_spk_start(void);

/**
 * \~english
 * @brief Stop the speaker and turn off the amplifier.
 *
 * Returns after the sound already written has been played.
 * \~japanese
 * @brief スピーカーを止め，アンプを切る
 *
 * 書いた音が出終わるまで待ってから止める。
 * \~
 * @hwtested
 */
extern void	cyberpi_spk_stop(void);

/**
 * \~english
 * @brief Write one block of sound.
 *
 * Waits while the buffer (8 blocks, 64 ms) is full. If the next block is late, the old sound is repeated.
 *
 * @param[in] s #CYBERPI_AUDIO_BLOCK samples, -127 to 127.
 * @retval true  Success.
 * @retval false No space became available within 100 ms (for example, the speaker has not been started).
 * \~japanese
 * @brief 1 ブロック分の音を送る
 *
 * 領域（8 ブロック，64ms 分）に空きがなければ待つ。間に合わないと前の音を繰り返す。
 *
 * @param[in] s #CYBERPI_AUDIO_BLOCK 個の標本（±127）
 * @retval true  成功した。
 * @retval false 100ms 待っても空かなかった（スピーカーを動かしていない場合など）。
 * \~
 * @hwtested
 */
extern bool	cyberpi_spk_write(const int8_t s[CYBERPI_AUDIO_BLOCK]);

/**
 * \~english
 * @brief Start the microphone.
 *
 * @param[in] alc true: adjust the level automatically. Use false when comparing loudness.
 * @retval true  Success.
 * @retval false The microphone converter (ES8218E) does not respond.
 * \~japanese
 * @brief マイクを動かす
 *
 * @param[in] alc true: 音量を自動で調整する。音の大きさを比べるときは false にする
 * @retval true  成功した。
 * @retval false マイクの変換器（ES8218E）が応答しない。
 * \~
 * @hwtested
 */
extern bool	cyberpi_mic_start(bool alc);

/**
 * \~english
 * @brief Stop the microphone.
 * \~japanese
 * @brief マイクを止める
 * \~
 * @hwtested
 */
extern void	cyberpi_mic_stop(void);

/**
 * \~english
 * @brief Read one block of sound.
 *
 * Waits until the data arrives. On CyberPi both channels have the same value.
 *
 * @param[out] left  Left channel, #CYBERPI_AUDIO_BLOCK samples. NULL if not needed.
 * @param[out] right Right channel, #CYBERPI_AUDIO_BLOCK samples. NULL if not needed.
 * @retval true  Success.
 * @retval false No data arrived within 100 ms.
 * \~japanese
 * @brief 1 ブロック分の音を読む
 *
 * 届くまで待つ。CyberPi では左右に同じ値が入る。
 *
 * @param[out] left  左チャネル（ #CYBERPI_AUDIO_BLOCK 個）。使わなければ NULL
 * @param[out] right 右チャネル（ #CYBERPI_AUDIO_BLOCK 個）。使わなければ NULL
 * @retval true  成功した。
 * @retval false 100ms 待っても届かなかった。
 * \~
 * @hwtested
 */
extern bool	cyberpi_mic_read(int16_t *left, int16_t *right);

/**
 * \~english
 * @brief Discard the sound received so far.
 * \~japanese
 * @brief たまっている音を捨てる
 * \~
 * @hwtested
 */
extern void	cyberpi_mic_flush(void);

/** @} */

#endif /* CYBERPI_AUDIO_H */
