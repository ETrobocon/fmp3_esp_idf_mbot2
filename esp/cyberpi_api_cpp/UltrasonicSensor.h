/**
 * @file
 * \~english
 * @brief Ultrasonic sensor.
 * \~japanese
 * @brief 超音波センサ
 */
#ifndef CYBERPI_CPP_API_ULTRASONIC_SENSOR_H_
#define CYBERPI_CPP_API_ULTRASONIC_SENSOR_H_

#include <cstdint>
#include "Port.h"

namespace cyberpi_api {
/** \~english  @brief Ultrasonic sensor.
 *  \~japanese @brief 超音波センサ */
class UltrasonicSensor
{
public:
	/**
	 * \~english
	 * @brief Constructor.
	 * @param[in] port EPort::PORT_MBUILD2.
	 * \~japanese
	 * @brief コンストラクタ
	 * @param[in] port EPort::PORT_MBUILD2
	 * \~
	 * @hwtested
	 */
	UltrasonicSensor(EPort port);

	/**
	 * \~english
	 * @brief Measure the distance.
	 * @return Distance in mm. -1 if nothing is found within 3 m or the sensor cannot be read.
	 * \~japanese
	 * @brief 距離を測定する
	 * @return 距離（mm）。3m 以内に物が無いか，読めなければ -1
	 * \~
	 * @hwtested
	 */
	int32_t getDistance() const;

	/**
	 * \~english
	 * @brief Detect ultrasonic waves of other sensors (not supported).
	 * @return Always false.
	 * \~japanese
	 * @brief ほかのセンサーの超音波を検出する（使えない）
	 * @return いつも false
	 */
	bool isPresence() const { return false; }

	/**
	 * \~english
	 * @brief Set the brightness of the lights.
	 *
	 * The mBot2 sensor has eight LEDs, so each value is used for two of them in order. Values out of range are limited.
	 *
	 * @param[in] bv1 LEDs 1 and 2, 0 to 100.
	 * @param[in] bv2 LEDs 3 and 4, 0 to 100.
	 * @param[in] bv3 LEDs 5 and 6, 0 to 100.
	 * @param[in] bv4 LEDs 7 and 8, 0 to 100.
	 * \~japanese
	 * @brief ライトの明るさを設定する
	 *
	 * mBot2 のセンサーの LED は 8 個なので，1 つの値を順に 2 個ずつに使う。範囲外の値は制限する。
	 *
	 * @param[in] bv1 LED 1・2（0〜100）
	 * @param[in] bv2 LED 3・4（0〜100）
	 * @param[in] bv3 LED 5・6（0〜100）
	 * @param[in] bv4 LED 7・8（0〜100）
	 * \~
	 * @hwlimited
	 * \~english  Only that the values read back changed was confirmed. The positions of the LEDs are unknown.
	 * \~japanese 読み出した値が変わったことだけを確かめた。LED の位置との対応は分からない。
	 */
	void setLight(int32_t bv1, int32_t bv2, int32_t bv3, int32_t bv4) const;

	/** \~english  @brief Turn on the lights (all 100).
	 *  \~japanese @brief ライトを点灯する（全部 100） */
	void lightOn() const { setLight(100, 100, 100, 100); }

	/** \~english  @brief Turn off the lights (all 0).
	 *  \~japanese @brief ライトを消灯する（全部 0） */
	void lightOff() const { setLight(0, 0, 0, 0); }

	/**
	 * \~english
	 * @brief Check whether the object could be created.
	 * @retval true  The port is not EPort::PORT_MBUILD2, or the sensor was not found.
	 * @retval false No error.
	 * \~japanese
	 * @brief インスタンスを正常に作れなかったか調べる
	 * @retval true  ポートが EPort::PORT_MBUILD2 でないか，センサーが見つからない。
	 * @retval false 正常である。
	 * \~
	 * @hwtested
	 */
	bool hasError() const { return mHasError; }

private:
	bool	mHasError;
}; // class UltrasonicSensor
}  // namespace cyberpi_api

#endif // !CYBERPI_CPP_API_ULTRASONIC_SENSOR_H_
