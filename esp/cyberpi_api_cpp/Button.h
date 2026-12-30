/**
 * @file
 * \~english
 * @brief Joystick and buttons of CyberPi.
 * \~japanese
 * @brief CyberPi のジョイスティックとボタン
 */
#ifndef CYBERPI_CPP_API_BUTTON_H_
#define CYBERPI_CPP_API_BUTTON_H_

namespace cyberpi_api {
/**
 * \~english
 * @brief Buttons.
 *
 * The buttons of the SPIKE hub are assigned to the joystick and the menu button. For the other keys, use cyberpi_buttons() of the C API.
 * The methods return false if the buttons cannot be read.
 * \~japanese
 * @brief ボタン
 *
 * SPIKE のハブのボタンを，ジョイスティックと Menu ボタンに割り当てた。ほかのキーは C 言語 API の cyberpi_buttons() で読む。
 * 読めなければ false を返す。
 */
class Button
{
public:
	/** \~english  @brief Constructor.
	 *  \~japanese @brief コンストラクタ */
	Button(void) = default;

	/**
	 * \~english
	 * @brief Check the LEFT button (joystick pushed left).
	 * @retval true  Pressed.
	 * @retval false Not pressed.
	 * \~japanese
	 * @brief LEFT ボタン（ジョイスティックの左）を調べる
	 * @retval true  押されている。
	 * @retval false 押されていない。
	 * \~
	 * @hwtested
	 */
	bool isLeftPressed();

	/**
	 * \~english
	 * @brief Check the CENTER button (joystick pressed in).
	 * @retval true  Pressed.
	 * @retval false Not pressed.
	 * \~japanese
	 * @brief CENTER ボタン（ジョイスティックの押込み）を調べる
	 * @retval true  押されている。
	 * @retval false 押されていない。
	 * \~
	 * @hwtested
	 */
	bool isCenterPressed();

	/**
	 * \~english
	 * @brief Check the RIGHT button (joystick pushed right).
	 * @retval true  Pressed.
	 * @retval false Not pressed.
	 * \~japanese
	 * @brief RIGHT ボタン（ジョイスティックの右）を調べる
	 * @retval true  押されている。
	 * @retval false 押されていない。
	 * \~
	 * @hwtested
	 */
	bool isRightPressed();

	/**
	 * \~english
	 * @brief Check the Bluetooth button (menu button of CyberPi).
	 * @retval true  Pressed.
	 * @retval false Not pressed.
	 * \~japanese
	 * @brief Bluetooth ボタン（CyberPi の Menu ボタン）を調べる
	 * @retval true  押されている。
	 * @retval false 押されていない。
	 * \~
	 * @hwtested
	 */
	bool isBluetoothPressed();

	/**
	 * \~english
	 * @brief Check whether the object could be created.
	 * @retval true  The main unit could not be initialized (SPIKE always returns false).
	 * @retval false No error.
	 * \~japanese
	 * @brief インスタンスを正常に作れなかったか調べる
	 * @retval true  本体を初期化できなかった（SPIKE ではいつも false）。
	 * @retval false 正常である。
	 * \~
	 * @hwtested
	 */
	bool hasError() const;
}; // class Button
}  // namespace cyberpi_api

#endif // !CYBERPI_CPP_API_BUTTON_H_
