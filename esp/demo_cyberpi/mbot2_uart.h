/*
 *  CyberPi の拡張ポートの UART 2 系統（mBot2 Shield と mBuild モジュールがつながる）
 *
 *    バス 1 = UART1（TX=GPIO23 RX=GPIO22）   バス 2 = UART2（TX=GPIO15 RX=GPIO21）
 *  どちらも 921600bps 8N1。mBot2 Shield と，その先の mBuild モジュールはバス 2 に居る
 *  （バス 1 の速度は未確認。相手がつながっていなかった）。割込みを使わずポーリングで
 *  読むので，応答を待つ間は受信 FIFO（128 バイト＝約 1.4ms 分）があふれないように呼び
 *  続けること。待っていない間にあふれた分は捨てられ，次の F0 から読み直す。
 *  排他はしない（使うタスクは 1 つ）。
 *  レジスタに触れるのは mbot2_uart.c だけで，ホストの試験では偽物に差し替える。
 */
#ifndef MBOT2_UART_H
#define MBOT2_UART_H

#include <stdbool.h>
#include <stdint.h>

#define MBOT2_NUM_BUS	2

extern void	mbot2_uart_init(void);
extern void	mbot2_uart_write(int bus, const uint8_t *data, int len);
extern int	mbot2_uart_read(int bus);		/* 1 バイト。無ければ -1 */
/* 受信線が外から H に駆動されているか（一時的に内蔵プルダウンに替えて読む） */
extern bool	mbot2_uart_rx_driven(int bus);
extern void	mbot2_uart_wait_ms(uint32_t ms);	/* タスクを待たせる */

#endif /* MBOT2_UART_H */
