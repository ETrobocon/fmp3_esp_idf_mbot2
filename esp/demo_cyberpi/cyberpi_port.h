/*
 *  CyberPi（Makeblock、ESP32-WROVER-B）のハードウェア接点
 *
 *  ESP32 のレジスタに触れるのは cyberpi_port.c だけにする。I2C・エキスパンダ・
 *  LCD の手順（cyberpi_i2c.c / cyberpi_board.c / cyberpi_lcd.c）はこの口だけを
 *  使うので，ホストの偽物に差し替えて単体テストできる（esp/console/test）。
 *
 *  どの関数も排他をしない。呼ぶのは表示タスク 1 つだけという約束である。
 */
#ifndef CYBERPI_PORT_H
#define CYBERPI_PORT_H

#include <stdbool.h>
#include <stdint.h>

extern void	cyberpi_port_init(void);			/* GPIO と SPI2 の初期化 */
extern void	cyberpi_port_delay_ms(uint32_t ms);	/* タスクを待たせる */

/* I2C の 2 本（オープンドレイン。true で放す＝プルアップで H） */
extern void	cyberpi_port_sda(bool release);
extern void	cyberpi_port_scl(bool release);
extern bool	cyberpi_port_sda_in(void);
extern bool	cyberpi_port_scl_in(void);
extern void	cyberpi_port_i2c_wait(void);		/* クロックの約半周期 */

/* LCD への SPI 送信。送り終えてから戻る（直後に D/C を変えてよい） */
extern void	cyberpi_port_spi_write(const uint8_t *data, int len);

#endif /* CYBERPI_PORT_H */
