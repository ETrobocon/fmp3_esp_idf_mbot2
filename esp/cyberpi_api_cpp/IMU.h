/**
 * @file
 * \~english
 * @brief Motion sensor of CyberPi.
 * \~japanese
 * @brief CyberPi のモーションセンサー
 */
#ifndef CYBERPI_CPP_API_IMU_H_
#define CYBERPI_CPP_API_IMU_H_

namespace cyberpi_api {
/**
 * \~english
 * @brief IMU.
 *
 * With CyberPi lying flat on mBot2, x is front (the side of the ultrasonic sensor), y is left and z is up.
 * The first object starts a task that reads the sensor every 10 ms. Keep the robot still for about 1 second until isReady() becomes true.
 *
 * @note These methods use floating point. Create the tasks that call them with the TA_FPU attribute.
 * \~japanese
 * @brief IMU
 *
 * CyberPi を mBot2 に水平に載せた状態で，x が前（超音波センサーのある側），y が左，z が上である。
 * 最初のオブジェクトを作ると，10ms ごとにセンサーを読むタスクが動き出す。 isReady() が true になるまで 1 秒ほど動かさないこと。
 *
 * @note 浮動小数点を使うので，呼び出すタスクには TA_FPU 属性を付けること。
 */
class IMU
{
public:
	/** \~english  @brief Acceleration in mm/s^2. At rest, the axis pointing up is about +9800.
	 *  \~japanese @brief 加速度（mm/s^2）。静止していれば，上を向いた軸が約 +9800 になる */
	struct Acceleration {
		/** \~english  @brief x axis (front).
		 *  \~japanese @brief x 軸（前） */
		float x;
		/** \~english  @brief y axis (left).
		 *  \~japanese @brief y 軸（左） */
		float y;
		/** \~english  @brief z axis (up).
		 *  \~japanese @brief z 軸（上） */
		float z;
	};

	/** \~english  @brief Angular velocity in degrees/s. Positive is the direction of a right-handed screw.
	 *  \~japanese @brief 角速度（度/秒）。右ねじの向きが正 */
	struct AngularVelocity {
		/** \~english  @brief Around the x axis.
		 *  \~japanese @brief x 軸まわり */
		float x;
		/** \~english  @brief Around the y axis.
		 *  \~japanese @brief y 軸まわり */
		float y;
		/** \~english  @brief Around the z axis.
		 *  \~japanese @brief z 軸まわり */
		float z;
	};

	/** \~english  @brief Constructor.
	 *  \~japanese @brief コンストラクタ
	 *  \~ @hwtested */
	IMU(void);

	/**
	 * \~english
	 * @brief Get the acceleration.
	 * @param[out] accel Acceleration.
	 * \~japanese
	 * @brief 加速度を取得する
	 * @param[out] accel 加速度
	 * \~
	 * @hwtested
	 */
	void getAcceleration(Acceleration &accel);

	/**
	 * \~english
	 * @brief Get the angular velocity. The offset at rest is removed.
	 * @param[out] ang Angular velocity.
	 * \~japanese
	 * @brief 角速度を取得する。静止時のずれは引いてある
	 * @param[out] ang 角速度
	 * \~
	 * @hwtested
	 */
	void getAngularVelocity(AngularVelocity &ang);

	/**
	 * \~english
	 * @brief Get the temperature (not supported).
	 * @return Always 0, which is also what the current SPIKE API returns.
	 * \~japanese
	 * @brief 温度を取得する（使えない）
	 * @return いつも 0。今の SPIKE の API も 0 を返す
	 */
	float getTemperature() const { return 0.0f; }

	/**
	 * \~english
	 * @brief Check whether the offset at rest has been measured.
	 * @retval true  Measured. The heading is reliable.
	 * @retval false Not measured yet.
	 * \~japanese
	 * @brief 静止時のずれを測り終えたか調べる
	 * @retval true  測り終えた。方位角を使ってよい。
	 * @retval false まだ測っていない。
	 * \~
	 * @hwtested
	 */
	bool isReady() const;

	/**
	 * \~english
	 * @brief Check whether the robot is still.
	 * @retval true  It has been still for 0.5 seconds or more.
	 * @retval false It is moving.
	 * \~japanese
	 * @brief 静止しているか調べる
	 * @retval true  0.5 秒以上静止している。
	 * @retval false 動いている。
	 * \~
	 * @hwtested
	 */
	bool isStationary() const;

	/**
	 * \~english
	 * @brief Set the tilt at which CyberPi is mounted.
	 *
	 * The acceleration, the angular velocity and the heading are converted to those of a level robot, and the heading becomes 0.
	 *
	 * @param[in] angle Tilt around the y axis in degrees. The sign is the same as that of the SPIKE API: x' = x cos + z sin, z' = -x sin + z cos.
	 * \~japanese
	 * @brief CyberPi を取り付けた傾きを設定する
	 *
	 * 加速度・角速度・方位角を，水平な車体での値に直す。方位角は 0 になる。
	 *
	 * @param[in] angle y 軸まわりの傾き（度）。符号は SPIKE の API と同じで，x' = x cos + z sin，z' = -x sin + z cos とする
	 * \~
	 * @hwtested
	 */
	void setTilt(float angle);

	/**
	 * \~english
	 * @brief Get the heading.
	 * @return Heading in degrees. Clockwise seen from above is positive. It is not wrapped at 360 degrees.
	 * \~japanese
	 * @brief 方位角を取得する
	 * @return 方位角（度）。上から見て時計回りが正。360 度を超えても 0 に戻さない
	 * \~
	 * @hwtested
	 */
	float getHeading() const;

	/** \~english  @brief Set the heading to 0.
	 *  \~japanese @brief 方位角を 0 にする
	 *  \~
	 *  @hwtested
	 */
	void resetHeading();

	/**
	 * \~english
	 * @brief Check whether the object could be created.
	 * @retval true  The sensor could not be initialized (SPIKE always returns false).
	 * @retval false No error.
	 * \~japanese
	 * @brief インスタンスを正常に作れなかったか調べる
	 * @retval true  センサーを初期化できなかった（SPIKE ではいつも false）。
	 * @retval false 正常である。
	 * \~
	 * @hwtested
	 */
	bool hasError() const;
}; // class IMU
}  // namespace cyberpi_api

#endif // !CYBERPI_CPP_API_IMU_H_
