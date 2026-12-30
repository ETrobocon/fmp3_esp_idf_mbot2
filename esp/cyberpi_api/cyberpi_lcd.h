/**
 * @file
 * \~english
 * @brief LCD of CyberPi (ST7735 family, 128x128, RGB565).
 *
 * The D/C line is behind an I2C expander, so Bus_SPI of M5GFX, which drives D/C with a GPIO register, cannot be used.
 * \~japanese
 * @brief CyberPi の液晶（ST7735 系，128x128，RGB565）
 *
 * D/C 線が I2C エキスパンダの先に在るので，GPIO レジスタで D/C を振る M5GFX の Bus_SPI は使えない。
 */
#ifndef CYBERPI_LCD_DRIVER_H
#define CYBERPI_LCD_DRIVER_H

#include <stdbool.h>
#include <stdint.h>

/**
 * \~english  @defgroup cyberpi_lcd LCD
 * \~japanese @defgroup cyberpi_lcd 液晶
 * \~
 * @ingroup cyberpi
 * \~english
 * Colors are RGB565: 5 bits of red, 6 bits of green and 5 bits of blue, from the upper bits.
 * Every LCD command needs two I2C transfers for the D/C line, so drawing one large rectangle is much faster than drawing many small ones.
 * \~japanese
 * 色は RGB565（上位から赤 5 ビット，緑 6 ビット，青 5 ビット）で表す。
 * 命令 1 個ごとに D/C のための I2C 転送が 2 回要るので，なるべく 1 つの矩形にまとめて描くこと。
 * \~
 * @{
 */

/** \~english  @brief Width of the screen in pixels.
 *  \~japanese @brief 画面の幅（画素） */
#define CYBERPI_LCD_W		128
/** \~english  @brief Height of the screen in pixels.
 *  \~japanese @brief 画面の高さ（画素） */
#define CYBERPI_LCD_H		128
/** \~english  @brief Width of a character in pixels, including the space.
 *  \~japanese @brief 1 文字の幅（画素。すき間を含む） */
#define CYBERPI_CHAR_W		6
/** \~english  @brief Height of a character in pixels.
 *  \~japanese @brief 1 文字の高さ（画素） */
#define CYBERPI_CHAR_H		8

/**
 * \~english
 * @brief Initialize the LCD, fill it with black and turn on the backlight.
 *
 * Call cyberpi_board_init() first.
 *
 * @retval true  Success.
 * @retval false An I2C transfer failed.
 * \~japanese
 * @brief 液晶を初期化し，黒で塗ってから点灯する
 *
 * 先に cyberpi_board_init() を済ませておく。
 *
 * @retval true  成功した。
 * @retval false I2C の転送に失敗した。
 * \~
 * @hwtested
 */
extern bool	cyberpi_lcd_init(void);

/**
 * \~english
 * @brief Fill a rectangle with one color.
 *
 * @param[in] x     Left edge (0 is the left of the screen).
 * @param[in] y     Top edge (0 is the top of the screen).
 * @param[in] w     Width in pixels.
 * @param[in] h     Height in pixels.
 * @param[in] color Color (RGB565).
 * @retval true  Success.
 * @retval false The rectangle does not fit on the screen, or an I2C transfer failed.
 * \~japanese
 * @brief 矩形を 1 色で塗る
 *
 * @param[in] x     左端（画面の左が 0）
 * @param[in] y     上端（画面の上が 0）
 * @param[in] w     幅（画素）
 * @param[in] h     高さ（画素）
 * @param[in] color 色（RGB565）
 * @retval true  成功した。
 * @retval false 矩形が画面からはみ出すか，I2C の転送に失敗した。
 * \~
 * @hwtested
 */
extern bool	cyberpi_lcd_fill(int x, int y, int w, int h, uint16_t color);

/**
 * \~english
 * @brief Draw an image.
 *
 * @param[in] x  Left edge (0 is the left of the screen).
 * @param[in] y  Top edge (0 is the top of the screen).
 * @param[in] w  Width in pixels.
 * @param[in] h  Height in pixels.
 * @param[in] px @p w x @p h pixels (RGB565), row by row from the top left.
 * @retval true  Success.
 * @retval false The rectangle does not fit on the screen, or an I2C transfer failed.
 * \~japanese
 * @brief 画像を描く
 *
 * @param[in] x  左端（画面の左が 0）
 * @param[in] y  上端（画面の上が 0）
 * @param[in] w  幅（画素）
 * @param[in] h  高さ（画素）
 * @param[in] px @p w x @p h 個の画素（RGB565）。左上から 1 行ずつ並べる
 * @retval true  成功した。
 * @retval false 矩形が画面からはみ出すか，I2C の転送に失敗した。
 * \~
 * @hwtested
 */
extern bool	cyberpi_lcd_image(int x, int y, int w, int h, const uint16_t *px);

/**
 * \~english
 * @brief Draw a grid of characters as one rectangle.
 *
 * @param[in] x     Left edge (0 is the left of the screen).
 * @param[in] y     Top edge (0 is the top of the screen).
 * @param[in] cells @p cols x @p rows ASCII characters, row by row. No terminating NUL is needed.
 * @param[in] cols  Number of characters in a row.
 * @param[in] rows  Number of rows.
 * @param[in] fg    Color of the characters (RGB565).
 * @param[in] bg    Color of the background (RGB565).
 * @retval true  Success.
 * @retval false The rectangle does not fit on the screen, or an I2C transfer failed.
 * \~japanese
 * @brief 文字の格子を 1 つの矩形として描く
 *
 * @param[in] x     左端（画面の左が 0）
 * @param[in] y     上端（画面の上が 0）
 * @param[in] cells @p cols x @p rows 個の ASCII 文字。1 行ずつ並べる。終端の NUL は要らない
 * @param[in] cols  1 行の文字数
 * @param[in] rows  行数
 * @param[in] fg    文字の色（RGB565）
 * @param[in] bg    背景の色（RGB565）
 * @retval true  成功した。
 * @retval false 矩形が画面からはみ出すか，I2C の転送に失敗した。
 * \~
 * @hwtested
 */
extern bool	cyberpi_lcd_text(int x, int y, const char *cells, int cols, int rows,
							uint16_t fg, uint16_t bg);

/** @} */

#endif /* CYBERPI_LCD_DRIVER_H */
