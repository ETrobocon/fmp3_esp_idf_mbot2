/**
 * @file
 * \~english
 * @brief Hardware access layer of CyberPi (Makeblock, ESP32-WROVER-B).
 *
 * Only cyberpi_port.c touches the ESP32 registers for the I2C bus and the LCD.
 * The I2C, expander and LCD code (cyberpi_i2c.c, cyberpi_board.c, cyberpi_lcd.c) uses only these functions, so it can be unit-tested on a host with a fake (esp/console/test).
 * \~japanese
 * @brief CyberPi（Makeblock，ESP32-WROVER-B）のハードウェア接点
 *
 * I2C と LCD のために ESP32 のレジスタに触れるのは cyberpi_port.c だけにする。
 * I2C・エキスパンダ・LCD の手順（cyberpi_i2c.c，cyberpi_board.c，cyberpi_lcd.c）はこの口だけを使うので，ホストの偽物に差し替えて単体テストできる（esp/console/test）。
 */
#ifndef CYBERPI_PORT_H
#define CYBERPI_PORT_H

#include <stdbool.h>
#include <stdint.h>

/**
 * \~english  @defgroup cyberpi_port Initialization and waiting
 * \~japanese @defgroup cyberpi_port 初期化と待ち
 * \~
 * @ingroup cyberpi
 * \~english
 * An application normally uses only cyberpi_port_init() and cyberpi_port_delay_ms().
 * No function does any locking. Call them all from one task.
 * \~japanese
 * アプリケーションが使うのは，ふつう cyberpi_port_init() と cyberpi_port_delay_ms() だけである。
 * どの関数も排他をしない。呼ぶタスクは 1 つだけにすること。
 * \~
 * @{
 */

/**
 * \~english
 * @brief Initialize the GPIOs and SPI2.
 *
 * Call this first, before any other function of the CyberPi main unit.
 * \~japanese
 * @brief GPIO と SPI2 を初期化する
 *
 * CyberPi 本体の機能のうち，最初に呼ぶ。
 * \~
 * @hwtested
 */
extern void	cyberpi_port_init(void);

/**
 * \~english
 * @brief Make the calling task wait.
 *
 * @param[in] ms Time to wait (ms).
 * \~japanese
 * @brief 呼び出したタスクを待たせる
 *
 * @param[in] ms 待つ時間（ms）
 * \~
 * @hwtested
 */
extern void	cyberpi_port_delay_ms(uint32_t ms);

/** @} */

/**
 * \~english  @defgroup cyberpi_port_bus I2C lines and SPI
 * \~japanese @defgroup cyberpi_port_bus I2C の線と SPI
 * \~
 * @ingroup cyberpi_low
 * \~english
 * Used by cyberpi_i2c.c and cyberpi_lcd.c.
 * The I2C lines are open drain: releasing a line lets the pull-up bring it to H.
 * \~japanese
 * cyberpi_i2c.c と cyberpi_lcd.c が使う。
 * I2C の 2 本はオープンドレインで，放すとプルアップで H になる。
 * \~
 * @{
 */

/**
 * \~english
 * @brief Drive the I2C data line (SDA).
 *
 * @param[in] release true: release the line (H). false: pull it to L.
 * \~japanese
 * @brief I2C のデータ線（SDA）を動かす
 *
 * @param[in] release true: 放す（H）。false: L にする
 * \~
 * @hwtested
 */
extern void	cyberpi_port_sda(bool release);

/**
 * \~english
 * @brief Drive the I2C clock line (SCL).
 *
 * @param[in] release true: release the line (H). false: pull it to L.
 * \~japanese
 * @brief I2C のクロック線（SCL）を動かす
 *
 * @param[in] release true: 放す（H）。false: L にする
 * \~
 * @hwtested
 */
extern void	cyberpi_port_scl(bool release);

/**
 * \~english
 * @brief Read the level of SDA.
 *
 * @retval true  H
 * @retval false L
 * \~japanese
 * @brief SDA の電圧を読む
 *
 * @retval true  H
 * @retval false L
 * \~
 * @hwtested
 */
extern bool	cyberpi_port_sda_in(void);

/**
 * \~english
 * @brief Read the level of SCL.
 *
 * @retval true  H
 * @retval false L (a device may be stretching the clock)
 * \~japanese
 * @brief SCL の電圧を読む
 *
 * @retval true  H
 * @retval false L（相手がクロックを引き延ばしていることもある）
 * \~
 * @hwtested
 */
extern bool	cyberpi_port_scl_in(void);

/**
 * \~english
 * @brief Wait for about half an I2C clock period.
 * \~japanese
 * @brief I2C クロックの約半周期だけ待つ
 * \~
 * @hwtested
 */
extern void	cyberpi_port_i2c_wait(void);

/**
 * \~english
 * @brief Send data to the LCD over SPI.
 *
 * Returns after everything has been sent, so the D/C line may be changed immediately afterwards.
 *
 * @param[in] data Bytes to send.
 * @param[in] len  Number of bytes.
 * \~japanese
 * @brief LCD へ SPI で送る
 *
 * 送り終えてから戻るので，直後に D/C を変えてよい。
 *
 * @param[in] data 送るバイト列
 * @param[in] len  バイト数
 * \~
 * @hwtested
 */
extern void	cyberpi_port_spi_write(const uint8_t *data, int len);

/** @} */

#endif /* CYBERPI_PORT_H */
