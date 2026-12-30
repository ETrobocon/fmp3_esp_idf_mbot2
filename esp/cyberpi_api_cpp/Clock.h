/**
 * @file
 * \~english
 * @brief Clock.
 * \~japanese
 * @brief 時計
 */
#ifndef CYBERPI_CPP_API_CLOCK_H_
#define CYBERPI_CPP_API_CLOCK_H_

#include <cstdint>
#include "libcpp.h"

namespace cyberpi_api {
/** \~english  @brief Clock.
 *  \~japanese @brief クロック */
class Clock
{
public:
	/** \~english  @brief Constructor. The elapsed time starts from 0.
	 *  \~japanese @brief コンストラクタ。経過時間を 0 から始める
	 *  \~ @hwtested */
	Clock(void);

	/** \~english  @brief Restart the elapsed time from 0.
	 *  \~japanese @brief 経過時間を 0 に戻す
	 *  \~ @hosttested */
	void reset(void);

	/**
	 * \~english
	 * @brief Get the elapsed time.
	 * @return Elapsed time in us.
	 * \~japanese
	 * @brief 経過時間を取得する
	 * @return 経過時間（us）
	 * \~
	 * @hwtested
	 */
	uint64_t now(void) const;

	/**
	 * \~english
	 * @brief Delay the calling task.
	 * @param[in] duration Time in us. Up to about 66 minutes.
	 * \~japanese
	 * @brief 自タスクを遅延させる
	 * @param[in] duration 時間（us）。約 66 分まで
	 * \~
	 * @hwtested
	 */
	void wait(uint64_t duration) { (void) dly_tsk((RELTIM) duration); }

	/**
	 * \~english
	 * @brief Put the calling task to sleep. It returns early if the task is woken up by wup_tsk().
	 * @param[in] duration Time in us. Up to about 66 minutes.
	 * \~japanese
	 * @brief 自タスクを眠らせる。wup_tsk() で起こされると早く戻る
	 * @param[in] duration 時間（us）。約 66 分まで
	 * \~
	 * @hosttested
	 */
	void sleep(uint64_t duration) { (void) tslp_tsk((TMO) duration); }

	/** \~english  @brief Check whether the object could be created.   @return Always false.
	 *  \~japanese @brief インスタンスを正常に作れなかったか調べる        @return いつも false */
	bool hasError() const { return false; }

protected:
	/**
	 * \~english
	 * @brief Get the time since startup. Unlike get_tim(), it never jumps or goes back.
	 * @return Time in us.
	 * \~japanese
	 * @brief 起動してからの時間を取得する。 get_tim() と違って，飛んだり戻ったりしない
	 * @return 時間（us）
	 */
	static uint64_t getTim();

private:
	uint64_t mStartClock;
}; // class Clock
}  // namespace cyberpi_api

#endif // !CYBERPI_CPP_API_CLOCK_H_
