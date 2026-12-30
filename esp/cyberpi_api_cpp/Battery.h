/**
 * @file
 * \~english
 * @brief Battery of the Shield.
 * \~japanese
 * @brief Shield の電池
 */
#ifndef CYBERPI_CPP_API_BATTERY_H_
#define CYBERPI_CPP_API_BATTERY_H_

#include <cstdint>

namespace cyberpi_api {
/** \~english  @brief Battery.
 *  \~japanese @brief バッテリー */
class Battery
{
public:
	/** \~english  @brief Constructor.
	 *  \~japanese @brief コンストラクタ */
	Battery(void) = default;

	/**
	 * \~english
	 * @brief Get the current (not supported).
	 * @return Always 0. The Shield has no command for it.
	 * \~japanese
	 * @brief 電流を取得する（使えない）
	 * @return いつも 0。Shield にその命令が無い
	 */
	uint16_t getCurrent(void) const { return 0; }

	/**
	 * \~english
	 * @brief Get the voltage.
	 * @return Voltage in mV. 0 if it cannot be read.
	 * \~japanese
	 * @brief 電圧を取得する
	 * @return 電圧（mV）。読めなければ 0
	 * \~
	 * @hwtested
	 */
	uint16_t getVoltage(void) const;

	/**
	 * \~english
	 * @brief Check whether the object could be created.
	 * @retval true  The Shield was not found (SPIKE always returns false).
	 * @retval false No error.
	 * \~japanese
	 * @brief インスタンスを正常に作れなかったか調べる
	 * @retval true  Shield が見つからない（SPIKE ではいつも false）。
	 * @retval false 正常である。
	 * \~
	 * @hwtested
	 */
	bool hasError() const;
}; // class Battery
}  // namespace cyberpi_api

#endif // !CYBERPI_CPP_API_BATTERY_H_
