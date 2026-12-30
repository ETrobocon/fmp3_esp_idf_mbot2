/**
 * @file
 * \~english
 * @brief Functions on the two I/O expanders (AW9523B) of CyberPi.
 *
 * - 0x58: buttons and joystick, D/C, RESET and backlight of the LCD, enable of the amplifier
 * - 0x5B: five RGB LEDs (LED driver mode)
 * \~japanese
 * @brief CyberPi の I/O エキスパンダ 2 個（AW9523B）に載る機能
 *
 * - 0x58: ボタン・ジョイスティック，LCD の D/C・RESET・バックライト，アンプの許可
 * - 0x5B: RGB LED 5 個（LED 駆動モード）
 */
#ifndef CYBERPI_BOARD_H
#define CYBERPI_BOARD_H

#include <stdbool.h>
#include <stdint.h>

/**
 * \~english  @defgroup cyberpi_board Buttons, LEDs and amplifier
 * \~japanese @defgroup cyberpi_board ボタン・LED・アンプ
 * \~
 * @ingroup cyberpi
 * \~
 * @{
 */

/**
 * \~english
 * @brief Joystick pushed left.
 *
 * The `CYBERPI_KEY_` macros are the bits returned by cyberpi_buttons(). A bit is 1 while the key is pressed.
 * \~japanese
 * @brief ジョイスティックの左
 *
 * `CYBERPI_KEY_` で始まるマクロは cyberpi_buttons() が返すビットで，押している間 1 になる。
 */
#define CYBERPI_KEY_LEFT	(1U << 0)
/** \~english  @brief Joystick pushed up.
 *  \~japanese @brief ジョイスティックの上 */
#define CYBERPI_KEY_UP		(1U << 1)
/** \~english  @brief Joystick pushed right.
 *  \~japanese @brief ジョイスティックの右 */
#define CYBERPI_KEY_RIGHT	(1U << 2)
/** \~english  @brief Joystick pressed in.
 *  \~japanese @brief ジョイスティックの押込み */
#define CYBERPI_KEY_CENTER	(1U << 3)
/** \~english  @brief Joystick pushed down.
 *  \~japanese @brief ジョイスティックの下 */
#define CYBERPI_KEY_DOWN	(1U << 4)
/** \~english  @brief B button.
 *  \~japanese @brief B ボタン */
#define CYBERPI_KEY_B		(1U << 5)
/** \~english  @brief A button.
 *  \~japanese @brief A ボタン */
#define CYBERPI_KEY_A		(1U << 6)
/** \~english  @brief Menu button.
 *  \~japanese @brief Menu ボタン */
#define CYBERPI_KEY_MENU	(1U << 8)
/** \~english  @brief All of the keys.
 *  \~japanese @brief 全部のキー */
#define CYBERPI_KEY_ALL		0x017FU

/** \~english  @brief Bit for cyberpi_lcd_ctrl(): D/C line of the LCD.
 *  \~japanese @brief cyberpi_lcd_ctrl() のビット: LCD の D/C */
#define CYBERPI_LCD_DC		(1U << 4)
/** \~english  @brief Bit for cyberpi_lcd_ctrl(): RESET line of the LCD (reset while L).
 *  \~japanese @brief cyberpi_lcd_ctrl() のビット: LCD の RESET（L でリセット） */
#define CYBERPI_LCD_RESET	(1U << 5)
/** \~english  @brief Bit for cyberpi_lcd_ctrl(): backlight of the LCD.
 *  \~japanese @brief cyberpi_lcd_ctrl() のビット: LCD のバックライト */
#define CYBERPI_LCD_BL		(1U << 7)

/** \~english  @brief Number of RGB LEDs.
 *  \~japanese @brief RGB LED の個数 */
#define CYBERPI_NUM_LED		5

/**
 * \~english
 * @brief Initialize the expanders.
 *
 * Call cyberpi_port_init() first. Afterwards the LEDs, the backlight and the amplifier are off, and the LCD is held in reset.
 *
 * @retval true  Success.
 * @retval false An expander does not respond, or its ID is wrong.
 * \~japanese
 * @brief エキスパンダを初期化する
 *
 * 先に cyberpi_port_init() を済ませておく。終わったとき，LED・バックライト・アンプは切れていて，LCD はリセットされたままである。
 *
 * @retval true  成功した。
 * @retval false エキスパンダが応答しないか，ID が違う。
 * \~
 * @hwtested
 */
extern bool	cyberpi_board_init(void);

/**
 * \~english
 * @brief Check that the expander for the buttons and the LCD is alive and still configured.
 *
 * This finds, for example, that only the expander has been reset. The expander for the LEDs (0x5B) is not checked.
 *
 * @retval true  The expander works and keeps its settings.
 * @retval false It does not respond, or its settings have been lost. Call cyberpi_board_init() again.
 * \~japanese
 * @brief ボタンと LCD をつなぐエキスパンダが生きていて，設定も残っているか調べる
 *
 * エキスパンダだけがリセットされた場合などを見つける。LED をつなぐほう（0x5B）は調べない。
 *
 * @retval true  動いていて，設定も残っている。
 * @retval false 応答しないか，設定が消えている。 cyberpi_board_init() からやり直す。
 * \~
 * @hwtested
 */
extern bool	cyberpi_board_check(void);

/**
 * \~english
 * @brief Read the buttons and the joystick.
 *
 * @param[out] keys Bits of the keys being pressed (OR of `CYBERPI_KEY_` macros).
 * @retval true  Success.
 * @retval false The I2C transfer failed even after retries.
 * \~japanese
 * @brief ボタンとジョイスティックを読む
 *
 * @param[out] keys 押しているキーのビット（`CYBERPI_KEY_` で始まるマクロの論理和）
 * @retval true  成功した。
 * @retval false 送り直しても I2C の転送に失敗した。
 * \~
 * @hwtested
 */
extern bool	cyberpi_buttons(uint16_t *keys);

/**
 * \~english
 * @brief Set the color of one RGB LED.
 *
 * @param[in] idx LED number, 0 to #CYBERPI_NUM_LED - 1. The range is not checked.
 * @param[in] r   Red, 0 to 255.
 * @param[in] g   Green, 0 to 255.
 * @param[in] b   Blue, 0 to 255.
 * @retval true  Success.
 * @retval false The I2C transfer failed even after retries.
 * \~japanese
 * @brief RGB LED を 1 個設定する
 *
 * @param[in] idx LED の番号。0〜 #CYBERPI_NUM_LED - 1。範囲は検査しない
 * @param[in] r   赤（0〜255）
 * @param[in] g   緑（0〜255）
 * @param[in] b   青（0〜255）
 * @retval true  成功した。
 * @retval false 送り直しても I2C の転送に失敗した。
 * \~
 * @hwtested
 */
extern bool	cyberpi_led(int idx, uint8_t r, uint8_t g, uint8_t b);

/**
 * \~english
 * @brief Switch the control lines of the LCD.
 *
 * Used by cyberpi_lcd.c. Applications can use it to switch the backlight. Nothing is sent when the level does not change.
 *
 * @param[in] mask OR of #CYBERPI_LCD_DC, #CYBERPI_LCD_RESET and #CYBERPI_LCD_BL.
 * @param[in] on   true: H. false: L.
 * @retval true  Success.
 * @retval false The I2C transfer failed even after retries.
 * \~japanese
 * @brief LCD の制御線を切り替える
 *
 * cyberpi_lcd.c が使う。アプリケーションからは，バックライトを点けたり消したりするのに使える。値が変わらないときは何も送らない。
 *
 * @param[in] mask #CYBERPI_LCD_DC, #CYBERPI_LCD_RESET, #CYBERPI_LCD_BL の論理和
 * @param[in] on   true: H。false: L
 * @retval true  成功した。
 * @retval false 送り直しても I2C の転送に失敗した。
 * \~
 * @hwtested
 */
extern bool	cyberpi_lcd_ctrl(uint8_t mask, bool on);

/**
 * \~english
 * @brief Switch the amplifier of the speaker.
 *
 * cyberpi_spk_start() and cyberpi_spk_stop() call this function.
 *
 * @param[in] on true: on. false: off.
 * @retval true  Success.
 * @retval false The I2C transfer failed even after retries.
 * \~japanese
 * @brief スピーカーのアンプを入れる・切る
 *
 * cyberpi_spk_start() と cyberpi_spk_stop() の中で呼ばれる。
 *
 * @param[in] on true: 入れる。false: 切る
 * @retval true  成功した。
 * @retval false 送り直しても I2C の転送に失敗した。
 * \~
 * @hwtested
 */
extern bool	cyberpi_amp(bool on);

/** @} */

#endif /* CYBERPI_BOARD_H */
