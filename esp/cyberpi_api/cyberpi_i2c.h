/**
 * @file
 * \~english
 * @brief Software I2C master for devices with 8-bit registers (built on cyberpi_port.h).
 * \~japanese
 * @brief ソフトウェア I2C マスタ（8 ビットレジスタの読み書き。cyberpi_port.h の上）
 */
#ifndef CYBERPI_I2C_H
#define CYBERPI_I2C_H

#include <stdbool.h>
#include <stdint.h>

/**
 * \~english  @defgroup cyberpi_i2c I2C register access
 * \~japanese @defgroup cyberpi_i2c I2C のレジスタの読み書き
 * \~
 * @ingroup cyberpi_low
 * \~english
 * Used by the drivers of the expanders, the motion sensor and the microphone.
 * \~japanese
 * エキスパンダ，モーションセンサー，マイクのドライバが使う。
 * \~
 * @{
 */

/** \~english  @brief Number of attempts made in one call.
 *  \~japanese @brief 1 回の呼出しで試す回数 */
#define CYBERPI_I2C_TRIES	3

/**
 * \~english
 * @brief Initialize the bus.
 *
 * If a device is still holding SDA after an interrupted transfer, clocks are sent to make it let go.
 * cyberpi_board_init() calls this function.
 * \~japanese
 * @brief バスを初期化する
 *
 * 途中で切れた転送のために SDA を握ったままの相手が居れば，クロックを送って放させる。
 * cyberpi_board_init() の中で呼ばれる。
 * \~
 * @hwtested
 */
extern void	cyberpi_i2c_init(void);

/**
 * \~english
 * @brief Write one register.
 *
 * @param[in] addr 7-bit I2C address of the device.
 * @param[in] reg  Register number.
 * @param[in] val  Value to write.
 * @retval true  Success.
 * @retval false No ACK even after retries, or SCL stayed at L.
 * \~japanese
 * @brief レジスタを 1 個書く
 *
 * @param[in] addr 相手の I2C アドレス（7 ビット）
 * @param[in] reg  レジスタの番号
 * @param[in] val  書く値
 * @retval true  成功した。
 * @retval false 送り直しても ACK が無いか，SCL が L のまま戻らない。
 * \~
 * @hwtested
 */
extern bool	cyberpi_i2c_write(uint8_t addr, uint8_t reg, uint8_t val);

/**
 * \~english
 * @brief Read one register.
 *
 * @param[in] addr 7-bit I2C address of the device.
 * @param[in] reg  Register number.
 * @param[out] val  Value read.
 * @retval true  Success.
 * @retval false No ACK even after retries, or SCL stayed at L.
 * \~japanese
 * @brief レジスタを 1 個読む
 *
 * @param[in] addr 相手の I2C アドレス（7 ビット）
 * @param[in] reg  レジスタの番号
 * @param[out] val  読んだ値
 * @retval true  成功した。
 * @retval false 送り直しても ACK が無いか，SCL が L のまま戻らない。
 * \~
 * @hwtested
 */
extern bool	cyberpi_i2c_read(uint8_t addr, uint8_t reg, uint8_t *val);

/**
 * \~english
 * @brief Read consecutive registers in one transfer.
 *
 * Use this only with devices that advance the register number automatically. The AW9523B expander does not.
 *
 * @param[in] addr 7-bit I2C address of the device.
 * @param[in] reg  First register number.
 * @param[out] buf  Buffer of at least @p len bytes.
 * @param[in] len  Number of bytes to read.
 * @retval true  Success.
 * @retval false No ACK even after retries, or SCL stayed at L. The contents of @p buf are undefined.
 * \~japanese
 * @brief 続けて並んだレジスタを 1 回の転送で読む
 *
 * 番号が自動で進む相手だけに使う。エキスパンダの AW9523B は進まない。
 *
 * @param[in] addr 相手の I2C アドレス（7 ビット）
 * @param[in] reg  最初のレジスタの番号
 * @param[out] buf  @p len バイト以上の領域
 * @param[in] len  読むバイト数
 * @retval true  成功した。
 * @retval false 送り直しても ACK が無いか，SCL が L のまま戻らない。@p buf の内容は決まらない。
 * \~
 * @hwtested
 */
extern bool	cyberpi_i2c_read_n(uint8_t addr, uint8_t reg, uint8_t *buf, int len);

/** @} */

#endif /* CYBERPI_I2C_H */
