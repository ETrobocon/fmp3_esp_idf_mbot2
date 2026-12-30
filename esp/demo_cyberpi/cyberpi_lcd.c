/*
 *  CyberPi の液晶。説明は cyberpi_lcd.h。
 */
#include <stddef.h>
#include "cyberpi_lcd.h"
#include "cyberpi_board.h"
#include "cyberpi_port.h"

/* 5x7 ASCII フォント（BSD、Adafruit。M5GFX サブモジュールの原本を無改変で使う） */
#define PROGMEM
#include "lgfx/Fonts/glcdfont.h"

/* パネルの原点は液晶コントローラのメモリの (3, 2) に在る */
#define X_OFFSET	3
#define Y_OFFSET	2

#define CMD_SWRESET	0x01U
#define CMD_SLPOUT	0x11U
#define CMD_NORON	0x13U
#define CMD_INVOFF	0x20U
#define CMD_DISPON	0x29U
#define CMD_CASET	0x2AU
#define CMD_RASET	0x2BU
#define CMD_RAMWR	0x2CU
#define CMD_MADCTL	0x36U
#define CMD_COLMOD	0x3AU

typedef struct {
	uint8_t	cmd;
	uint8_t	len;
	uint8_t	delay_ms;
	uint8_t	data[16];
} lcd_cmd_t;

/* 電源・ガンマの設定値は Makeblock 公式ライブラリがこのパネルに送る値と同じ */
static const lcd_cmd_t init_cmds[] = {
	{ CMD_SWRESET, 0, 120, { 0 } },
	{ CMD_SLPOUT, 0, 120, { 0 } },
	{ 0xB1U, 3, 0, { 0x01, 0x2C, 0x2D } },						/* FRMCTR1 */
	{ 0xB2U, 3, 0, { 0x01, 0x2C, 0x2D } },						/* FRMCTR2 */
	{ 0xB3U, 6, 0, { 0x01, 0x2C, 0x2D, 0x01, 0x2C, 0x2D } },	/* FRMCTR3 */
	{ 0xB4U, 1, 0, { 0x07 } },									/* INVCTR */
	{ 0xC0U, 3, 0, { 0xA2, 0x02, 0x84 } },						/* PWCTR1 */
	{ 0xC1U, 1, 0, { 0xC5 } },									/* PWCTR2 */
	{ 0xC2U, 2, 0, { 0x0A, 0x00 } },							/* PWCTR3 */
	{ 0xC3U, 2, 0, { 0x8A, 0x2A } },							/* PWCTR4 */
	{ 0xC4U, 2, 0, { 0x8A, 0xEE } },							/* PWCTR5 */
	{ 0xC5U, 1, 0, { 0x0E } },									/* VMCTR1 */
	{ CMD_INVOFF, 0, 0, { 0 } },
	{ CMD_MADCTL, 1, 0, { 0xA8 } },								/* MY|MV|BGR */
	{ CMD_COLMOD, 1, 0, { 0x05 } },								/* RGB565 */
	{ 0xE0U, 16, 0, { 0x02, 0x1C, 0x07, 0x12, 0x37, 0x32, 0x29, 0x2D,
					  0x29, 0x25, 0x2B, 0x39, 0x00, 0x01, 0x03, 0x10 } },
	{ 0xE1U, 16, 0, { 0x03, 0x1D, 0x07, 0x06, 0x2E, 0x2C, 0x29, 0x2D,
					  0x2E, 0x2E, 0x37, 0x3F, 0x00, 0x00, 0x02, 0x10 } },
	{ CMD_NORON, 0, 10, { 0 } },
	{ CMD_DISPON, 0, 100, { 0 } },
};

/* 1 行分の画素（送る順＝上位バイトが先） */
static uint8_t	line[CYBERPI_LCD_W * 2];

static inline void
put_px(int i, uint16_t c)
{
	line[2 * i] = (uint8_t) (c >> 8);
	line[2 * i + 1] = (uint8_t) c;
}

static bool
command(uint8_t cmd, const uint8_t *data, int len)
{
	if (!cyberpi_lcd_ctrl(CYBERPI_LCD_DC, false)) {
		return false;
	}
	cyberpi_port_spi_write(&cmd, 1);
	if (len > 0) {
		if (!cyberpi_lcd_ctrl(CYBERPI_LCD_DC, true)) {
			return false;
		}
		cyberpi_port_spi_write(data, len);
	}
	return true;
}

/* 書込み先の矩形を決め，画素を送れる状態にする。画面からはみ出す矩形は断る */
static bool
window(int x, int y, int w, int h)
{
	uint8_t	ca[4], ra[4];

	if (x < 0 || y < 0 || w <= 0 || h <= 0
			|| x + w > CYBERPI_LCD_W || y + h > CYBERPI_LCD_H) {
		return false;
	}
	ca[0] = 0U;
	ca[1] = (uint8_t) (x + X_OFFSET);
	ca[2] = 0U;
	ca[3] = (uint8_t) (x + w - 1 + X_OFFSET);
	ra[0] = 0U;
	ra[1] = (uint8_t) (y + Y_OFFSET);
	ra[2] = 0U;
	ra[3] = (uint8_t) (y + h - 1 + Y_OFFSET);
	return command(CMD_CASET, ca, 4)
		&& command(CMD_RASET, ra, 4)
		&& command(CMD_RAMWR, NULL, 0)
		&& cyberpi_lcd_ctrl(CYBERPI_LCD_DC, true);
}

bool
cyberpi_lcd_init(void)
{
	unsigned int	i;

	if (!cyberpi_lcd_ctrl(CYBERPI_LCD_BL | CYBERPI_LCD_RESET, false)) {
		return false;
	}
	cyberpi_port_delay_ms(50U);
	if (!cyberpi_lcd_ctrl(CYBERPI_LCD_RESET, true)) {
		return false;
	}
	cyberpi_port_delay_ms(120U);
	for (i = 0U; i < sizeof(init_cmds) / sizeof(init_cmds[0]); i++) {
		if (!command(init_cmds[i].cmd, init_cmds[i].data, init_cmds[i].len)) {
			return false;
		}
		if (init_cmds[i].delay_ms != 0U) {
			cyberpi_port_delay_ms(init_cmds[i].delay_ms);
		}
	}
	return cyberpi_lcd_fill(0, 0, CYBERPI_LCD_W, CYBERPI_LCD_H, 0U)
		&& cyberpi_lcd_ctrl(CYBERPI_LCD_BL, true);
}

bool
cyberpi_lcd_fill(int x, int y, int w, int h, uint16_t color)
{
	int		i;

	if (!window(x, y, w, h)) {
		return false;
	}
	for (i = 0; i < w; i++) {
		put_px(i, color);
	}
	for (i = 0; i < h; i++) {
		cyberpi_port_spi_write(line, w * 2);
	}
	return true;
}

bool
cyberpi_lcd_image(int x, int y, int w, int h, const uint16_t *px)
{
	int		i, j;

	if (!window(x, y, w, h)) {
		return false;
	}
	for (j = 0; j < h; j++) {
		for (i = 0; i < w; i++) {
			put_px(i, *px++);
		}
		cyberpi_port_spi_write(line, w * 2);
	}
	return true;
}

bool
cyberpi_lcd_text(int x, int y, const char *cells, int cols, int rows,
				 uint16_t fg, uint16_t bg)
{
	const unsigned char	*glyph;
	int					r, dy, c, dx, i;

	if (!window(x, y, cols * CYBERPI_CHAR_W, rows * CYBERPI_CHAR_H)) {
		return false;
	}
	for (r = 0; r < rows; r++) {
		for (dy = 0; dy < CYBERPI_CHAR_H; dy++) {
			i = 0;
			for (c = 0; c < cols; c++) {
				/*  1 文字 5 バイト，1 バイトが縦 1 列（ビット 0 が上） */
				glyph = &font[(unsigned char) cells[r * cols + c] * 5];
				for (dx = 0; dx < CYBERPI_CHAR_W - 1; dx++) {
					put_px(i++, (glyph[dx] >> dy) & 1 ? fg : bg);
				}
				put_px(i++, bg);
			}
			cyberpi_port_spi_write(line, cols * CYBERPI_CHAR_W * 2);
		}
	}
	return true;
}
