/*
 *  CyberPi の I/O エキスパンダ。説明は cyberpi_board.h。
 */
#include "cyberpi_board.h"
#include "cyberpi_i2c.h"
#include "cyberpi_port.h"

#define AW_IO			0x58U
#define AW_LED			0x5BU

#define REG_IN0			0x00U
#define REG_IN1			0x01U
#define REG_OUT1		0x03U
#define REG_CFG0		0x04U	/* 1 = 入力 */
#define REG_CFG1		0x05U
#define REG_ID			0x10U
#define REG_CTRL		0x11U
#define REG_MODE0		0x12U	/* 1 = GPIO，0 = LED 駆動 */
#define REG_MODE1		0x13U
#define REG_DIM0		0x20U
#define REG_RESET		0x7FU

#define AW9523B_ID		0x23U

/* 0x58 のポート 0 は全部ボタン，ポート 1 はビット 0（Menu）だけが入力 */
#define IO_CFG0			0xFFU
#define IO_CFG1			0x01U
#define OUT1_AMP		(1U << 3)
#define IO_MODE1		0xF9U	/* P1_1・P1_2 は LED 駆動（公式ライブラリと同じ） */

/* 0x58 のポート 1 の出力値。0 = LCD リセット中・消灯・アンプ停止 */
static uint8_t	out1;

static bool
aw_reset(uint8_t addr)
{
	uint8_t	id = 0U;

	if (!cyberpi_i2c_write(addr, REG_RESET, 0U)) {
		return false;
	}
	cyberpi_port_delay_ms(10U);
	return cyberpi_i2c_read(addr, REG_ID, &id) && id == AW9523B_ID;
}

bool
cyberpi_board_init(void)
{
	int		i;

	cyberpi_i2c_init();
	if (!aw_reset(AW_LED)
			|| !cyberpi_i2c_write(AW_LED, REG_CTRL, 0U)
			|| !cyberpi_i2c_write(AW_LED, REG_MODE0, 0U)
			|| !cyberpi_i2c_write(AW_LED, REG_MODE1, 0U)) {
		return false;
	}
	for (i = 0; i < CYBERPI_NUM_LED; i++) {
		if (!cyberpi_led(i, 0U, 0U, 0U)) {
			return false;
		}
	}
	/*  出力値を決めてから出力に切り替える */
	out1 = 0U;
	return aw_reset(AW_IO)
		&& cyberpi_i2c_write(AW_IO, REG_OUT1, out1)
		&& cyberpi_i2c_write(AW_IO, REG_CTRL, 0U)
		&& cyberpi_i2c_write(AW_IO, REG_MODE0, 0xFFU)
		&& cyberpi_i2c_write(AW_IO, REG_MODE1, IO_MODE1)
		&& cyberpi_i2c_write(AW_IO, REG_CFG0, IO_CFG0)
		&& cyberpi_i2c_write(AW_IO, REG_CFG1, IO_CFG1);
}

bool
cyberpi_board_check(void)
{
	uint8_t	cfg0 = 0U, out = 0U;

	/*  リセット後の CFG0 は 0（全部出力）なので，設定が消えれば必ず食い違う */
	return cyberpi_i2c_read(AW_IO, REG_CFG0, &cfg0) && cfg0 == IO_CFG0
		&& cyberpi_i2c_read(AW_IO, REG_OUT1, &out) && out == out1;
}

bool
cyberpi_buttons(uint16_t *keys)
{
	uint8_t	in0, in1;

	/*  AW9523B は読出しで番地が進まないので 1 本ずつ読む */
	if (!cyberpi_i2c_read(AW_IO, REG_IN0, &in0)
			|| !cyberpi_i2c_read(AW_IO, REG_IN1, &in1)) {
		return false;
	}
	*keys = (uint16_t) (~((uint32_t) in0 | ((uint32_t) in1 << 8)) & CYBERPI_KEY_ALL);
	return true;
}

bool
cyberpi_led(int idx, uint8_t r, uint8_t g, uint8_t b)
{
	uint8_t	reg = (uint8_t) (REG_DIM0 + 3 * idx);

	return cyberpi_i2c_write(AW_LED, reg, r)
		&& cyberpi_i2c_write(AW_LED, (uint8_t) (reg + 1U), g)
		&& cyberpi_i2c_write(AW_LED, (uint8_t) (reg + 2U), b);
}

bool
cyberpi_lcd_ctrl(uint8_t mask, bool on)
{
	uint8_t	next = on ? (uint8_t) (out1 | mask) : (uint8_t) (out1 & ~mask);

	/*  D/C は I2C 越しで遅いので，変わらないときは送らない */
	if (next == out1) {
		return true;
	}
	if (!cyberpi_i2c_write(AW_IO, REG_OUT1, next)) {
		return false;
	}
	out1 = next;
	return true;
}

bool
cyberpi_amp(bool on)
{
	return cyberpi_lcd_ctrl(OUT1_AMP, on);
}
