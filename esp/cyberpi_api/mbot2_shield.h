/**
 * @file
 * \~english
 * @brief mBot2 Shield: wheels, encoder motors, DC motors, servos, LED strips, multifunction ports and power.
 * \~japanese
 * @brief mBot2 Shield（車輪，エンコーダモータ，DC モータ，サーボ，LED テープ，多機能ポート，電源）
 */
#ifndef MBOT2_SHIELD_H
#define MBOT2_SHIELD_H

#include "mbot2_dev.h"

/**
 * \~english  @defgroup mbot2_shield mBot2 Shield
 * \~japanese @defgroup mbot2_shield mBot2 Shield
 * \~
 * @ingroup mbot2
 * \~english
 * All numbers start from 1. 0, which means "all" for the Shield, is not accepted, except as an LED number.
 * Arguments out of range are not clipped: nothing is sent and false is returned.
 *
 * @warning Commands without a time, such as mbot2_motor_speed(), mbot2_motor_power() and mbot2_dc_power(), keep the motor turning until it is stopped. The Shield keeps turning it even if CyberPi stops or restarts. The caller must call mbot2_motor_stop() or mbot2_dc_stop().
 * \~japanese
 * 番号はすべて 1 始まり。装置側で「すべて」を表す 0 は受けない（LED の番号だけは 0 を使える）。
 * 範囲外の引数は切り詰めず，何も送らずに false を返す。
 *
 * @warning 時間を指定しない命令（ mbot2_motor_speed(), mbot2_motor_power(), mbot2_dc_power() など）は，止めるまで回り続ける。CyberPi が止まっても再起動しても Shield は回し続けるので，呼ぶ側が必ず mbot2_motor_stop() か mbot2_dc_stop() を呼ぶこと。
 * \~
 * @{
 */

/** \~english  @brief Encoder motor EM1 (left wheel).
 *  \~japanese @brief エンコーダモータ EM1（左車輪） */
#define MBOT2_EM1			1
/** \~english  @brief Encoder motor EM2 (right wheel).
 *  \~japanese @brief エンコーダモータ EM2（右車輪） */
#define MBOT2_EM2			2
/** \~english  @brief Largest speed (rpm). The official driver clips at this value.
 *  \~japanese @brief 速度の最大（rpm）。純正ドライバが切り詰める範囲 */
#define MBOT2_SPEED_MAX		240
/** \~english  @brief Largest motor output (percent).
 *  \~japanese @brief モータの出力の最大（%） */
#define MBOT2_POWER_MAX		100
/** \~english  @brief Largest angle of one command (degrees).
 *  \~japanese @brief 1 回の命令で回せる角度の最大（度） */
#define MBOT2_ANGLE_MAX		10000
/** \~english  @brief Longest time of one command (ms).
 *  \~japanese @brief 1 回の命令の時間の最大（ms） */
#define MBOT2_DRIVE_MS_MAX	3600000U
/** \~english  @brief Longest time for speeding up or slowing down (ms).
 *  \~japanese @brief 加速・減速の時間の最大（ms） */
#define MBOT2_RAMP_MS_MAX	10000U
/** \~english  @brief Number of servo ports (S1 to S4).
 *  \~japanese @brief サーボのポートの数（S1〜S4） */
#define MBOT2_NUM_SERVO		4
/** \~english  @brief Largest angle of a servo (degrees).
 *  \~japanese @brief サーボの角度の最大（度） */
#define MBOT2_SERVO_MAX		180
/** \~english  @brief Number of multifunction ports, also used for LED strips (S1 and S2).
 *  \~japanese @brief 多機能ポートの数。LED テープも同じポートを使う（S1・S2） */
#define MBOT2_NUM_PORT		2

/**
 * \~english
 * @brief Find the Shield.
 *
 * Turn on the switch of the Shield beforehand.
 *
 * @param[out] sh         Shield found.
 * @param[in] timeout_ms Longest time to search (ms).
 * @retval true  The device was found.
 * @retval false Not found. `bus` of the handle becomes negative.
 * \~japanese
 * @brief Shield を探す
 *
 * Shield の電源スイッチを入れておくこと。
 *
 * @param[out] sh         見つけた Shield
 * @param[in] timeout_ms 探す時間の上限（ms）
 * @retval true  見つかった。
 * @retval false 見つからなかった。`bus` は負になる。
 * \~
 * @hwtested
 */
extern bool	mbot2_shield_probe(mbot2_dev_t *sh, uint32_t timeout_ms);

/** @} */

/**
 * \~english  @defgroup mbot2_wheel Wheels
 * \~japanese @defgroup mbot2_wheel 車輪
 * \~
 * @ingroup mbot2_shield
 * \~english
 * These commands move both wheels together. For both wheels, positive is forward: the Shield corrects the sign of the right wheel.
 * Sending a new command while running replaces the speed and the time.
 * \~japanese
 * 両輪をまとめて動かす命令。左右とも前進が正で，右の符号は Shield が直す。
 * 走行中に送り直すと，新しい速度と時間に置き換わる。
 * \~
 * @{
 */

/**
 * \~english
 * @brief Run at separate speeds for the left and right wheels.
 *
 * Same as mbot2_drive_ramp() with no time for speeding up and slowing down.
 *
 * @param[in] sh        Shield found by mbot2_shield_probe().
 * @param[in] left_rpm  Speed of the left wheel (rpm), -#MBOT2_SPEED_MAX to #MBOT2_SPEED_MAX. Positive is forward.
 * @param[in] right_rpm Speed of the right wheel (rpm), -#MBOT2_SPEED_MAX to #MBOT2_SPEED_MAX. Positive is forward.
 * @param[in] ms        Time (ms), 1 to #MBOT2_DRIVE_MS_MAX. The Shield stops by itself after this time.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 * \~japanese
 * @brief 左右の速度を別々に指定して走る
 *
 * 加速・減速の時間を 0 にした mbot2_drive_ramp() と同じ。
 *
 * @param[in] sh        mbot2_shield_probe() で見つけた Shield
 * @param[in] left_rpm  左車輪の速度（rpm）。 -#MBOT2_SPEED_MAX 〜 #MBOT2_SPEED_MAX （前進が正）
 * @param[in] right_rpm 右車輪の速度（rpm）。 -#MBOT2_SPEED_MAX 〜 #MBOT2_SPEED_MAX （前進が正）
 * @param[in] ms        時間（ms）。1〜 #MBOT2_DRIVE_MS_MAX （過ぎたら Shield が自分で止める）
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 * \~
 * @hwtested
 */
extern bool	mbot2_drive(const mbot2_dev_t *sh, int left_rpm, int right_rpm, uint32_t ms);

/**
 * \~english
 * @brief Run at separate speeds, with times for speeding up and slowing down.
 *
 * @param[in] sh        Shield found by mbot2_shield_probe().
 * @param[in] left_rpm  Speed of the left wheel (rpm), -#MBOT2_SPEED_MAX to #MBOT2_SPEED_MAX. Positive is forward.
 * @param[in] right_rpm Speed of the right wheel (rpm), -#MBOT2_SPEED_MAX to #MBOT2_SPEED_MAX. Positive is forward.
 * @param[in] ms        Time (ms), 1 to #MBOT2_DRIVE_MS_MAX. The Shield stops by itself after this time.
 * @param[in] acc       Time for speeding up (ms), 0 to #MBOT2_RAMP_MS_MAX. Included in @p ms.
 * @param[in] dec       Time for slowing down (ms), 0 to #MBOT2_RAMP_MS_MAX. Included in @p ms.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 * \~japanese
 * @brief 左右の速度と，加速・減速の時間を指定して走る
 *
 * @param[in] sh        mbot2_shield_probe() で見つけた Shield
 * @param[in] left_rpm  左車輪の速度（rpm）。 -#MBOT2_SPEED_MAX 〜 #MBOT2_SPEED_MAX （前進が正）
 * @param[in] right_rpm 右車輪の速度（rpm）。 -#MBOT2_SPEED_MAX 〜 #MBOT2_SPEED_MAX （前進が正）
 * @param[in] ms        時間（ms）。1〜 #MBOT2_DRIVE_MS_MAX （過ぎたら Shield が自分で止める）
 * @param[in] acc       加速の時間（ms）。0〜 #MBOT2_RAMP_MS_MAX （@p ms に含まれる）
 * @param[in] dec       減速の時間（ms）。0〜 #MBOT2_RAMP_MS_MAX （@p ms に含まれる）
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 * \~
 * @hwtested
 */
extern bool	mbot2_drive_ramp(const mbot2_dev_t *sh, int left_rpm, int right_rpm, uint32_t ms,
							uint32_t acc, uint32_t dec);

/**
 * \~english
 * @brief Go forward.
 *
 * @param[in] sh  Shield found by mbot2_shield_probe().
 * @param[in] rpm Wheel speed (rpm), -#MBOT2_SPEED_MAX to #MBOT2_SPEED_MAX.
 * @param[in] ms  Time (ms), 1 to #MBOT2_DRIVE_MS_MAX. The Shield stops by itself after this time.
 * @param[in] acc Time for speeding up (ms), 0 to #MBOT2_RAMP_MS_MAX. Included in @p ms.
 * @param[in] dec Time for slowing down (ms), 0 to #MBOT2_RAMP_MS_MAX. Included in @p ms.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 * \~japanese
 * @brief 前進する
 *
 * @param[in] sh  mbot2_shield_probe() で見つけた Shield
 * @param[in] rpm 車輪の速度（rpm）。 -#MBOT2_SPEED_MAX 〜 #MBOT2_SPEED_MAX
 * @param[in] ms  時間（ms）。1〜 #MBOT2_DRIVE_MS_MAX （過ぎたら Shield が自分で止める）
 * @param[in] acc 加速の時間（ms）。0〜 #MBOT2_RAMP_MS_MAX （@p ms に含まれる）
 * @param[in] dec 減速の時間（ms）。0〜 #MBOT2_RAMP_MS_MAX （@p ms に含まれる）
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 * \~
 * @hwtested
 */
extern bool	mbot2_forward(const mbot2_dev_t *sh, int rpm, uint32_t ms, uint32_t acc, uint32_t dec);

/**
 * \~english
 * @brief Go backward.
 *
 * @param[in] sh  Shield found by mbot2_shield_probe().
 * @param[in] rpm Wheel speed (rpm), -#MBOT2_SPEED_MAX to #MBOT2_SPEED_MAX.
 * @param[in] ms  Time (ms), 1 to #MBOT2_DRIVE_MS_MAX. The Shield stops by itself after this time.
 * @param[in] acc Time for speeding up (ms), 0 to #MBOT2_RAMP_MS_MAX. Included in @p ms.
 * @param[in] dec Time for slowing down (ms), 0 to #MBOT2_RAMP_MS_MAX. Included in @p ms.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 * \~japanese
 * @brief 後進する
 *
 * @param[in] sh  mbot2_shield_probe() で見つけた Shield
 * @param[in] rpm 車輪の速度（rpm）。 -#MBOT2_SPEED_MAX 〜 #MBOT2_SPEED_MAX
 * @param[in] ms  時間（ms）。1〜 #MBOT2_DRIVE_MS_MAX （過ぎたら Shield が自分で止める）
 * @param[in] acc 加速の時間（ms）。0〜 #MBOT2_RAMP_MS_MAX （@p ms に含まれる）
 * @param[in] dec 減速の時間（ms）。0〜 #MBOT2_RAMP_MS_MAX （@p ms に含まれる）
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 * \~
 * @hwtested
 */
extern bool	mbot2_backward(const mbot2_dev_t *sh, int rpm, uint32_t ms, uint32_t acc, uint32_t dec);

/**
 * \~english
 * @brief Turn left on the spot (counterclockwise).
 *
 * @param[in] sh  Shield found by mbot2_shield_probe().
 * @param[in] rpm Wheel speed (rpm), -#MBOT2_SPEED_MAX to #MBOT2_SPEED_MAX.
 * @param[in] ms  Time (ms), 1 to #MBOT2_DRIVE_MS_MAX. The Shield stops by itself after this time.
 * @param[in] acc Time for speeding up (ms), 0 to #MBOT2_RAMP_MS_MAX. Included in @p ms.
 * @param[in] dec Time for slowing down (ms), 0 to #MBOT2_RAMP_MS_MAX. Included in @p ms.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 * \~japanese
 * @brief その場で左（反時計回り）に回る
 *
 * @param[in] sh  mbot2_shield_probe() で見つけた Shield
 * @param[in] rpm 車輪の速度（rpm）。 -#MBOT2_SPEED_MAX 〜 #MBOT2_SPEED_MAX
 * @param[in] ms  時間（ms）。1〜 #MBOT2_DRIVE_MS_MAX （過ぎたら Shield が自分で止める）
 * @param[in] acc 加速の時間（ms）。0〜 #MBOT2_RAMP_MS_MAX （@p ms に含まれる）
 * @param[in] dec 減速の時間（ms）。0〜 #MBOT2_RAMP_MS_MAX （@p ms に含まれる）
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 * \~
 * @hwtested
 */
extern bool	mbot2_turn_left(const mbot2_dev_t *sh, int rpm, uint32_t ms, uint32_t acc, uint32_t dec);

/**
 * \~english
 * @brief Turn right on the spot (clockwise).
 *
 * @param[in] sh  Shield found by mbot2_shield_probe().
 * @param[in] rpm Wheel speed (rpm), -#MBOT2_SPEED_MAX to #MBOT2_SPEED_MAX.
 * @param[in] ms  Time (ms), 1 to #MBOT2_DRIVE_MS_MAX. The Shield stops by itself after this time.
 * @param[in] acc Time for speeding up (ms), 0 to #MBOT2_RAMP_MS_MAX. Included in @p ms.
 * @param[in] dec Time for slowing down (ms), 0 to #MBOT2_RAMP_MS_MAX. Included in @p ms.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 * \~japanese
 * @brief その場で右（時計回り）に回る
 *
 * @param[in] sh  mbot2_shield_probe() で見つけた Shield
 * @param[in] rpm 車輪の速度（rpm）。 -#MBOT2_SPEED_MAX 〜 #MBOT2_SPEED_MAX
 * @param[in] ms  時間（ms）。1〜 #MBOT2_DRIVE_MS_MAX （過ぎたら Shield が自分で止める）
 * @param[in] acc 加速の時間（ms）。0〜 #MBOT2_RAMP_MS_MAX （@p ms に含まれる）
 * @param[in] dec 減速の時間（ms）。0〜 #MBOT2_RAMP_MS_MAX （@p ms に含まれる）
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 * \~
 * @hwtested
 */
extern bool	mbot2_turn_right(const mbot2_dev_t *sh, int rpm, uint32_t ms, uint32_t acc, uint32_t dec);

/**
 * \~english
 * @brief Go straight until the wheels have turned by an angle.
 *
 * @param[in] sh        Shield found by mbot2_shield_probe().
 * @param[in] wheel_deg Angle of the wheels (degrees), -#MBOT2_ANGLE_MAX to #MBOT2_ANGLE_MAX. Positive is forward.
 * @param[in] ms        Time to take (ms), 1 to #MBOT2_DRIVE_MS_MAX.
 * @param[in] acc       Time for speeding up (ms), 0 to #MBOT2_RAMP_MS_MAX. Included in @p ms.
 * @param[in] dec       Time for slowing down (ms), 0 to #MBOT2_RAMP_MS_MAX. Included in @p ms.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 * \~japanese
 * @brief 車輪が指定した角度だけ回るまで直進する
 *
 * @param[in] sh        mbot2_shield_probe() で見つけた Shield
 * @param[in] wheel_deg 車輪の角度（度）。 -#MBOT2_ANGLE_MAX 〜 #MBOT2_ANGLE_MAX （前進が正）
 * @param[in] ms        かける時間（ms）。1〜 #MBOT2_DRIVE_MS_MAX
 * @param[in] acc       加速の時間（ms）。0〜 #MBOT2_RAMP_MS_MAX （@p ms に含まれる）
 * @param[in] dec       減速の時間（ms）。0〜 #MBOT2_RAMP_MS_MAX （@p ms に含まれる）
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 * \~
 * @hwtested
 */
extern bool	mbot2_straight(const mbot2_dev_t *sh, int wheel_deg, uint32_t ms, uint32_t acc, uint32_t dec);

/**
 * \~english
 * @brief Turn on the spot until the wheels have turned by an angle.
 *
 * @param[in] sh        Shield found by mbot2_shield_probe().
 * @param[in] wheel_deg Angle of the wheels, not of the car (degrees), -#MBOT2_ANGLE_MAX to #MBOT2_ANGLE_MAX. Positive turns the car clockwise.
 * @param[in] ms        Time to take (ms), 1 to #MBOT2_DRIVE_MS_MAX.
 * @param[in] acc       Time for speeding up (ms), 0 to #MBOT2_RAMP_MS_MAX. Included in @p ms.
 * @param[in] dec       Time for slowing down (ms), 0 to #MBOT2_RAMP_MS_MAX. Included in @p ms.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 * \~japanese
 * @brief 車輪が指定した角度だけ回るまで，その場で回る
 *
 * @param[in] sh        mbot2_shield_probe() で見つけた Shield
 * @param[in] wheel_deg 車輪の角度（度）。車体の角度ではない。 -#MBOT2_ANGLE_MAX 〜 #MBOT2_ANGLE_MAX （正で車体が時計回りに回る）
 * @param[in] ms        かける時間（ms）。1〜 #MBOT2_DRIVE_MS_MAX
 * @param[in] acc       加速の時間（ms）。0〜 #MBOT2_RAMP_MS_MAX （@p ms に含まれる）
 * @param[in] dec       減速の時間（ms）。0〜 #MBOT2_RAMP_MS_MAX （@p ms に含まれる）
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 * \~
 * @hwtested
 */
extern bool	mbot2_turn(const mbot2_dev_t *sh, int wheel_deg, uint32_t ms, uint32_t acc, uint32_t dec);

/**
 * \~english
 * @brief Stop a movement of the wheels.
 *
 * @param[in] sh  Shield found by mbot2_shield_probe().
 * @param[in] dec Time for slowing down (ms), 0 to #MBOT2_RAMP_MS_MAX. The wheels stopped almost at once even with 500.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 * \~japanese
 * @brief 車輪の動きを止める
 *
 * @param[in] sh  mbot2_shield_probe() で見つけた Shield
 * @param[in] dec 減速の時間（ms）。0〜 #MBOT2_RAMP_MS_MAX （500 を指定しても，ほぼすぐ止まった）
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 * \~
 * @hwtested
 */
extern bool	mbot2_drive_stop(const mbot2_dev_t *sh, uint32_t dec);

/**
 * \~english
 * @brief Stop both encoder motors, whatever command started them.
 *
 * Call this also at the start of a program: the motors may still be turning because of an earlier command.
 *
 * @param[in] sh Shield. If it has not been found, the command is sent to all devices on both buses.
 * \~japanese
 * @brief どの命令で動いていても，両方のエンコーダモータを止める
 *
 * 前の指令で回り続けていることがあるので，プログラムの始めにも呼ぶこと。
 *
 * @param[in] sh Shield。見つかっていなければ，両方のバスの全デバイスへ送る
 * \~
 * @hwtested
 */
extern void	mbot2_motor_stop(const mbot2_dev_t *sh);

/** @} */

/**
 * \~english  @defgroup mbot2_encoder_motor Encoder motors, one at a time
 * \~japanese @defgroup mbot2_encoder_motor エンコーダモータ（1 個ずつ）
 * \~
 * @ingroup mbot2_shield
 * \~english
 * The motors are mounted as mirror images of each other: for the wheels, positive is forward on EM1 and backward on EM2.
 * The angle and the speed read back follow the same signs. When going forward, EM1 increases and EM2 decreases, whichever command started the movement.
 * \~japanese
 * モータは左右で鏡写しに付いているので，EM1 は正で前進，EM2 は正で後進になる。
 * 読み出す角度と速度も同じ符号で，どの命令で動かしても，前進で EM1 が増え，EM2 が減る。
 * \~
 * @{
 */

/**
 * \~english
 * @brief Turn a motor at a constant speed until it is stopped.
 *
 * @param[in] sh    Shield found by mbot2_shield_probe().
 * @param[in] motor #MBOT2_EM1 (left wheel) or #MBOT2_EM2 (right wheel).
 * @param[in] rpm   Speed (rpm), -#MBOT2_SPEED_MAX to #MBOT2_SPEED_MAX.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 * \~japanese
 * @brief モータを一定の速度で，止めるまで回す
 *
 * @param[in] sh    mbot2_shield_probe() で見つけた Shield
 * @param[in] motor #MBOT2_EM1 （左車輪）か #MBOT2_EM2 （右車輪）
 * @param[in] rpm   速度（rpm）。 -#MBOT2_SPEED_MAX 〜 #MBOT2_SPEED_MAX
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 * \~
 * @hwtested
 */
extern bool	mbot2_motor_speed(const mbot2_dev_t *sh, int motor, int rpm);

/**
 * \~english
 * @brief Turn a motor with a constant output until it is stopped.
 *
 * @param[in] sh      Shield found by mbot2_shield_probe().
 * @param[in] motor   #MBOT2_EM1 (left wheel) or #MBOT2_EM2 (right wheel).
 * @param[in] percent Output (percent), -#MBOT2_POWER_MAX to #MBOT2_POWER_MAX.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 *
 * @hwlimited Up to ±30 percent.
 * \~japanese
 * @brief モータを一定の出力で，止めるまで回す
 *
 * @param[in] sh      mbot2_shield_probe() で見つけた Shield
 * @param[in] motor   #MBOT2_EM1 （左車輪）か #MBOT2_EM2 （右車輪）
 * @param[in] percent 出力（%）。 -#MBOT2_POWER_MAX 〜 #MBOT2_POWER_MAX
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 *
 * @hwlimited ±30% まで。
 */
extern bool	mbot2_motor_power(const mbot2_dev_t *sh, int motor, int percent);

/**
 * \~english
 * @brief Turn both motors with constant outputs until they are stopped.
 *
 * To go forward, make @p em1 positive and @p em2 negative.
 *
 * @param[in] sh  Shield found by mbot2_shield_probe().
 * @param[in] em1 Output of EM1 (percent), -#MBOT2_POWER_MAX to #MBOT2_POWER_MAX.
 * @param[in] em2 Output of EM2 (percent), -#MBOT2_POWER_MAX to #MBOT2_POWER_MAX.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 *
 * @hwlimited Up to ±30 percent.
 * \~japanese
 * @brief 両方のモータを一定の出力で，止めるまで回す
 *
 * 前進は @p em1 が正，@p em2 が負。
 *
 * @param[in] sh  mbot2_shield_probe() で見つけた Shield
 * @param[in] em1 EM1 の出力（%）。 -#MBOT2_POWER_MAX 〜 #MBOT2_POWER_MAX
 * @param[in] em2 EM2 の出力（%）。 -#MBOT2_POWER_MAX 〜 #MBOT2_POWER_MAX
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 *
 * @hwlimited ±30% まで。
 */
extern bool	mbot2_motor_power_both(const mbot2_dev_t *sh, int em1, int em2);

/**
 * \~english
 * @brief Turn a motor by an angle from its current position.
 *
 * @param[in] sh    Shield found by mbot2_shield_probe().
 * @param[in] motor #MBOT2_EM1 (left wheel) or #MBOT2_EM2 (right wheel).
 * @param[in] deg   Angle (degrees), -#MBOT2_ANGLE_MAX to #MBOT2_ANGLE_MAX.
 * @param[in] ms    Time to take (ms), 1 to #MBOT2_DRIVE_MS_MAX.
 * @param[in] acc   Time for speeding up (ms), 0 to #MBOT2_RAMP_MS_MAX. Included in @p ms.
 * @param[in] dec   Time for slowing down (ms), 0 to #MBOT2_RAMP_MS_MAX. Included in @p ms.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 * \~japanese
 * @brief モータをいまの位置から指定した角度だけ回す
 *
 * @param[in] sh    mbot2_shield_probe() で見つけた Shield
 * @param[in] motor #MBOT2_EM1 （左車輪）か #MBOT2_EM2 （右車輪）
 * @param[in] deg   角度（度）。 -#MBOT2_ANGLE_MAX 〜 #MBOT2_ANGLE_MAX
 * @param[in] ms    かける時間（ms）。1〜 #MBOT2_DRIVE_MS_MAX
 * @param[in] acc   加速の時間（ms）。0〜 #MBOT2_RAMP_MS_MAX （@p ms に含まれる）
 * @param[in] dec   減速の時間（ms）。0〜 #MBOT2_RAMP_MS_MAX （@p ms に含まれる）
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 * \~
 * @hwtested
 */
extern bool	mbot2_motor_turn(const mbot2_dev_t *sh, int motor, int deg, uint32_t ms,
							uint32_t acc, uint32_t dec);

/**
 * \~english
 * @brief Release a motor.
 *
 * @param[in] sh    Shield found by mbot2_shield_probe().
 * @param[in] motor #MBOT2_EM1 (left wheel) or #MBOT2_EM2 (right wheel).
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 *
 * @hwlimited When sent while turning, only that motor stopped.
 * \~japanese
 * @brief モータの力を抜く
 *
 * @param[in] sh    mbot2_shield_probe() で見つけた Shield
 * @param[in] motor #MBOT2_EM1 （左車輪）か #MBOT2_EM2 （右車輪）
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 *
 * @hwlimited 回転中に送ると，そのモータだけ止まったことだけを確かめた。
 */
extern bool	mbot2_motor_release(const mbot2_dev_t *sh, int motor);

/**
 * \~english
 * @brief Lock or unlock a motor.
 *
 * @param[in] sh    Shield found by mbot2_shield_probe().
 * @param[in] motor #MBOT2_EM1 (left wheel) or #MBOT2_EM2 (right wheel).
 * @param[in] on    true: lock. false: unlock.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 * \~japanese
 * @brief モータを固定する・固定を解く
 *
 * @param[in] sh    mbot2_shield_probe() で見つけた Shield
 * @param[in] motor #MBOT2_EM1 （左車輪）か #MBOT2_EM2 （右車輪）
 * @param[in] on    true: 固定する。false: 固定を解く
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 * \~
 * @untested
 */
extern bool	mbot2_motor_lock(const mbot2_dev_t *sh, int motor, bool on);

/**
 * \~english
 * @brief Set the strength of the lock.
 *
 * @param[in] sh    Shield found by mbot2_shield_probe().
 * @param[in] motor #MBOT2_EM1 (left wheel) or #MBOT2_EM2 (right wheel).
 * @param[in] power 0 to 127. The default of the official driver is 30.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 * \~japanese
 * @brief 固定する力を設定する
 *
 * @param[in] sh    mbot2_shield_probe() で見つけた Shield
 * @param[in] motor #MBOT2_EM1 （左車輪）か #MBOT2_EM2 （右車輪）
 * @param[in] power 0〜127。純正の既定は 30
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 * \~
 * @untested
 */
extern bool	mbot2_motor_lock_power(const mbot2_dev_t *sh, int motor, int power);

/**
 * \~english
 * @brief Set the angle of a motor to 0.
 *
 * @param[in] sh    Shield found by mbot2_shield_probe().
 * @param[in] motor #MBOT2_EM1 (left wheel) or #MBOT2_EM2 (right wheel).
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 * \~japanese
 * @brief モータの角度の読みを 0 にする
 *
 * @param[in] sh    mbot2_shield_probe() で見つけた Shield
 * @param[in] motor #MBOT2_EM1 （左車輪）か #MBOT2_EM2 （右車輪）
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 * \~
 * @hwtested
 */
extern bool	mbot2_motor_reset_angle(const mbot2_dev_t *sh, int motor);

/**
 * \~english
 * @brief Read the angle of a motor.
 *
 * @param[in] sh    Shield found by mbot2_shield_probe().
 * @param[in] motor #MBOT2_EM1 (left wheel) or #MBOT2_EM2 (right wheel).
 * @param[out] deg   Angle (degrees).
 * @retval true  A valid reply arrived and the result was stored.
 * @retval false No valid reply within #MBOT2_REPLY_MS, an argument is out of range, or the device has not been found. The result is left unchanged.
 * \~japanese
 * @brief モータの角度を読む
 *
 * @param[in] sh    mbot2_shield_probe() で見つけた Shield
 * @param[in] motor #MBOT2_EM1 （左車輪）か #MBOT2_EM2 （右車輪）
 * @param[out] deg   角度（度）
 * @retval true  正しい応答が届き，結果を書き込んだ。
 * @retval false #MBOT2_REPLY_MS 以内に正しい応答がないか，引数が範囲外か，装置が見つかっていない。結果は書き換えない。
 * \~
 * @hwtested
 */
extern bool	mbot2_motor_get_angle(const mbot2_dev_t *sh, int motor, int32_t *deg);

/**
 * \~english
 * @brief Read the speed of a motor.
 *
 * @param[in] sh        Shield found by mbot2_shield_probe().
 * @param[in] motor     #MBOT2_EM1 (left wheel) or #MBOT2_EM2 (right wheel).
 * @param[out] milli_rpm Speed (1/1000 rpm).
 * @retval true  A valid reply arrived and the result was stored.
 * @retval false No valid reply within #MBOT2_REPLY_MS, an argument is out of range, or the device has not been found. The result is left unchanged.
 * \~japanese
 * @brief モータの速度を読む
 *
 * @param[in] sh        mbot2_shield_probe() で見つけた Shield
 * @param[in] motor     #MBOT2_EM1 （左車輪）か #MBOT2_EM2 （右車輪）
 * @param[out] milli_rpm 速度（1/1000 rpm）
 * @retval true  正しい応答が届き，結果を書き込んだ。
 * @retval false #MBOT2_REPLY_MS 以内に正しい応答がないか，引数が範囲外か，装置が見つかっていない。結果は書き換えない。
 * \~
 * @hwtested
 */
extern bool	mbot2_motor_get_speed(const mbot2_dev_t *sh, int motor, int32_t *milli_rpm);

/**
 * \~english
 * @brief Read the output of a motor.
 *
 * @param[in] sh            Shield found by mbot2_shield_probe().
 * @param[in] motor         #MBOT2_EM1 (left wheel) or #MBOT2_EM2 (right wheel).
 * @param[out] milli_percent Output (1/1000 percent).
 * @retval true  A valid reply arrived and the result was stored.
 * @retval false No valid reply within #MBOT2_REPLY_MS, an argument is out of range, or the device has not been found. The result is left unchanged.
 *
 * @hwlimited Only while the motor was stopped.
 * \~japanese
 * @brief モータの出力を読む
 *
 * @param[in] sh            mbot2_shield_probe() で見つけた Shield
 * @param[in] motor         #MBOT2_EM1 （左車輪）か #MBOT2_EM2 （右車輪）
 * @param[out] milli_percent 出力（1/1000 %）
 * @retval true  正しい応答が届き，結果を書き込んだ。
 * @retval false #MBOT2_REPLY_MS 以内に正しい応答がないか，引数が範囲外か，装置が見つかっていない。結果は書き換えない。
 *
 * @hwlimited 停止中の応答だけを確かめた。
 */
extern bool	mbot2_motor_get_power(const mbot2_dev_t *sh, int motor, int32_t *milli_percent);

/** @} */

/**
 * \~english  @defgroup mbot2_dc_motor DC motors
 * \~japanese @defgroup mbot2_dc_motor DC モータ
 * \~
 * @ingroup mbot2_shield
 * \~
 * @{
 */

/**
 * \~english
 * @brief Turn a motor with a constant output until it is stopped.
 *
 * @param[in] sh      Shield found by mbot2_shield_probe().
 * @param[in] motor   1 (M1) or 2 (M2).
 * @param[in] percent Output (percent), -#MBOT2_POWER_MAX to #MBOT2_POWER_MAX.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 * \~japanese
 * @brief モータを一定の出力で，止めるまで回す
 *
 * @param[in] sh      mbot2_shield_probe() で見つけた Shield
 * @param[in] motor   1（M1）か 2（M2）
 * @param[in] percent 出力（%）。 -#MBOT2_POWER_MAX 〜 #MBOT2_POWER_MAX
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 * \~
 * @untested
 */
extern bool	mbot2_dc_power(const mbot2_dev_t *sh, int motor, int percent);

/**
 * \~english
 * @brief Turn both motors with constant outputs until they are stopped.
 *
 * @param[in] sh Shield found by mbot2_shield_probe().
 * @param[in] m1 Output of M1 (percent), -#MBOT2_POWER_MAX to #MBOT2_POWER_MAX.
 * @param[in] m2 Output of M2 (percent), -#MBOT2_POWER_MAX to #MBOT2_POWER_MAX.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 * \~japanese
 * @brief 両方のモータを一定の出力で，止めるまで回す
 *
 * @param[in] sh mbot2_shield_probe() で見つけた Shield
 * @param[in] m1 M1 の出力（%）。 -#MBOT2_POWER_MAX 〜 #MBOT2_POWER_MAX
 * @param[in] m2 M2 の出力（%）。 -#MBOT2_POWER_MAX 〜 #MBOT2_POWER_MAX
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 * \~
 * @untested
 */
extern bool	mbot2_dc_power_both(const mbot2_dev_t *sh, int m1, int m2);

/**
 * \~english
 * @brief Change the output of a motor relative to the current one.
 *
 * @param[in] sh    Shield found by mbot2_shield_probe().
 * @param[in] motor 1 (M1) or 2 (M2).
 * @param[in] diff  Change (percent), -200 to 200.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 * \~japanese
 * @brief モータの出力を増減する
 *
 * @param[in] sh    mbot2_shield_probe() で見つけた Shield
 * @param[in] motor 1（M1）か 2（M2）
 * @param[in] diff  増減（%）。-200〜200
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 * \~
 * @untested
 */
extern bool	mbot2_dc_power_add(const mbot2_dev_t *sh, int motor, int diff);

/**
 * \~english
 * @brief Stop a motor.
 *
 * @param[in] sh    Shield found by mbot2_shield_probe().
 * @param[in] motor 1 (M1) or 2 (M2).
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 * \~japanese
 * @brief モータを止める
 *
 * @param[in] sh    mbot2_shield_probe() で見つけた Shield
 * @param[in] motor 1（M1）か 2（M2）
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 * \~
 * @untested
 */
extern bool	mbot2_dc_stop(const mbot2_dev_t *sh, int motor);

/**
 * \~english
 * @brief Read the output of a motor.
 *
 * @param[in] sh            Shield found by mbot2_shield_probe().
 * @param[in] motor         1 (M1) or 2 (M2).
 * @param[out] milli_percent Output (1/1000 percent).
 * @retval true  A valid reply arrived and the result was stored.
 * @retval false No valid reply within #MBOT2_REPLY_MS, an argument is out of range, or the device has not been found. The result is left unchanged.
 *
 * @hwlimited Only while the motor was stopped.
 * \~japanese
 * @brief モータの出力を読む
 *
 * @param[in] sh            mbot2_shield_probe() で見つけた Shield
 * @param[in] motor         1（M1）か 2（M2）
 * @param[out] milli_percent 出力（1/1000 %）
 * @retval true  正しい応答が届き，結果を書き込んだ。
 * @retval false #MBOT2_REPLY_MS 以内に正しい応答がないか，引数が範囲外か，装置が見つかっていない。結果は書き換えない。
 *
 * @hwlimited 停止中の応答だけを確かめた。
 */
extern bool	mbot2_dc_get_power(const mbot2_dev_t *sh, int motor, int32_t *milli_percent);

/** @} */

/**
 * \~english  @defgroup mbot2_servo Servos
 * \~japanese @defgroup mbot2_servo サーボ
 * \~
 * @ingroup mbot2_shield
 * \~english
 * A servo moves to the commanded angle at its full speed and keeps holding it until mbot2_servo_release() is called. To move it slowly, send angles that change little by little.
 *
 * The angle read back is the last commanded one, not the actual one. It is 0 if nothing has been commanded since the Shield was turned on.
 *
 * @warning Some mechanisms can move only within a narrow range. The caller must limit the angle.
 * \~japanese
 * 指令した角度へサーボの全速で動き， mbot2_servo_release() を呼ぶまで力を入れ続ける。ゆっくり動かすには，角度を少しずつ変えて送る。
 *
 * 読み出せるのは最後に指令した角度で，実際の角度ではない。Shield の電源を入れてから指令していなければ 0 になる。
 *
 * @warning 機構によっては動かせる範囲が狭いので，呼ぶ側で制限すること。
 * \~
 * @{
 */

/**
 * \~english
 * @brief Move a servo to an angle.
 *
 * @param[in] sh   Shield found by mbot2_shield_probe().
 * @param[in] port Port, 1 (S1) to 4 (S4).
 * @param[in] deg  Angle (degrees), 0 to #MBOT2_SERVO_MAX.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 *
 * @hwlimited The servos moved were on S3 and S4.
 * \~japanese
 * @brief サーボを指定した角度へ動かす
 *
 * @param[in] sh   mbot2_shield_probe() で見つけた Shield
 * @param[in] port ポート。1（S1）〜4（S4）
 * @param[in] deg  角度（度）。0〜 #MBOT2_SERVO_MAX
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 *
 * @hwlimited 動かしたのは S3 と S4。
 */
extern bool	mbot2_servo_set(const mbot2_dev_t *sh, int port, int deg);

/**
 * \~english
 * @brief Release a servo.
 *
 * The angle read back does not change.
 *
 * @param[in] sh   Shield found by mbot2_shield_probe().
 * @param[in] port Port, 1 (S1) to 4 (S4).
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 *
 * @hwlimited Confirmed with the servos on S3 and S4.
 * \~japanese
 * @brief サーボの力を抜く
 *
 * 読み出す角度は変わらない。
 *
 * @param[in] sh   mbot2_shield_probe() で見つけた Shield
 * @param[in] port ポート。1（S1）〜4（S4）
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 *
 * @hwlimited S3 と S4 のサーボで確かめた。
 */
extern bool	mbot2_servo_release(const mbot2_dev_t *sh, int port);

/**
 * \~english
 * @brief Read the commanded angle of a servo.
 *
 * @param[in] sh   Shield found by mbot2_shield_probe().
 * @param[in] port Port, 1 (S1) to 4 (S4).
 * @param[out] deg  Last commanded angle (degrees).
 * @retval true  A valid reply arrived and the result was stored.
 * @retval false No valid reply within #MBOT2_REPLY_MS, an argument is out of range, or the device has not been found. The result is left unchanged.
 * \~japanese
 * @brief サーボに指令した角度を読む
 *
 * @param[in] sh   mbot2_shield_probe() で見つけた Shield
 * @param[in] port ポート。1（S1）〜4（S4）
 * @param[out] deg  最後に指令した角度（度）
 * @retval true  正しい応答が届き，結果を書き込んだ。
 * @retval false #MBOT2_REPLY_MS 以内に正しい応答がないか，引数が範囲外か，装置が見つかっていない。結果は書き換えない。
 * \~
 * @hwtested
 */
extern bool	mbot2_servo_get(const mbot2_dev_t *sh, int port, int32_t *deg);

/**
 * \~english
 * @brief Move all four servos.
 *
 * @param[in] sh  Shield found by mbot2_shield_probe().
 * @param[in] deg Angles of S1 to S4 (degrees), 0 to #MBOT2_SERVO_MAX each.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 *
 * @hwlimited The servos moved were on S3 and S4.
 * \~japanese
 * @brief サーボ 4 個をまとめて動かす
 *
 * @param[in] sh  mbot2_shield_probe() で見つけた Shield
 * @param[in] deg S1〜S4 の角度（度）。それぞれ 0〜 #MBOT2_SERVO_MAX
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 *
 * @hwlimited 動かしたのは S3 と S4。
 */
extern bool	mbot2_servo_set_all(const mbot2_dev_t *sh, const int deg[MBOT2_NUM_SERVO]);

/**
 * \~english
 * @brief Read the commanded angles of all four servos.
 *
 * @param[in] sh  Shield found by mbot2_shield_probe().
 * @param[out] deg Last commanded angles of S1 to S4 (degrees).
 * @retval true  A valid reply arrived and the result was stored.
 * @retval false No valid reply within #MBOT2_REPLY_MS, an argument is out of range, or the device has not been found. The result is left unchanged.
 * \~japanese
 * @brief サーボ 4 個に指令した角度をまとめて読む
 *
 * @param[in] sh  mbot2_shield_probe() で見つけた Shield
 * @param[out] deg S1〜S4 に最後に指令した角度（度）
 * @retval true  正しい応答が届き，結果を書き込んだ。
 * @retval false #MBOT2_REPLY_MS 以内に正しい応答がないか，引数が範囲外か，装置が見つかっていない。結果は書き換えない。
 * \~
 * @hwtested
 */
extern bool	mbot2_servo_get_all(const mbot2_dev_t *sh, int32_t deg[MBOT2_NUM_SERVO]);

/**
 * \~english
 * @brief Move a servo relative to its commanded angle.
 *
 * @param[in] sh   Shield found by mbot2_shield_probe().
 * @param[in] port Port, 1 (S1) to 4 (S4).
 * @param[in] diff Change (degrees), -#MBOT2_SERVO_MAX to #MBOT2_SERVO_MAX.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 *
 * @hwlimited The servos moved were on S3 and S4.
 * \~japanese
 * @brief サーボを，指令した角度から増減する
 *
 * @param[in] sh   mbot2_shield_probe() で見つけた Shield
 * @param[in] port ポート。1（S1）〜4（S4）
 * @param[in] diff 増減（度）。 -#MBOT2_SERVO_MAX 〜 #MBOT2_SERVO_MAX
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 *
 * @hwlimited 動かしたのは S3 と S4。
 */
extern bool	mbot2_servo_add(const mbot2_dev_t *sh, int port, int diff);

/**
 * \~english
 * @brief Move all four servos relative to their commanded angles.
 *
 * @param[in] sh   Shield found by mbot2_shield_probe().
 * @param[in] diff Changes of S1 to S4 (degrees), -#MBOT2_SERVO_MAX to #MBOT2_SERVO_MAX each.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 *
 * @hwlimited The servos moved were on S3 and S4.
 * \~japanese
 * @brief サーボ 4 個を，指令した角度からまとめて増減する
 *
 * @param[in] sh   mbot2_shield_probe() で見つけた Shield
 * @param[in] diff S1〜S4 の増減（度）。それぞれ -#MBOT2_SERVO_MAX 〜 #MBOT2_SERVO_MAX
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 *
 * @hwlimited 動かしたのは S3 と S4。
 */
extern bool	mbot2_servo_add_all(const mbot2_dev_t *sh, const int diff[MBOT2_NUM_SERVO]);

/**
 * \~english
 * @brief Set the pulse width of a servo.
 *
 * @param[in] sh    Shield found by mbot2_shield_probe().
 * @param[in] port  Port, 1 (S1) to 4 (S4).
 * @param[in] width 0 to 16383. The unit is unknown.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 * \~japanese
 * @brief サーボのパルス幅を設定する
 *
 * @param[in] sh    mbot2_shield_probe() で見つけた Shield
 * @param[in] port  ポート。1（S1）〜4（S4）
 * @param[in] width 0〜16383。単位は不明
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 * \~
 * @untested
 */
extern bool	mbot2_servo_pulse(const mbot2_dev_t *sh, int port, int width);

/** @} */

/**
 * \~english  @defgroup mbot2_port Multifunction ports
 * \~japanese @defgroup mbot2_port 多機能ポート
 * \~
 * @ingroup mbot2_shield
 * \~
 * @{
 */

/**
 * \~english
 * @brief Output a digital level.
 *
 * @param[in] sh   Shield found by mbot2_shield_probe().
 * @param[in] port Port, 1 (S1) or 2 (S2).
 * @param[in] high true: H. false: L.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 * \~japanese
 * @brief デジタル出力をする
 *
 * @param[in] sh   mbot2_shield_probe() で見つけた Shield
 * @param[in] port ポート。1（S1）か 2（S2）
 * @param[in] high true: H。false: L
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 * \~
 * @untested
 */
extern bool	mbot2_port_write(const mbot2_dev_t *sh, int port, bool high);

/**
 * \~english
 * @brief Read a digital level.
 *
 * @param[in] sh   Shield found by mbot2_shield_probe().
 * @param[in] port Port, 1 (S1) or 2 (S2).
 * @param[out] high true: H. false: L.
 * @retval true  A valid reply arrived and the result was stored.
 * @retval false No valid reply within #MBOT2_REPLY_MS, an argument is out of range, or the device has not been found. The result is left unchanged.
 *
 * @hwlimited Only the reply with nothing connected.
 * \~japanese
 * @brief デジタル入力を読む
 *
 * @param[in] sh   mbot2_shield_probe() で見つけた Shield
 * @param[in] port ポート。1（S1）か 2（S2）
 * @param[out] high true: H。false: L
 * @retval true  正しい応答が届き，結果を書き込んだ。
 * @retval false #MBOT2_REPLY_MS 以内に正しい応答がないか，引数が範囲外か，装置が見つかっていない。結果は書き換えない。
 *
 * @hwlimited 何もつながないときの応答だけを確かめた。
 */
extern bool	mbot2_port_read(const mbot2_dev_t *sh, int port, bool *high);

/**
 * \~english
 * @brief Read an analog value.
 *
 * @param[in] sh    Shield found by mbot2_shield_probe().
 * @param[in] port  Port, 1 (S1) or 2 (S2).
 * @param[out] milli Value received, multiplied by 1000. The unit is unknown.
 * @retval true  A valid reply arrived and the result was stored.
 * @retval false No valid reply within #MBOT2_REPLY_MS, an argument is out of range, or the device has not been found. The result is left unchanged.
 *
 * @hwlimited Only the reply with nothing connected.
 * \~japanese
 * @brief アナログ入力を読む
 *
 * @param[in] sh    mbot2_shield_probe() で見つけた Shield
 * @param[in] port  ポート。1（S1）か 2（S2）
 * @param[out] milli 届いた値の 1000 倍。単位は不明
 * @retval true  正しい応答が届き，結果を書き込んだ。
 * @retval false #MBOT2_REPLY_MS 以内に正しい応答がないか，引数が範囲外か，装置が見つかっていない。結果は書き換えない。
 *
 * @hwlimited 何もつながないときの応答だけを確かめた。
 */
extern bool	mbot2_port_analog(const mbot2_dev_t *sh, int port, int32_t *milli);

/**
 * \~english
 * @brief Output PWM.
 *
 * @param[in] sh   Shield found by mbot2_shield_probe().
 * @param[in] port Port, 1 (S1) or 2 (S2).
 * @param[in] duty Duty (percent), 0 to 100.
 * @param[in] hz   Frequency (Hz), 0 to 2000.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 * \~japanese
 * @brief PWM を出力する
 *
 * @param[in] sh   mbot2_shield_probe() で見つけた Shield
 * @param[in] port ポート。1（S1）か 2（S2）
 * @param[in] duty デューティ（%）。0〜100
 * @param[in] hz   周波数（Hz）。0〜2000
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 * \~
 * @untested
 */
extern bool	mbot2_port_pwm(const mbot2_dev_t *sh, int port, int duty, int hz);

/** @} */

/**
 * \~english  @defgroup mbot2_strip LED strips
 * \~japanese @defgroup mbot2_strip LED テープ
 * \~
 * @ingroup mbot2_shield
 * \~
 * @{
 */

/** \~english  @brief Color component of an LED strip.
 *  \~japanese @brief LED テープの色の成分 */
typedef enum {
	/** \~english  @brief Red.
	 *  \~japanese @brief 赤 */
	MBOT2_RED,
	/** \~english  @brief Green.
	 *  \~japanese @brief 緑 */
	MBOT2_GREEN,
	/** \~english  @brief Blue.
	 *  \~japanese @brief 青 */
	MBOT2_BLUE
} mbot2_color_t;

/** \~english  @brief Way an LED strip lights.
 *  \~japanese @brief LED テープの光り方 */
typedef enum {
	/** \~english  @brief Constant.
	 *  \~japanese @brief そのまま光る */
	MBOT2_STRIP_STATIC = 0,
	/** \~english  @brief Marquee.
	 *  \~japanese @brief 流れる */
	MBOT2_STRIP_MARQUEE = 3,
	/** \~english  @brief Breathing.
	 *  \~japanese @brief ゆっくり明滅する */
	MBOT2_STRIP_BREATHE = 4
} mbot2_strip_mode_t;

/**
 * \~english
 * @brief Set the color of an LED.
 *
 * @param[in] sh   Shield found by mbot2_shield_probe().
 * @param[in] port Port, 1 (S1) or 2 (S2).
 * @param[in] led  LED number, 1 to 127. 0 means all LEDs.
 * @param[in] r    Red, 0 to 255.
 * @param[in] g    Green, 0 to 255.
 * @param[in] b    Blue, 0 to 255.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 * \~japanese
 * @brief LED の色を設定する
 *
 * @param[in] sh   mbot2_shield_probe() で見つけた Shield
 * @param[in] port ポート。1（S1）か 2（S2）
 * @param[in] led  LED の番号。1〜127。0 はすべて
 * @param[in] r    赤（0〜255）
 * @param[in] g    緑（0〜255）
 * @param[in] b    青（0〜255）
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 * \~
 * @untested
 */
extern bool	mbot2_strip_set(const mbot2_dev_t *sh, int port, int led, uint8_t r, uint8_t g, uint8_t b);

/**
 * \~english
 * @brief Turn off all LEDs of a strip.
 *
 * @param[in] sh   Shield found by mbot2_shield_probe().
 * @param[in] port Port, 1 (S1) or 2 (S2).
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 * \~japanese
 * @brief テープの LED を全部消す
 *
 * @param[in] sh   mbot2_shield_probe() で見つけた Shield
 * @param[in] port ポート。1（S1）か 2（S2）
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 * \~
 * @untested
 */
extern bool	mbot2_strip_off(const mbot2_dev_t *sh, int port);

/**
 * \~english
 * @brief Set one color component of an LED.
 *
 * @param[in] sh   Shield found by mbot2_shield_probe().
 * @param[in] port Port, 1 (S1) or 2 (S2).
 * @param[in] led  LED number, 1 to 127. 0 means all LEDs.
 * @param[in] c    Color component.
 * @param[in] val  0 to 255.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 * \~japanese
 * @brief LED の色の成分を 1 つ設定する
 *
 * @param[in] sh   mbot2_shield_probe() で見つけた Shield
 * @param[in] port ポート。1（S1）か 2（S2）
 * @param[in] led  LED の番号。1〜127。0 はすべて
 * @param[in] c    色の成分
 * @param[in] val  0〜255
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 * \~
 * @untested
 */
extern bool	mbot2_strip_set_color(const mbot2_dev_t *sh, int port, int led, mbot2_color_t c, uint8_t val);

/**
 * \~english
 * @brief Change one color component of an LED relative to the current one.
 *
 * @param[in] sh   Shield found by mbot2_shield_probe().
 * @param[in] port Port, 1 (S1) or 2 (S2).
 * @param[in] led  LED number, 1 to 127. 0 means all LEDs.
 * @param[in] c    Color component.
 * @param[in] diff Change, -255 to 255.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 * \~japanese
 * @brief LED の色の成分を 1 つ増減する
 *
 * @param[in] sh   mbot2_shield_probe() で見つけた Shield
 * @param[in] port ポート。1（S1）か 2（S2）
 * @param[in] led  LED の番号。1〜127。0 はすべて
 * @param[in] c    色の成分
 * @param[in] diff 増減（-255〜255）
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 * \~
 * @untested
 */
extern bool	mbot2_strip_add_color(const mbot2_dev_t *sh, int port, int led, mbot2_color_t c, int diff);

/**
 * \~english
 * @brief Set how a strip lights.
 *
 * @param[in] sh   Shield found by mbot2_shield_probe().
 * @param[in] port Port, 1 (S1) or 2 (S2).
 * @param[in] mode Way of lighting.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 * \~japanese
 * @brief テープの光り方を設定する
 *
 * @param[in] sh   mbot2_shield_probe() で見つけた Shield
 * @param[in] port ポート。1（S1）か 2（S2）
 * @param[in] mode 光り方
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 * \~
 * @untested
 */
extern bool	mbot2_strip_mode(const mbot2_dev_t *sh, int port, mbot2_strip_mode_t mode);

/**
 * \~english
 * @brief Send block data to a strip.
 *
 * The format of the data is unknown, so the data is sent as it is.
 *
 * @param[in] sh   Shield found by mbot2_shield_probe().
 * @param[in] port Port, 1 (S1) or 2 (S2).
 * @param[in] data Bytes of 0 to 127.
 * @param[in] len  Number of bytes, 1 to 127.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 * \~japanese
 * @brief テープに一括設定のデータを送る
 *
 * データの形式は分かっていないので，そのまま送る。
 *
 * @param[in] sh   mbot2_shield_probe() で見つけた Shield
 * @param[in] port ポート。1（S1）か 2（S2）
 * @param[in] data 0〜127 のバイト列
 * @param[in] len  バイト数（1〜127）
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 * \~
 * @untested
 */
extern bool	mbot2_strip_block(const mbot2_dev_t *sh, int port, const uint8_t *data, int len);

/**
 * \~english
 * @brief Set the brightness of a strip.
 *
 * @param[in] sh      Shield found by mbot2_shield_probe().
 * @param[in] port    Port, 1 (S1) or 2 (S2).
 * @param[in] percent Brightness (percent), 0 to 100.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 * \~japanese
 * @brief テープの明るさを設定する
 *
 * @param[in] sh      mbot2_shield_probe() で見つけた Shield
 * @param[in] port    ポート。1（S1）か 2（S2）
 * @param[in] percent 明るさ（%）。0〜100
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 * \~
 * @untested
 */
extern bool	mbot2_strip_brightness(const mbot2_dev_t *sh, int port, int percent);

/**
 * \~english
 * @brief Change the brightness of a strip relative to the current one.
 *
 * @param[in] sh   Shield found by mbot2_shield_probe().
 * @param[in] port Port, 1 (S1) or 2 (S2).
 * @param[in] diff Change (percent), -100 to 100.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 * \~japanese
 * @brief テープの明るさを増減する
 *
 * @param[in] sh   mbot2_shield_probe() で見つけた Shield
 * @param[in] port ポート。1（S1）か 2（S2）
 * @param[in] diff 増減（%）。-100〜100
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 * \~
 * @untested
 */
extern bool	mbot2_strip_add_brightness(const mbot2_dev_t *sh, int port, int diff);

/**
 * \~english
 * @brief Read the brightness of a strip.
 *
 * @param[in] sh      Shield found by mbot2_shield_probe().
 * @param[in] port    Port, 1 (S1) or 2 (S2).
 * @param[out] percent Brightness (percent).
 * @retval true  A valid reply arrived and the result was stored.
 * @retval false No valid reply within #MBOT2_REPLY_MS, an argument is out of range, or the device has not been found. The result is left unchanged.
 *
 * @hwlimited Only the reply with no strip connected.
 * \~japanese
 * @brief テープの明るさを読む
 *
 * @param[in] sh      mbot2_shield_probe() で見つけた Shield
 * @param[in] port    ポート。1（S1）か 2（S2）
 * @param[out] percent 明るさ（%）
 * @retval true  正しい応答が届き，結果を書き込んだ。
 * @retval false #MBOT2_REPLY_MS 以内に正しい応答がないか，引数が範囲外か，装置が見つかっていない。結果は書き換えない。
 *
 * @hwlimited LED テープをつながないときの応答だけを確かめた。
 */
extern bool	mbot2_strip_get_brightness(const mbot2_dev_t *sh, int port, int32_t *percent);

/**
 * \~english
 * @brief Shift the lighting along a strip.
 *
 * @param[in] sh    Shield found by mbot2_shield_probe().
 * @param[in] port  Port, 1 (S1) or 2 (S2).
 * @param[in] step  `move_step` of the command, -128 to 127.
 * @param[in] cycle `move_cycle` of the command, 0 to 127.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 * \~japanese
 * @brief テープの光を動かす
 *
 * @param[in] sh    mbot2_shield_probe() で見つけた Shield
 * @param[in] port  ポート。1（S1）か 2（S2）
 * @param[in] step  命令の `move_step`（-128〜127）
 * @param[in] cycle 命令の `move_cycle`（0〜127）
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 * \~
 * @untested
 */
extern bool	mbot2_strip_move(const mbot2_dev_t *sh, int port, int step, int cycle);

/** @} */

/**
 * \~english  @defgroup mbot2_power Power and board
 * \~japanese @defgroup mbot2_power 電源と基板
 * \~
 * @ingroup mbot2_shield
 * \~
 * @{
 */

/**
 * \~english
 * @brief Read the voltage of the battery.
 *
 * @param[in] sh Shield found by mbot2_shield_probe().
 * @param[out] mv Voltage (mV).
 * @retval true  A valid reply arrived and the result was stored.
 * @retval false No valid reply within #MBOT2_REPLY_MS, an argument is out of range, or the device has not been found. The result is left unchanged.
 * \~japanese
 * @brief 電池の電圧を読む
 *
 * @param[in] sh mbot2_shield_probe() で見つけた Shield
 * @param[out] mv 電圧（mV）
 * @retval true  正しい応答が届き，結果を書き込んだ。
 * @retval false #MBOT2_REPLY_MS 以内に正しい応答がないか，引数が範囲外か，装置が見つかっていない。結果は書き換えない。
 * \~
 * @hwtested
 */
extern bool	mbot2_battery_mv(const mbot2_dev_t *sh, int32_t *mv);

/**
 * \~english
 * @brief Read the voltage of the external battery.
 *
 * @param[in] sh Shield found by mbot2_shield_probe().
 * @param[out] mv Voltage (mV).
 * @retval true  A valid reply arrived and the result was stored.
 * @retval false No valid reply within #MBOT2_REPLY_MS, an argument is out of range, or the device has not been found. The result is left unchanged.
 *
 * @hwlimited Only the reply with no external battery (50 mV on the unit tested).
 * \~japanese
 * @brief 外部電池の電圧を読む
 *
 * @param[in] sh mbot2_shield_probe() で見つけた Shield
 * @param[out] mv 電圧（mV）
 * @retval true  正しい応答が届き，結果を書き込んだ。
 * @retval false #MBOT2_REPLY_MS 以内に正しい応答がないか，引数が範囲外か，装置が見つかっていない。結果は書き換えない。
 *
 * @hwlimited 外部電池が無いときの応答だけを確かめた（この実機では 50mV）。
 */
extern bool	mbot2_ext_battery_mv(const mbot2_dev_t *sh, int32_t *mv);

/**
 * \~english
 * @brief Read the level of the battery.
 *
 * @param[in] sh    Shield found by mbot2_shield_probe().
 * @param[out] level Level. The meaning of the value has not been confirmed.
 * @retval true  A valid reply arrived and the result was stored.
 * @retval false No valid reply within #MBOT2_REPLY_MS, an argument is out of range, or the device has not been found. The result is left unchanged.
 *
 * @hwlimited Only that a reply arrives (48 on the unit tested).
 * \~japanese
 * @brief 電池の残量を読む
 *
 * @param[in] sh    mbot2_shield_probe() で見つけた Shield
 * @param[out] level 残量。値の意味は未確認
 * @retval true  正しい応答が届き，結果を書き込んだ。
 * @retval false #MBOT2_REPLY_MS 以内に正しい応答がないか，引数が範囲外か，装置が見つかっていない。結果は書き換えない。
 *
 * @hwlimited 応答があることだけを確かめた（この実機では 48）。
 */
extern bool	mbot2_battery_level(const mbot2_dev_t *sh, int32_t *level);

/**
 * \~english
 * @brief Read the level of the external battery.
 *
 * @param[in] sh    Shield found by mbot2_shield_probe().
 * @param[out] level Level. The meaning of the value has not been confirmed.
 * @retval true  A valid reply arrived and the result was stored.
 * @retval false No valid reply within #MBOT2_REPLY_MS, an argument is out of range, or the device has not been found. The result is left unchanged.
 *
 * @hwlimited Only the reply with no external battery (0 on the unit tested).
 * \~japanese
 * @brief 外部電池の残量を読む
 *
 * @param[in] sh    mbot2_shield_probe() で見つけた Shield
 * @param[out] level 残量。値の意味は未確認
 * @retval true  正しい応答が届き，結果を書き込んだ。
 * @retval false #MBOT2_REPLY_MS 以内に正しい応答がないか，引数が範囲外か，装置が見つかっていない。結果は書き換えない。
 *
 * @hwlimited 外部電池が無いときの応答だけを確かめた（この実機では 0）。
 */
extern bool	mbot2_ext_battery_level(const mbot2_dev_t *sh, int32_t *level);

/**
 * \~english
 * @brief Read whether USB is connected.
 *
 * @param[in] sh    Shield found by mbot2_shield_probe().
 * @param[out] state 1 while USB is connected.
 * @retval true  A valid reply arrived and the result was stored.
 * @retval false No valid reply within #MBOT2_REPLY_MS, an argument is out of range, or the device has not been found. The result is left unchanged.
 *
 * @hwlimited Only the value 1.
 * \~japanese
 * @brief USB がつながっているかを読む
 *
 * @param[in] sh    mbot2_shield_probe() で見つけた Shield
 * @param[out] state USB の接続中に 1
 * @retval true  正しい応答が届き，結果を書き込んだ。
 * @retval false #MBOT2_REPLY_MS 以内に正しい応答がないか，引数が範囲外か，装置が見つかっていない。結果は書き換えない。
 *
 * @hwlimited 1 になる場合だけを確かめた。
 */
extern bool	mbot2_usb_state(const mbot2_dev_t *sh, int32_t *state);

/**
 * \~english
 * @brief Read the state of the power switch.
 *
 * @param[in] sh    Shield found by mbot2_shield_probe().
 * @param[out] state 1 when the switch is on.
 * @retval true  A valid reply arrived and the result was stored.
 * @retval false No valid reply within #MBOT2_REPLY_MS, an argument is out of range, or the device has not been found. The result is left unchanged.
 *
 * @hwlimited Only the value 1.
 * \~japanese
 * @brief 電源スイッチの状態を読む
 *
 * @param[in] sh    mbot2_shield_probe() で見つけた Shield
 * @param[out] state 電源オンで 1
 * @retval true  正しい応答が届き，結果を書き込んだ。
 * @retval false #MBOT2_REPLY_MS 以内に正しい応答がないか，引数が範囲外か，装置が見つかっていない。結果は書き換えない。
 *
 * @hwlimited 1 になる場合だけを確かめた。
 */
extern bool	mbot2_switch_state(const mbot2_dev_t *sh, int32_t *state);

/**
 * \~english
 * @brief Read the state of charging.
 *
 * @param[in] sh    Shield found by mbot2_shield_probe().
 * @param[out] state 1 while USB is connected.
 * @retval true  A valid reply arrived and the result was stored.
 * @retval false No valid reply within #MBOT2_REPLY_MS, an argument is out of range, or the device has not been found. The result is left unchanged.
 *
 * @hwlimited Only the value 1.
 * \~japanese
 * @brief 充電の状態を読む
 *
 * @param[in] sh    mbot2_shield_probe() で見つけた Shield
 * @param[out] state USB の接続中に 1
 * @retval true  正しい応答が届き，結果を書き込んだ。
 * @retval false #MBOT2_REPLY_MS 以内に正しい応答がないか，引数が範囲外か，装置が見つかっていない。結果は書き換えない。
 *
 * @hwlimited 1 になる場合だけを確かめた。
 */
extern bool	mbot2_charge_state(const mbot2_dev_t *sh, int32_t *state);

/**
 * \~english
 * @brief Read the states of the power together.
 *
 * @param[in] sh    Shield found by mbot2_shield_probe().
 * @param[out] state 4 bytes. The meaning of the order has not been confirmed.
 * @retval true  A valid reply arrived and the result was stored.
 * @retval false No valid reply within #MBOT2_REPLY_MS, an argument is out of range, or the device has not been found. The result is left unchanged.
 *
 * @hwlimited Only that a reply arrives (1, 1, 1, 4 on the unit tested).
 * \~japanese
 * @brief 電源の状態をまとめて読む
 *
 * @param[in] sh    mbot2_shield_probe() で見つけた Shield
 * @param[out] state 4 バイト。並びの意味は未確認
 * @retval true  正しい応答が届き，結果を書き込んだ。
 * @retval false #MBOT2_REPLY_MS 以内に正しい応答がないか，引数が範囲外か，装置が見つかっていない。結果は書き換えない。
 *
 * @hwlimited 応答があることだけを確かめた（この実機では 1，1，1，4）。
 */
extern bool	mbot2_power_state(const mbot2_dev_t *sh, uint8_t state[4]);

/**
 * \~english
 * @brief Read the states of the power together (command for the new board).
 *
 * @param[in] sh    Shield found by mbot2_shield_probe().
 * @param[out] state 5 bytes. The meaning of the order has not been confirmed.
 * @retval true  A valid reply arrived and the result was stored.
 * @retval false No valid reply within #MBOT2_REPLY_MS, an argument is out of range, or the device has not been found. The result is left unchanged.
 *
 * @hwlimited Only that a reply arrives. The first 4 bytes were the same as those of mbot2_power_state().
 * \~japanese
 * @brief 電源の状態をまとめて読む（新しい基板用の命令）
 *
 * @param[in] sh    mbot2_shield_probe() で見つけた Shield
 * @param[out] state 5 バイト。並びの意味は未確認
 * @retval true  正しい応答が届き，結果を書き込んだ。
 * @retval false #MBOT2_REPLY_MS 以内に正しい応答がないか，引数が範囲外か，装置が見つかっていない。結果は書き換えない。
 *
 * @hwlimited 応答があることだけを確かめた。先頭の 4 バイトは mbot2_power_state() と同じだった。
 */
extern bool	mbot2_power_state_new(const mbot2_dev_t *sh, uint8_t state[5]);

/**
 * \~english
 * @brief Read the type of the board.
 *
 * @param[in] sh   Shield found by mbot2_shield_probe().
 * @param[out] type Type. 1 on the unit tested.
 * @retval true  A valid reply arrived and the result was stored.
 * @retval false No valid reply within #MBOT2_REPLY_MS, an argument is out of range, or the device has not been found. The result is left unchanged.
 * \~japanese
 * @brief 基板の種類を読む
 *
 * @param[in] sh   mbot2_shield_probe() で見つけた Shield
 * @param[out] type 種類。確かめた実機では 1
 * @retval true  正しい応答が届き，結果を書き込んだ。
 * @retval false #MBOT2_REPLY_MS 以内に正しい応答がないか，引数が範囲外か，装置が見つかっていない。結果は書き換えない。
 * \~
 * @hwtested
 */
extern bool	mbot2_board_type(const mbot2_dev_t *sh, int32_t *type);

/** \~english  @brief Items that mbot2_power_report() can report.
 *  \~japanese @brief mbot2_power_report() で送らせる項目 */
typedef enum {
	/** \~english  @brief Voltage of the battery (mV).
	 *  \~japanese @brief 電池の電圧（mV） */
	MBOT2_POWER_BATTERY_MV = 0x71,
	/** \~english  @brief Connection of USB.
	 *  \~japanese @brief USB の接続 */
	MBOT2_POWER_USB = 0x73,
	/** \~english  @brief Power switch.
	 *  \~japanese @brief 電源スイッチ */
	MBOT2_POWER_SWITCH = 0x75,
	/** \~english  @brief Charging.
	 *  \~japanese @brief 充電 */
	MBOT2_POWER_CHARGE = 0x77,
	/** \~english  @brief Level of the battery.
	 *  \~japanese @brief 電池の残量 */
	MBOT2_POWER_BATTERY_LEVEL = 0x79,
	/** \~english  @brief States together, 4 bytes. mbot2_power_decode() cannot read this.
	 *  \~japanese @brief まとめた状態（4 バイト）。 mbot2_power_decode() では読めない */
	MBOT2_POWER_STATE = 0x7B,
	/** \~english  @brief Voltage of the external battery (mV).
	 *  \~japanese @brief 外部電池の電圧（mV） */
	MBOT2_POWER_EXT_BATTERY_MV = 0x7D
} mbot2_power_item_t;

/**
 * \~english
 * @brief Set automatic reports of one item.
 *
 * Receive them with mbot2_dev_receive() and turn them into values with mbot2_power_decode().
 *
 * @param[in] sh        Shield found by mbot2_shield_probe().
 * @param[in] item      Item to report.
 * @param[in] mode      #MBOT2_REPORT_OFF, #MBOT2_REPORT_CHANGE or #MBOT2_REPORT_PERIOD.
 * @param[in] period_ms Interval (ms), #MBOT2_REPORT_MS_MIN to #MBOT2_REPORT_MS_MAX. Needed for every mode.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 *
 * @hwlimited Only #MBOT2_POWER_BATTERY_MV, #MBOT2_POWER_STATE and #MBOT2_POWER_EXT_BATTERY_MV arrived at a fixed interval. The other items only sent one reply to this command, so read them with queries.
 * \~japanese
 * @brief 1 つの項目の自動送信を設定する
 *
 * mbot2_dev_receive() で受け， mbot2_power_decode() で値にする。
 *
 * @param[in] sh        mbot2_shield_probe() で見つけた Shield
 * @param[in] item      送らせる項目
 * @param[in] mode      #MBOT2_REPORT_OFF, #MBOT2_REPORT_CHANGE, #MBOT2_REPORT_PERIOD のどれか
 * @param[in] period_ms 間隔（ms）。 #MBOT2_REPORT_MS_MIN 〜 #MBOT2_REPORT_MS_MAX （どの mode でも範囲内の値が要る）
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 *
 * @hwlimited 周期的に届いたのは #MBOT2_POWER_BATTERY_MV, #MBOT2_POWER_STATE, #MBOT2_POWER_EXT_BATTERY_MV だけだった。ほかは設定への返事が 1 回来るだけなので，問い合わせて読むこと。
 */
extern bool	mbot2_power_report(const mbot2_dev_t *sh, mbot2_power_item_t item, int mode, uint32_t period_ms);

/**
 * \~english
 * @brief Get the value from an automatic report.
 *
 * @param[in] msg  Message from mbot2_dev_receive().
 * @param[out] item Item that arrived.
 * @param[out] val  Value. Voltages are in mV. The others are the same as those of the functions that read them.
 * @retval true  A value was stored.
 * @retval false The message is not a value of the power, or it is #MBOT2_POWER_STATE. Nothing is changed.
 * \~japanese
 * @brief 自動送信で届いた値を取り出す
 *
 * @param[in] msg  mbot2_dev_receive() で取り出したもの
 * @param[out] item 届いた項目
 * @param[out] val  値。電圧は mV。ほかは，それぞれを読む関数と同じ
 * @retval true  値を取り出した。
 * @retval false 電源の値ではないか， #MBOT2_POWER_STATE である。何も書き換えない。
 * \~
 * @hwtested
 */
extern bool	mbot2_power_decode(const mbot2_msg_t *msg, mbot2_power_item_t *item, int32_t *val);

/** @} */

#endif /* MBOT2_SHIELD_H */
