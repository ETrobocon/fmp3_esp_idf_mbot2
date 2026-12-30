/**
 * @file
 * \~english
 * @brief Two UARTs on the expansion connector of CyberPi, to which the mBot2 Shield and the mBuild modules are connected.
 *
 * Only mbot2_uart.c touches the registers. The host tests replace it with a fake.
 * \~japanese
 * @brief CyberPi の拡張ポートの UART 2 系統（mBot2 Shield と mBuild モジュールがつながる）
 *
 * レジスタに触れるのは mbot2_uart.c だけで，ホストの試験では偽物に差し替える。
 */
#ifndef MBOT2_UART_H
#define MBOT2_UART_H

#include <stdbool.h>
#include <stdint.h>

/**
 * \~english  @defgroup mbot2_uart UART and waiting
 * \~japanese @defgroup mbot2_uart UART と待ち
 * \~
 * @ingroup mbot2
 * \~english
 * | Bus | UART | TX | RX |
 * |---|---|---|---|
 * | 0 | UART1 | GPIO23 | GPIO22 |
 * | 1 | UART2 | GPIO15 | GPIO21 |
 *
 * Both run at 921600 bps, 8N1. The mBot2 Shield and the mBuild modules behind it are on UART2.
 * The speed of UART1 has not been confirmed, because nothing was connected to it.
 *
 * Reception is polled without interrupts. While waiting for a reply, keep reading so that the receive FIFO (128 bytes, about 1.4 ms) does not overflow.
 * Bytes that overflow at other times are lost, and reading starts again from the next F0.
 * No locking is done. Only one task may use these functions.
 *
 * An application normally uses only mbot2_uart_init() and mbot2_uart_wait_ms().
 * \~japanese
 * | バス | UART | TX | RX |
 * |---|---|---|---|
 * | 0 | UART1 | GPIO23 | GPIO22 |
 * | 1 | UART2 | GPIO15 | GPIO21 |
 *
 * どちらも 921600bps 8N1。mBot2 Shield と，その先の mBuild モジュールは UART2 に居る。
 * UART1 の速度は未確認（相手がつながっていなかった）。
 *
 * 割込みを使わずポーリングで読むので，応答を待つ間は受信 FIFO（128 バイト＝約 1.4ms 分）があふれないように呼び続けること。
 * 待っていない間にあふれた分は捨てられ，次の F0 から読み直す。
 * 排他はしない（使うタスクは 1 つ）。
 *
 * アプリケーションが使うのは，ふつう mbot2_uart_init() と mbot2_uart_wait_ms() だけである。
 * \~
 * @{
 */

/** \~english  @brief Number of buses.
 *  \~japanese @brief バスの数 */
#define MBOT2_NUM_BUS	2

/**
 * \~english
 * @brief Initialize both UARTs.
 *
 * Call this before any other `mbot2_` function.
 * \~japanese
 * @brief UART を 2 つとも初期化する
 *
 * ほかの `mbot2_` で始まる関数より先に呼ぶ。
 * \~
 * @hwtested
 */
extern void	mbot2_uart_init(void);

/**
 * \~english
 * @brief Send bytes.
 *
 * Returns when the last byte has been put in the transmit FIFO.
 *
 * @param[in] bus  Bus number, 0 (UART1) or 1 (UART2). The range is not checked.
 * @param[in] data Bytes to send.
 * @param[in] len  Number of bytes.
 * \~japanese
 * @brief バイト列を送る
 *
 * 最後のバイトを送信 FIFO に入れたところで戻る。
 *
 * @param[in] bus  バスの番号。0（UART1）か 1（UART2）。範囲は検査しない
 * @param[in] data 送るバイト列
 * @param[in] len  バイト数
 * \~
 * @hwtested
 */
extern void	mbot2_uart_write(int bus, const uint8_t *data, int len);

/**
 * \~english
 * @brief Read one byte.
 *
 * @param[in] bus Bus number, 0 (UART1) or 1 (UART2). The range is not checked.
 * @return Received byte (0 to 255), or -1 if nothing has arrived.
 * \~japanese
 * @brief 1 バイト読む
 *
 * @param[in] bus バスの番号。0（UART1）か 1（UART2）。範囲は検査しない
 * @return 受信したバイト（0〜255）。無ければ -1
 * \~
 * @hwtested
 */
extern int	mbot2_uart_read(int bus);

/**
 * \~english
 * @brief Check whether the receive line is driven to H from outside.
 *
 * The line is read while the internal pull-up is replaced with a pull-down for 1 ms.
 *
 * @param[in] bus Bus number, 0 (UART1) or 1 (UART2). The range is not checked.
 * @retval true  Driven to H: something is connected.
 * @retval false Not driven to H.
 * \~japanese
 * @brief 受信線が外から H に駆動されているか調べる
 *
 * 1ms の間だけ内蔵プルアップをプルダウンに替えて読む。
 *
 * @param[in] bus バスの番号。0（UART1）か 1（UART2）。範囲は検査しない
 * @retval true  H に駆動されている（相手がつながっている）
 * @retval false 駆動されていない
 * \~
 * @hwtested
 */
extern bool	mbot2_uart_rx_driven(int bus);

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
extern void	mbot2_uart_wait_ms(uint32_t ms);

/** @} */

#endif /* MBOT2_UART_H */
