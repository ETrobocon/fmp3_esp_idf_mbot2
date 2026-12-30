/**
 * @file
 * \~english
 * @brief Speaker of CyberPi.
 * \~japanese
 * @brief CyberPi のスピーカー
 */
#ifndef CYBERPI_CPP_API_SPEAKER_H_
#define CYBERPI_CPP_API_SPEAKER_H_

#include <cstdint>

/** \~english  @brief Duration for cyberpi_api::Speaker::playTone() that means "until stopped".
 *  \~japanese @brief cyberpi_api::Speaker::playTone() の時間に指定すると，止めるまで鳴らす */
#define SOUND_MANUAL_STOP (-1)

namespace cyberpi_api {
/** \~english  @brief Speaker.
 *  \~japanese @brief スピーカー */
class Speaker
{
public:
	/** \~english  @brief Constructor.
	 *  \~japanese @brief コンストラクタ */
	Speaker(void) = default;

	/**
	 * \~english
	 * @brief Set the volume.
	 * @param[in] volume 0 to 100. The initial value is 50 (0 for SPIKE).
	 * \~japanese
	 * @brief 音量を調整する
	 * @param[in] volume 音量（0〜100）。はじめは 50（SPIKE では 0）
	 * \~
	 * @hwlimited
	 * \~english  Only the sound at 50 was confirmed. The loudness was not compared.
	 * \~japanese 50 で鳴ることだけを確かめた。音量の違いは比べていない。
	 */
	void setVolume(uint8_t volume) const;

	/**
	 * \~english
	 * @brief Play a tone.
	 *
	 * With a duration, it returns when the time has passed. With #SOUND_MANUAL_STOP it returns at once and the tone goes on until stop().
	 *
	 * @param[in] frequency Frequency in Hz. Limited to 64 to 7000.
	 * @param[in] duration  Time in ms, or #SOUND_MANUAL_STOP.
	 * \~japanese
	 * @brief 指定した周波数の音を鳴らす
	 *
	 * 時間を指定すると，その時間がたってから戻る。 #SOUND_MANUAL_STOP なら直ちに戻り， stop() まで鳴り続ける。
	 *
	 * @param[in] frequency 周波数（Hz）。64〜7000 に制限する
	 * @param[in] duration  時間（ms）か #SOUND_MANUAL_STOP
	 * \~
	 * @hwtested
	 */
	void playTone(uint16_t frequency, int32_t duration) const;

	/** \~english  @brief Stop the tone. The sound already sent (up to 0.07 seconds) is still played.
	 *  \~japanese @brief 音を止める。すでに送った分（最長 0.07 秒）は鳴る
	 *  \~
	 *  @hwtested
	 */
	void stop() const;

	/**
	 * \~english
	 * @brief Check whether the object could be created.
	 * @retval true  The main unit could not be initialized (SPIKE always returns false).
	 * @retval false No error.
	 * \~japanese
	 * @brief インスタンスを正常に作れなかったか調べる
	 * @retval true  本体を初期化できなかった（SPIKE ではいつも false）。
	 * @retval false 正常である。
	 * \~
	 * @hwtested
	 */
	bool hasError() const;
}; // class Speaker
}  // namespace cyberpi_api

#endif // !CYBERPI_CPP_API_SPEAKER_H_
