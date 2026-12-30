/*
 *  CyberPi の液晶（ST7735 系、128x128、RGB565）
 *
 *  D/C 線が I2C エキスパンダの先に在るので，M5GFX の Bus_SPI（GPIO レジスタで
 *  D/C を振る）は使えない。命令 1 個ごとに I2C 転送が 2 回要るため，なるべく
 *  1 つの矩形にまとめて描くこと。
 */
#ifndef CYBERPI_LCD_DRIVER_H
#define CYBERPI_LCD_DRIVER_H

#include <stdbool.h>
#include <stdint.h>

#define CYBERPI_LCD_W		128
#define CYBERPI_LCD_H		128
#define CYBERPI_CHAR_W		6
#define CYBERPI_CHAR_H		8

extern bool	cyberpi_lcd_init(void);		/* 黒で塗ってから点灯する */
extern bool	cyberpi_lcd_fill(int x, int y, int w, int h, uint16_t color);
extern bool	cyberpi_lcd_image(int x, int y, int w, int h, const uint16_t *px);
/* cols x rows 文字の格子（cells は行優先，NUL 終端なし）を 1 つの矩形として描く */
extern bool	cyberpi_lcd_text(int x, int y, const char *cells, int cols, int rows,
							uint16_t fg, uint16_t bg);

#endif /* CYBERPI_LCD_DRIVER_H */
