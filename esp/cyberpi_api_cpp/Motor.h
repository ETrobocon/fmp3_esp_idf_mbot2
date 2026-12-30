/**
 * @file
 * \~english
 * @brief Encoder motors (wheels).
 * \~japanese
 * @brief エンコーダモータ（車輪）
 */
#ifndef CYBERPI_CPP_API_MOTOR_H_
#define CYBERPI_CPP_API_MOTOR_H_

#include <cstdint>
#include "Port.h"

namespace cyberpi_api {
/**
 * \~english
 * @brief Motor.
 *
 * With `Motor left(EPort::PORT_EM1, Motor::EDirection::COUNTERCLOCKWISE)` and `Motor right(EPort::PORT_EM2, Motor::EDirection::CLOCKWISE)`,
 * positive values move the robot forward.
 *
 * @warning Once started, a motor keeps turning until it is stopped, even if the program hangs or CyberPi is reset. The start-up of this API stops the motors.
 * \~japanese
 * @brief モータ
 *
 * `Motor left(EPort::PORT_EM1, Motor::EDirection::COUNTERCLOCKWISE)` と `Motor right(EPort::PORT_EM2, Motor::EDirection::CLOCKWISE)` で作れば，正の値で前進する。
 *
 * @warning 回し始めると，プログラムが固まっても CyberPi をリセットしても，止めるまで回り続ける。この API の起動処理では停止を送る。
 */
class Motor
{
public:
	/** \~english  @brief Positive direction, seen from the wheel side.
	 *  \~japanese @brief 車輪の側から見た，正の回転方向 */
	enum class EDirection {
		/** \~english  @brief Clockwise.
		 *  \~japanese @brief 時計回り */
		CLOCKWISE,
		/** \~english  @brief Counterclockwise.
		 *  \~japanese @brief 反時計回り */
		COUNTERCLOCKWISE
	};

	/**
	 * \~english
	 * @brief Constructor.
	 * @param[in] port        EPort::PORT_EM1 or EPort::PORT_EM2.
	 * @param[in] direction   Positive direction.
	 * @param[in] reset_count true: set the encoder to 0.
	 * \~japanese
	 * @brief コンストラクタ
	 * @param[in] port        EPort::PORT_EM1 か EPort::PORT_EM2
	 * @param[in] direction   正の回転方向
	 * @param[in] reset_count true: エンコーダを 0 にする
	 * \~
	 * @hwtested
	 */
	Motor(EPort port, EDirection direction = EDirection::CLOCKWISE, bool reset_count = true);

	/** \~english  @brief Set the encoder to 0.
	 *  \~japanese @brief エンコーダを 0 にする
	 *  \~ @hwtested */
	void resetCount() const;

	/**
	 * \~english
	 * @brief Get the angle of the encoder.
	 * @return Angle in degrees. If it cannot be read, the previous value.
	 * \~japanese
	 * @brief エンコーダの値を取得する
	 * @return 角度（度）。読めなければ前回の値
	 * \~
	 * @hwtested
	 */
	int32_t getCount() const;

	/**
	 * \~english
	 * @brief Get the speed.
	 * @return Speed in degrees/s. If it cannot be read, the previous value.
	 * \~japanese
	 * @brief 回転速度を取得する
	 * @return 回転速度（度/秒）。読めなければ前回の値
	 * \~
	 * @hwtested
	 */
	int32_t getSpeed() const;

	/**
	 * \~english
	 * @brief Turn at a constant speed until the next command.
	 * @param[in] speed Speed in degrees/s. Limited to ±1440 (240 rpm).
	 * \~japanese
	 * @brief 次の指令まで一定の速度で回す
	 * @param[in] speed 回転速度（度/秒）。±1440（240rpm）に制限する
	 * \~
	 * @hwtested
	 */
	void setSpeed(int speed) const;

	/**
	 * \~english
	 * @brief Get the power.
	 * @return Power, -100 to 100. If it cannot be read, the previous value.
	 * \~japanese
	 * @brief パワー値を取得する
	 * @return パワー値（-100〜100）。読めなければ前回の値
	 * \~
	 * @hwtested
	 */
	int32_t getPower() const;

	/**
	 * \~english
	 * @brief Turn with a constant power until the next command.
	 * @param[in] power Power, -100 to 100. Values out of range are limited.
	 * \~japanese
	 * @brief 次の指令まで一定のパワーで回す
	 * @param[in] power パワー値（-100〜100）。範囲外は制限する
	 * \~
	 * @hwtested
	 */
	void setPower(int power) const;

	/** \~english  @brief Cut the drive and let the motor stop.
	 *  \~japanese @brief 駆動をやめてモータを止める
	 *  \~ @hwtested */
	void stop() const;

	/** \~english  @brief Stop with power 0. With the wheels raised, there was no clear difference from stop().
	 *  \~japanese @brief パワー 0 で止める。 車輪を浮かせた試験では， stop() との差は見られなかった
	 *  \~ @hwtested */
	void brake() const;

	/** \~english  @brief Stop with speed 0 under speed control. Unlike SPIKE, returning to the original angle is not guaranteed.
	 *  \~japanese @brief 速度制御で速度 0 に保つ。SPIKE と違い，元の角度に戻ることは保証しない
	 *  \~ @hwtested */
	void hold() const;

	/**
	 * \~english
	 * @brief Check whether the motor is stalled.
	 *
	 * The Shield does not report this, so it is judged here: true if the speed is below 20 degrees/s although 200 ms or more have passed since the motor was started.
	 *
	 * @retval true  Stalled.
	 * @retval false Not stalled, stopped, or the speed cannot be read.
	 * \~japanese
	 * @brief ストールしているか調べる
	 *
	 * Shield からは分からないので，回し始めてから 200ms 以上たっても 20 度/秒に届かないことで判断する。
	 *
	 * @retval true  ストールしている。
	 * @retval false ストールしていないか，止めているか，速度を読めない。
	 * \~
	 * @hwlimited
	 * \~english  Only that it is false while turning normally and while stopped was confirmed.
	 * \~japanese 普通に回っているときと止まっているときに false になることだけを確かめた。
	 */
	bool isStalled() const;

	/**
	 * \~english
	 * @brief Limit the power given by setPower().
	 *
	 * It takes effect from the next setPower(). setSpeed() is not limited.
	 *
	 * @param[in] duty_limit Limit, 0 to 100.
	 * @return Previous limit, to be given to restoreDutyLimit().
	 * \~japanese
	 * @brief setPower() のパワーを制限する
	 *
	 * 次の setPower() から効く。 setSpeed() は制限しない。
	 *
	 * @param[in] duty_limit 制限（0〜100）
	 * @return それまでの制限。 restoreDutyLimit() に渡す
	 * \~
	 * @hwtested
	 */
	int32_t setDutyLimit(int duty_limit) const;

	/**
	 * \~english
	 * @brief Restore the limit.
	 * @param[in] old_value Value returned by setDutyLimit().
	 * \~japanese
	 * @brief 制限を元に戻す
	 * @param[in] old_value setDutyLimit() の戻り値
	 * \~
	 * @hosttested
	 */
	void restoreDutyLimit(int old_value) const;

	/**
	 * \~english
	 * @brief Check whether the object could be created.
	 * @retval true  The port has no motor, or the Shield was not found. The other methods do nothing.
	 * @retval false No error.
	 * \~japanese
	 * @brief インスタンスを正常に作れなかったか調べる
	 * @retval true  モータの無いポートか，Shield が見つからない。ほかのメソッドは何もしない。
	 * @retval false 正常である。
	 * \~
	 * @hwtested
	 */
	bool hasError() const { return mHasError; }

private:
	void run(int command, int power, int speed) const;

	int8_t	mIndex;			/* 0: EM1，1: EM2 */
	int8_t	mSign;			/* Shield の符号に直すときに掛ける */
	bool	mHasError;
}; // class Motor
}  // namespace cyberpi_api

#endif // !CYBERPI_CPP_API_MOTOR_H_
