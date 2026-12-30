/**
 * @file
 * \~english
 * @brief Motion sensor of CyberPi (3-axis acceleration and 3-axis angular velocity, I2C 0x69).
 * \~japanese
 * @brief CyberPi 内蔵のモーションセンサー（加速度 3 軸 + 角速度 3 軸，I2C 0x69）
 */
#ifndef CYBERPI_IMU_H
#define CYBERPI_IMU_H

#include <stdbool.h>
#include <stdint.h>

/**
 * \~english  @defgroup cyberpi_imu Motion sensor
 * \~japanese @defgroup cyberpi_imu モーションセンサー
 * \~
 * @ingroup cyberpi
 * \~english
 * Settings, axes and names of the angles follow the analysis of the official firmware (44.01.011). The directions were confirmed on a CyberPi mounted on an mBot2.
 *
 * With the screen facing up and the side of the ultrasonic sensor as the front, x is right, y is front and z is up (right-handed).
 * The acceleration shows the direction of gravity, so z is -1 g when the unit is level.
 * \~japanese
 * 設定・軸・角度の名前は純正ファームウェア（44.01.011）の解析結果に合わせ，向きは mBot2 に載せた実機で確かめた。
 *
 * 画面を上にして，超音波センサーのある側を前として，x=右，y=前，z=上（右手系）。
 * 加速度は重力の向きを表すので，水平に置くと z が -1g になる。
 * \~
 * @{
 */

/** \~english  @brief Acceleration and angular velocity taken at the same moment.
 *  \~japanese @brief 同じ時刻の加速度と角速度 */
typedef struct {
	/** \~english  @brief Acceleration of x, y and z in 1/1000 g. The range is ±4 g.
	 *  \~japanese @brief x，y，z の加速度（1/1000 g）。範囲は ±4g */
	int32_t	acc[3];
	/** \~english  @brief Angular velocity around x, y and z in 1/100 degree/s. Positive is the direction of a right-handed screw. The range is ±2000 degree/s.
	 *  \~japanese @brief x，y，z まわりの角速度（1/100 度/秒）。右ねじの向きが正。範囲は ±2000 度/秒 */
	int32_t	gyro[3];
} cyberpi_imu_t;

/**
 * \~english
 * @brief Find the sensor and set it up.
 *
 * Call cyberpi_board_init() first.
 *
 * @param[out] id Value of WHO_AM_I, or 0 if it could not be read. It was 0x0F on the unit tested.
 * @retval true  Success.
 * @retval false The sensor does not respond, the ID is unknown, or the settings could not be written.
 * \~japanese
 * @brief センサーを見つけて設定する
 *
 * 先に cyberpi_board_init() を済ませておく。
 *
 * @param[out] id WHO_AM_I の値。読めなければ 0。確かめた実機では 0x0F
 * @retval true  成功した。
 * @retval false 応答しないか，知らない ID か，設定を書けなかった。
 * \~
 * @hwtested
 */
extern bool	cyberpi_imu_init(uint8_t *id);

/**
 * \~english
 * @brief Read the acceleration and the angular velocity.
 *
 * @param[out] v Values read.
 * @retval true  Success.
 * @retval false The I2C transfer failed even after retries.
 * \~japanese
 * @brief 加速度と角速度を読む
 *
 * @param[out] v 読んだ値
 * @retval true  成功した。
 * @retval false 送り直しても I2C の転送に失敗した。
 * \~
 * @hwtested
 */
extern bool	cyberpi_imu_read(cyberpi_imu_t *v);

/**
 * \~english
 * @brief Calculate the tilt from the acceleration.
 *
 * The result is not correct while the unit is being moved.
 *
 * @param[in] v     Values from cyberpi_imu_read().
 * @param[out] roll  Roll in 1/10 degree, ±180 degrees. Positive when the left side is raised.
 * @param[out] pitch Pitch in 1/10 degree, ±90 degrees. Positive when the front is raised.
 * \~japanese
 * @brief 加速度から傾きを求める
 *
 * 動かしている間は正しくない。
 *
 * @param[in] v     cyberpi_imu_read() で読んだ値
 * @param[out] roll  左右の傾き（1/10 度，±180 度）。左側を上げると正
 * @param[out] pitch 前後の傾き（1/10 度，±90 度）。前を上げると正
 * \~
 * @hwtested
 */
extern void	cyberpi_imu_tilt(const cyberpi_imu_t *v, int32_t *roll, int32_t *pitch);

/**
 * \~english
 * @brief State for calculating the heading (yaw).
 *
 * The heading is the sum of the angular velocity around z. Counterclockwise seen from above is positive.
 * Keep the unit still and call cyberpi_yaw_zero() first, then keep calling cyberpi_yaw_update() at short intervals (about 10 ms).
 * The heading drifts slowly even when the unit is not moving.
 * \~japanese
 * @brief 向き（yaw）を求めるための状態
 *
 * z まわりの角速度を足し合わせた角度で，上から見て反時計回りが正。
 * はじめに静止させて cyberpi_yaw_zero() を呼び，あとは短い間隔（10ms 程度）で cyberpi_yaw_update() を呼び続ける。
 * 静止していても少しずつずれていく。
 */
typedef struct {
	/** \~english  @brief Angular velocity when the unit is still.
	 *  \~japanese @brief 静止しているときの角速度 */
	int32_t	zero[3];
	/** \~english  @brief true if `zero` has been measured.
	 *  \~japanese @brief `zero` を測れた */
	bool	zero_ok;
	/** \~english  @brief Previous angular velocity around z.
	 *  \~japanese @brief 前回の z まわりの角速度 */
	int32_t	last;
	/** \~english  @brief Heading in 1/100 degree x 10^6.
	 *  \~japanese @brief 向き（1/100 度 × 10^6） */
	int64_t	sum;
} cyberpi_yaw_t;

/**
 * \~english
 * @brief Initialize the state.
 *
 * @param[out] y State to initialize.
 * \~japanese
 * @brief 状態を初期化する
 *
 * @param[out] y 初期化する状態
 * \~
 * @hwtested
 */
extern void	cyberpi_yaw_init(cyberpi_yaw_t *y);

/**
 * \~english
 * @brief Measure the offset at rest and set the heading to 0.
 *
 * Reads the sensor for 0.5 seconds. Keep the unit still during that time.
 *
 * @param[in,out] y State of the heading.
 * @retval true  Success.
 * @retval false The unit was moving: the previous offset is kept and the heading becomes 0. Or the sensor could not be read: nothing is changed.
 * \~japanese
 * @brief 静止時のずれを測り，向きを 0 にする
 *
 * 0.5 秒間センサーを読む。その間は動かさないこと。
 *
 * @param[in,out] y 向きの状態
 * @retval true  成功した。
 * @retval false 動いていた（前のずれを残し，向きは 0 になる）か，センサーを読めなかった（何も変えない）。
 * \~
 * @hwtested
 */
extern bool	cyberpi_yaw_zero(cyberpi_yaw_t *y);

/**
 * \~english
 * @brief Add the angle turned since the previous call.
 *
 * @param[in,out] y     State of the heading.
 * @param[in,out] v     Values from cyberpi_imu_read(). The offset at rest is subtracted from the angular velocity.
 * @param[in] dt_us Time since the previous call (us).
 * \~japanese
 * @brief 前回から回った角度を足す
 *
 * @param[in,out] y     向きの状態
 * @param[in,out] v     cyberpi_imu_read() で読んだ値。角速度から静止時のずれを引く
 * @param[in] dt_us 前回からの時間（us）
 * \~
 * @hwtested
 */
extern void	cyberpi_yaw_update(cyberpi_yaw_t *y, cyberpi_imu_t *v, uint32_t dt_us);

/**
 * \~english
 * @brief Get the heading.
 *
 * @param[in] y State of the heading.
 * @return Heading in 1/10 degree. It is not wrapped at 360 degrees.
 * \~japanese
 * @brief 向きを得る
 *
 * @param[in] y 向きの状態
 * @return 向き（1/10 度）。360 度を超えても 0 に戻さない
 * \~
 * @hwtested
 */
extern int32_t	cyberpi_yaw_ddeg(const cyberpi_yaw_t *y);

/** @} */

#endif /* CYBERPI_IMU_H */
