/*
 *  CyberPi の I/O エキスパンダ 2 個（AW9523B）に載る機能
 *    0x58: ボタン・ジョイスティック，LCD の D/C・RESET・バックライト，アンプの許可
 *    0x5B: RGB LED 5 個（LED 駆動モード）
 */
#ifndef CYBERPI_BOARD_H
#define CYBERPI_BOARD_H

#include <stdbool.h>
#include <stdint.h>

/* cyberpi_buttons() のビット（押している間 1）。並びはエキスパンダの入力ピン順 */
#define CYBERPI_KEY_LEFT	(1U << 0)
#define CYBERPI_KEY_UP		(1U << 1)
#define CYBERPI_KEY_RIGHT	(1U << 2)
#define CYBERPI_KEY_CENTER	(1U << 3)
#define CYBERPI_KEY_DOWN	(1U << 4)
#define CYBERPI_KEY_B		(1U << 5)
#define CYBERPI_KEY_A		(1U << 6)
#define CYBERPI_KEY_MENU	(1U << 8)
#define CYBERPI_KEY_ALL		0x017FU

/* cyberpi_lcd_ctrl() のビット（0x58 のポート 1） */
#define CYBERPI_LCD_DC		(1U << 4)
#define CYBERPI_LCD_RESET	(1U << 5)	/* L でリセット */
#define CYBERPI_LCD_BL		(1U << 7)

#define CYBERPI_NUM_LED		5

extern bool	cyberpi_board_init(void);
/* エキスパンダが生きていて設定も残っているか（片方だけリセットされた等を見つける） */
extern bool	cyberpi_board_check(void);
extern bool	cyberpi_buttons(uint16_t *keys);
extern bool	cyberpi_led(int idx, uint8_t r, uint8_t g, uint8_t b);
extern bool	cyberpi_lcd_ctrl(uint8_t mask, bool on);
extern bool	cyberpi_amp(bool on);		/* スピーカーのアンプ */

#endif /* CYBERPI_BOARD_H */
