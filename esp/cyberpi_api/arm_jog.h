/**
 * @file
 * \~english
 * @brief Decisions for moving one servo little by little with two keys.
 *
 * This code touches neither the hardware nor the OS, so it can be unit-tested on a host (esp/console/test/test_arm_jog.c).
 * \~japanese
 * @brief サーボ 1 個を 2 つのキーで少しずつ動かすときの判断
 *
 * ハードウェアにも OS にも触れないので，ホストで単体テストできる（esp/console/test/test_arm_jog.c）。
 */
#ifndef ARM_JOG_H
#define ARM_JOG_H

#include <stdbool.h>

/**
 * \~english  @defgroup arm_jog Moving a servo with keys
 * \~japanese @defgroup arm_jog サーボをキーで動かす
 * \~
 * @ingroup cyberpi_parts
 * \~english
 * Set `min`, `max` and `first` of #arm_jog_t, call arm_jog_init(), then call arm_jog_step() at a fixed interval.
 * Send `deg` with mbot2_servo_set() whenever it returns true.
 * \~japanese
 * #arm_jog_t の `min`，`max`，`first` を決めて arm_jog_init() を呼び，あとは arm_jog_step() を一定の周期で呼ぶ。
 * true が返ったら，`deg` を mbot2_servo_set() で送る。
 * \~
 * @{
 */

/** \~english  @brief Range and state of one servo.
 *  \~japanese @brief サーボ 1 個の範囲と状態 */
typedef struct {
	/** \~english  @brief Smallest angle that may be commanded (degrees).
	 *  \~japanese @brief 指令してよい角度の最小（度） */
	int		min;
	/** \~english  @brief Largest angle that may be commanded (degrees).
	 *  \~japanese @brief 指令してよい角度の最大（度） */
	int		max;
	/** \~english  @brief Angle commanded first when the current angle is unknown (degrees).
	 *  \~japanese @brief いまの角度が分からないときに，はじめに指令する角度（度） */
	int		first;
	/** \~english  @brief Commanded angle (degrees). Negative: unknown, because the servo has been released.
	 *  \~japanese @brief 指令した角度（度）。負: 分からない（力が抜けている） */
	int		deg;
	/** \~english  @brief Do not move until the keys are released.
	 *  \~japanese @brief キーを離すまで動かさない */
	bool	wait;
} arm_jog_t;

/**
 * \~english
 * @brief Set the state to "released".
 *
 * A key that is being pressed has no effect until it is released once.
 *
 * @param[in,out] j State. `min`, `max` and `first` are not changed.
 * \~japanese
 * @brief 力が抜けた状態にする
 *
 * 押しているキーは，いったん離すまで効かない。
 *
 * @param[in,out] j 状態。`min`，`max`，`first` は変えない
 * \~
 * @hwtested
 */
extern void	arm_jog_init(arm_jog_t *j);

/**
 * \~english
 * @brief Decide the next angle from the keys.
 *
 * Call this at a fixed interval. The angle changes by 1 degree per call while one key is pressed.
 * When the angle is unknown, the servo first jumps to `first`. It stops there and does not go on until the key is released.
 *
 * @param[in,out] j   State.
 * @param[in] inc true while the key for increasing the angle is pressed.
 * @param[in] dec true while the key for decreasing the angle is pressed.
 * @retval true  Command the angle in `j->deg`.
 * @retval false Nothing to do.
 * \~japanese
 * @brief キーから次の角度を決める
 *
 * 一定の周期で呼ぶ。片方のキーを押している間，1 回に 1 度ずつ変わる。
 * 角度が分からないときの 1 回目は `first` へ一気に動くので，そこで止めて，キーを離すまで続きを動かさない。
 *
 * @param[in,out] j   状態
 * @param[in] inc 角度を増やすキーを押している間 true
 * @param[in] dec 角度を減らすキーを押している間 true
 * @retval true  `j->deg` の角度を指令すること。
 * @retval false 何もしなくてよい。
 * \~
 * @hwtested
 */
extern bool	arm_jog_step(arm_jog_t *j, bool inc, bool dec);

/** @} */

#endif /* ARM_JOG_H */
