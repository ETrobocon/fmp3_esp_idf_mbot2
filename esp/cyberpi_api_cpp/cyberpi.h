/**
 * @file
 * \~english
 * @brief Bridge from C++ to the C API, for what the SPIKE classes do not cover (not in the SPIKE API).
 * \~japanese
 * @brief SPIKE のクラスに無い機能を C 言語 API で使うための橋渡し（SPIKE の API には無い）
 */
#ifndef LIBCPP_CYBERPI_H
#define LIBCPP_CYBERPI_H

#include <cstdint>
#include "libcpp.h"
#include "cyberpi_api.h"

/**
 * \~english  @defgroup cpp_bridge Using the C API together
 * \~japanese @defgroup cpp_bridge C 言語 API と一緒に使う
 * \~english
 * DC motors, the LED strip, the microphone and so on have no class here. Call the functions of the C API while holding a cyberpi::Lock.
 * \~japanese
 * DC モータ・LED テープ・マイクなどのクラスは無い。 cyberpi::Lock で排他してから C 言語 API の関数を呼ぶ。
 * \~
 * @code{.cpp}
 * #include "cyberpi.h"
 *
 * // Go forward at 30 rpm for one second. The Shield stops the wheels by itself
 * void goForward()
 * {
 *     cyberpi::Lock lock(cyberpi::EBus::MBOT2);
 *     mbot2_drive(cyberpi::getShield(), 30, 30, 1000U);
 * }
 * @endcode
 * @{
 */

/**
 * \~english  @brief Additions for CyberPi and mBot2.
 * \~japanese @brief CyberPi と mBot2 のための追加分
 */
namespace cyberpi {

/** \~english  @brief What a Lock protects.
 *  \~japanese @brief Lock で排他する対象 */
enum class EBus {
	/** \~english  @brief CyberPi main unit (`cyberpi_` functions).
	 *  \~japanese @brief CyberPi 本体（`cyberpi_` で始まる関数） */
	HUB,
	/** \~english  @brief Shield and mBuild sensors (`mbot2_` functions).
	 *  \~japanese @brief Shield と mBuild のセンサー（`mbot2_` で始まる関数） */
	MBOT2
};

/**
 * \~english
 * @brief Keeps other tasks from using the same device while this object exists.
 *
 * The SPIKE classes do this by themselves. It can be nested in the same task. Use it only in tasks.
 * \~japanese
 * @brief このオブジェクトがある間，ほかのタスクが同じ装置を使わないようにする
 *
 * SPIKE のクラスは中で行っているので要らない。同じタスクで重ねて使える。タスクの中だけで使う。
 */
class Lock {
public:
	/**
	 * \~english
	 * @brief Wait until no other task uses the device, and take it.
	 * @param[in] bus What to protect.
	 * \~japanese
	 * @brief ほかのタスクが使い終わるのを待って確保する
	 * @param[in] bus 排他する対象
	 */
	explicit Lock(EBus bus);
	/** \~english  @brief Release it.
	 *  \~japanese @brief 手放す */
	~Lock();
	Lock(const Lock &) = delete;
	Lock &operator=(const Lock &) = delete;

private:
	ID		mMutex;
	bool	mOwned;
};

/**
 * \~english
 * @brief Get the Shield for the functions of mbot2_shield.h.
 *
 * It is searched for when it has not been found yet (up to 1 second).
 *
 * @return The Shield. If it was not found, `bus` is negative and the C API sends nothing to it.
 * \~japanese
 * @brief mbot2_shield.h の関数に渡す Shield を得る
 *
 * まだ見つかっていなければ探す（最長 1 秒）。
 *
 * @return Shield。見つからなければ `bus` は負で，C 言語 API は何も送らない。
 * \~
 * @hwtested
 */
const mbot2_dev_t	*getShield();

/**
 * \~english
 * @brief Get the ultrasonic sensor for the functions of mbot2_sensor.h.
 *
 * It is searched for and restarted when it has not been found yet (up to 2 seconds).
 *
 * @return The sensor. If it was not found, `bus` is negative.
 * \~japanese
 * @brief mbot2_sensor.h の関数に渡す超音波センサーを得る
 *
 * まだ見つかっていなければ探して再起動させる（最長 2 秒）。
 *
 * @return センサー。見つからなければ `bus` は負
 * \~
 * @hwtested
 */
const mbot2_dev_t	*getUltrasonic();

/**
 * \~english
 * @brief Get the Quad RGB sensor for the functions of mbot2_sensor.h.
 *
 * It is searched for when it has not been found yet (up to 1 second).
 *
 * @return The sensor. If it was not found, `bus` is negative.
 * \~japanese
 * @brief mbot2_sensor.h の関数に渡す Quad RGB センサーを得る
 *
 * まだ見つかっていなければ探す（最長 1 秒）。
 *
 * @return センサー。見つからなければ `bus` は負
 * \~
 * @hwtested
 */
const mbot2_dev_t	*getQuad();

/**
 * \~english
 * @brief Number of times the SPIKE classes could not read a value or send a command.
 *
 * The methods of the SPIKE API cannot report a failure. If this number grows, check the connection and the power switch of the Shield.
 *
 * @return Total since the start.
 * \~japanese
 * @brief SPIKE のクラスが，値を読めなかったか命令を送れなかった回数
 *
 * SPIKE の API のメソッドは失敗を返せない。この数が増えるときは，接続と Shield の電源スイッチを確かめる。
 *
 * @return 起動してからの合計
 * \~
 * @hwtested
 */
uint32_t	getErrorCount();

} /* namespace cyberpi */

/** @} */

#endif /* LIBCPP_CYBERPI_H */
