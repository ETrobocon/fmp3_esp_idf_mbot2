/**
 * @file
 * \~english
 * @brief Servos (not in the SPIKE API).
 * \~japanese
 * @brief サーボ（SPIKE の API には無い）
 */
#ifndef CYBERPI_CPP_API_SERVO_H_
#define CYBERPI_CPP_API_SERVO_H_

#include <cstdint>
#include "Port.h"

namespace cyberpi_api {
/**
 * \~english
 * @brief Servo connected to S1 to S4 of the Shield (not in the SPIKE API).
 *
 * A servo moves to the commanded angle at its full speed and keeps holding it until release() is called.
 * To move it slowly, call addAngle() with a small value repeatedly.
 * @code{.cpp}
 * Servo arm(EPort::PORT_S4, 80, 150);    // This arm can move only from 80 to 150 degrees
 *
 * arm.setAngle(100);
 * @endcode
 *
 * @warning Give the range in which the mechanism can move to the constructor. If a servo is forced against its limit, it gets hot and may break.
 * \~japanese
 * @brief Shield の S1〜S4 につないだサーボ（SPIKE の API には無い）
 *
 * 指令した角度へサーボの全速で動き， release() を呼ぶまで力を入れ続ける。
 * ゆっくり動かすには，小さい値で addAngle() を繰り返し呼ぶ。
 * @code{.cpp}
 * Servo arm(EPort::PORT_S4, 80, 150);    // このアームは 80〜150 度だけ動ける
 *
 * arm.setAngle(100);
 * @endcode
 *
 * @warning 機構が動ける範囲をコンストラクタに渡すこと。動けないところへ力を入れ続けると，発熱して壊れる恐れがある。
 */
class Servo
{
public:
	/**
	 * \~english
	 * @brief Constructor. The servo does not move.
	 * @param[in] port      EPort::PORT_S1 to EPort::PORT_S4.
	 * @param[in] min_angle Smallest angle that may be commanded, 0 to 180 degrees.
	 * @param[in] max_angle Largest angle that may be commanded, @p min_angle to 180 degrees.
	 * \~japanese
	 * @brief コンストラクタ。サーボは動かない
	 * @param[in] port      EPort::PORT_S1 〜 EPort::PORT_S4
	 * @param[in] min_angle 指令してよい角度の最小（0〜180 度）
	 * @param[in] max_angle 指令してよい角度の最大（@p min_angle 〜180 度）
	 * \~
	 * @hwlimited
	 * \~english  Confirmed with the servos on S3 and S4.
	 * \~japanese S3 と S4 のサーボで確かめた。
	 */
	Servo(EPort port, int min_angle = 0, int max_angle = 180);

	/**
	 * \~english
	 * @brief Move to an angle. It returns without waiting for the movement.
	 * @param[in] angle Angle in degrees. Limited to the range given to the constructor.
	 * \~japanese
	 * @brief 指定した角度へ動かす。動き終わるのを待たずに戻る
	 * @param[in] angle 角度（度）。コンストラクタで指定した範囲に制限する
	 * \~
	 * @hwlimited
	 * \~english  Confirmed with the servos on S3 and S4.
	 * \~japanese S3 と S4 のサーボで確かめた。
	 */
	void setAngle(int angle) const;

	/**
	 * \~english
	 * @brief Move from the commanded angle by a difference. It returns without waiting for the movement.
	 *
	 * If nothing has been commanded since the Shield was turned on, the commanded angle is regarded as 0. Call setAngle() first.
	 *
	 * @param[in] diff Difference in degrees. The result is limited to the range given to the constructor.
	 * \~japanese
	 * @brief 指令した角度から増減する。動き終わるのを待たずに戻る
	 *
	 * Shield の電源を入れてから一度も指令していなければ，指令した角度は 0 と見なされる。先に setAngle() を呼ぶこと。
	 *
	 * @param[in] diff 増減（度）。結果はコンストラクタで指定した範囲に制限する
	 * \~
	 * @hwlimited
	 * \~english  Confirmed with the servos on S3 and S4.
	 * \~japanese S3 と S4 のサーボで確かめた。
	 */
	void addAngle(int diff) const;

	/**
	 * \~english
	 * @brief Get the commanded angle.
	 * @return Last commanded angle in degrees, not the actual one. It is 0 if nothing has been commanded since the Shield was turned on. If it cannot be read, the previous value.
	 * \~japanese
	 * @brief 指令した角度を取得する
	 * @return 最後に指令した角度（度）。実際の角度ではない。Shield の電源を入れてから指令していなければ 0。読めなければ前回の値
	 * \~
	 * @hwtested
	 */
	int32_t getAngle() const;

	/** \~english  @brief Release the servo so that it can be turned by hand. getAngle() does not change.
	 *  \~japanese @brief 力を抜いて，手で動かせるようにする。 getAngle() の値は変わらない
	 *  \~
	 *  @hwlimited
	 *  \~english  Confirmed with the servos on S3 and S4.
	 *  \~japanese S3 と S4 のサーボで確かめた。
	 */
	void release() const;

	/**
	 * \~english
	 * @brief Check whether the object could be created. Whether a servo is connected cannot be known.
	 * @retval true  The port is not for servos, or the Shield was not found. The other methods do nothing.
	 * @retval false No error.
	 * \~japanese
	 * @brief インスタンスを正常に作れなかったか調べる。サーボがつながっているかは分からない
	 * @retval true  サーボのポートでないか，Shield が見つからない。ほかのメソッドは何もしない。
	 * @retval false 正常である。
	 * \~
	 * @hwtested
	 */
	bool hasError() const { return mHasError; }

private:
	uint8_t	mNumber;		/* 1〜4（S1〜S4） */
	uint8_t	mMin, mMax;
	bool	mHasError;
}; // class Servo
}  // namespace cyberpi_api

#endif // !CYBERPI_CPP_API_SERVO_H_
