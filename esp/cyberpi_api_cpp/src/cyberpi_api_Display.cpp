/*
 *  ディスプレイ。説明は Display.h。
 *
 *  液晶を n×n のマスに分けて描く（画素は 5×5，文字は字数に合わせる）。今のマスの明るさを覚えておき，
 *  変わったマスだけを塗るので，スクロールしても全体を描き直さない。
 *
 *  fillRect() などで自由に描いたら cells を 0 にして，次にマスで描くときに全体を消させる。
 */
#include "Display.h"
#include "internal.h"

/* 5x7 ASCII フォント（BSD、Adafruit。cyberpi_lcd.c と同じ M5GFX の原本） */
#define PROGMEM
#include "lgfx/Fonts/glcdfont.h"

using namespace cyberpi_api;
using namespace cyberpi;

#define PIXELS		5
#define FONT_W		5
#define FONT_H		8
#define CHAR_W		(FONT_W + 1)		/* 1 文字の幅（すき間を含む） */
#define MAX_CELLS	18					/* 3 文字（"-99"）が入る */
#define SCROLL_N	8

static Display::EOrientation	orientation = Display::EOrientation::TOP;
static int						cells;						/* 今の n（0: まだ描いていない） */
static uint8_t					shown[MAX_CELLS][MAX_CELLS];	/* 液晶の向きでの明るさ（%） */

/*  マスの数を変える。変わるときは全体を消す */
static bool
set_cells(int n)
{
	Lock	lock(EBus::HUB);

	if (!lcdOk) {
		return false;
	}
	if (cells == n) {
		return true;
	}
	if (!cyberpi_lcd_fill(0, 0, CYBERPI_LCD_W, CYBERPI_LCD_H, 0U)) {
		return false;
	}
	cells = n;
	for (int i = 0; i < MAX_CELLS * MAX_CELLS; i++) {
		shown[i / MAX_CELLS][i % MAX_CELLS] = 0U;
	}
	return true;
}

/*  r 行 c 列（上にする辺から見た位置）のマスを塗る。排他は 1 マスごとにして，ほかのタスクを待たせない */
static bool
put(int r, int c, int brightness)
{
	Lock	lock(EBus::HUB);

	if (r >= cells || c >= cells) {
		return true;			/* 描いている間に，ほかのタスクが分け方を変えた */
	}
	int		n = cells, y = r, x = c, size = CYBERPI_LCD_W / n, margin = (CYBERPI_LCD_W - size * n) / 2;

	switch (orientation) {
	case Display::EOrientation::RIGHT:
		y = c;
		x = n - 1 - r;
		break;
	case Display::EOrientation::LEFT:
		y = n - 1 - c;
		x = r;
		break;
	case Display::EOrientation::BOTTOM:
		y = n - 1 - r;
		x = n - 1 - c;
		break;
	default:
		break;
	}
	brightness = clamp(brightness, 0, 100);
	if (shown[y][x] == brightness) {
		return true;
	}
	uint32_t	g = static_cast<uint32_t>(brightness) * 63U / 100U;		/* 6 ビットの灰色 */
	uint16_t	color = static_cast<uint16_t>(((g >> 1) << 11) | (g << 5) | (g >> 1));
	int			gap = (n == PIXELS) ? 1 : 0;		/* 画素は 1 個ずつ離して見せる */

	if (!cyberpi_lcd_fill(margin + x * size + gap, margin + y * size + gap, size - 2 * gap, size - 2 * gap, color)) {
		return false;
	}
	shown[y][x] = static_cast<uint8_t>(brightness);
	return true;
}

/*  文字列の x 列目の縦 8 点（ビット 0 が上）。文字列の外は空白 */
static uint8_t
column(const char *text, int len, int x)
{
	if (x < 0 || x >= len * CHAR_W || x % CHAR_W == FONT_W) {
		return 0U;
	}
	return font[static_cast<unsigned char>(text[x / CHAR_W]) * FONT_W + x % CHAR_W];
}

/*  n×n のマスに，左端を文字列の first 列目にして描く */
static void
draw_text(const char *text, int len, int n, int first)
{
	int		top = (n - FONT_H) / 2;
	bool	ok = set_cells(n);

	for (int r = 0; ok && r < n; r++) {
		for (int c = 0; ok && c < n; c++) {
			int		y = r - top;

			ok = put(r, c, (y >= 0 && y < FONT_H && ((column(text, len, first + c) >> y) & 1U) != 0U) ? 100 : 0);
		}
	}
	(void) check(ok);
}

/*  1〜3 文字を，できるだけ大きく中央に描く */
static void
draw_center(const char *text, int len)
{
	int		n = (len == 1) ? 8 : len * CHAR_W;

	draw_text(text, len, n, -((n - (len * CHAR_W - 1)) / 2));
}

static int
length(const char *text)
{
	int		len = 0;

	while (text[len] != '\0') {
		len++;
	}
	return len;
}

static void
wait_ms(uint32_t ms)
{
	(void) dly_tsk(ms * 1000U);
}

void
Display::setOrientation(EOrientation up)
{
	Lock	lock(EBus::HUB);

	orientation = up;
}

void
Display::off()
{
	Lock	lock(EBus::HUB);

	cells = 0;
	(void) check(set_cells(PIXELS));
}

void
Display::setOnePixel(uint8_t row, uint8_t column, uint8_t brightness)
{
	if (row < PIXELS && column < PIXELS) {
		(void) check(set_cells(PIXELS) && put(row, column, brightness));
	}
}

void
Display::setImage(uint8_t *image)
{
	bool	ok = set_cells(PIXELS);

	for (int i = 0; ok && i < PIXELS * PIXELS; i++) {
		ok = put(i / PIXELS, i % PIXELS, image[i]);
	}
	(void) check(ok);
}

void
Display::showNumber(const int8_t num)
{
	char	s[4];
	int		n = 0, v = (num < 0) ? -num : num;

	if (v > 99) {
		showChar((num > 0) ? '>' : '<');
		return;
	}
	if (num < 0) {
		s[n++] = '-';
	}
	if (v >= 10) {
		s[n++] = static_cast<char>('0' + v / 10);
	}
	s[n++] = static_cast<char>('0' + v % 10);
	draw_center(s, n);
}

void
Display::showChar(const char c)
{
	draw_center(&c, 1);
}

void
Display::showText(const char *text, uint32_t on, uint32_t off)
{
	for (; *text != '\0'; text++) {
		showChar(*text);
		wait_ms(on);
		/*  同じ文字が続いても分かるように消す。最後は必ず消す */
		if (off > 0U || text[1] == '\0') {
			showChar(' ');
			wait_ms(off);
		}
	}
}

void
Display::scrollText(const char *text, uint32_t delay)
{
	int		len = length(text);

	/*  右端の外から入り，左端の外へ抜けるまで */
	for (int first = 1 - SCROLL_N; first <= len * CHAR_W; first++) {
		draw_text(text, len, SCROLL_N, first);
		wait_ms(delay);
	}
}

/*
 *  好きな位置に描く
 */
static_assert(Display::WIDTH == CYBERPI_LCD_W && Display::HEIGHT == CYBERPI_LCD_H
				&& Display::WIDTH == Display::HEIGHT, "LCD");
static_assert(Display::CHAR_WIDTH == CYBERPI_CHAR_W && Display::CHAR_HEIGHT == CYBERPI_CHAR_H, "font");

#define LAST		(CYBERPI_LCD_W - 1)
#define BUF_ROWS	16

typedef struct {
	int		x, y, w, h;
} rect_t;

static bool
fits(const rect_t &r)
{
	return r.x >= 0 && r.y >= 0 && r.w > 0 && r.h > 0
		&& r.w <= CYBERPI_LCD_W - r.x && r.h <= CYBERPI_LCD_H - r.y;
}

/*  上にする辺から見た矩形を，液晶の向きに直す */
static rect_t
to_lcd(const rect_t &r)
{
	switch (orientation) {
	case Display::EOrientation::RIGHT:
		return { CYBERPI_LCD_W - r.y - r.h, r.x, r.h, r.w };
	case Display::EOrientation::LEFT:
		return { r.y, CYBERPI_LCD_H - r.x - r.w, r.h, r.w };
	case Display::EOrientation::BOTTOM:
		return { CYBERPI_LCD_W - r.x - r.w, CYBERPI_LCD_H - r.y - r.h, r.w, r.h };
	default:
		return r;
	}
}

/*  矩形 r を，pixel(列, 行) の色で描く。列と行は r の左上から数える。HUB を排他して呼ぶ */
template <typename F>
static bool
draw_turned(const rect_t &r, F pixel)
{
	static uint16_t	buf[CYBERPI_LCD_W * BUF_ROWS];
	const rect_t	d = to_lcd(r);

	for (int top = 0; top < d.h; top += BUF_ROWS) {
		int			rows = (d.h - top < BUF_ROWS) ? d.h - top : BUF_ROWS;
		uint16_t	*p = buf;

		for (int y = d.y + top; y < d.y + top + rows; y++) {
			for (int x = d.x; x < d.x + d.w; x++) {
				int		c = x, l = y;

				if (orientation == Display::EOrientation::RIGHT) {
					c = y;
					l = LAST - x;
				}
				else if (orientation == Display::EOrientation::LEFT) {
					c = LAST - y;
					l = x;
				}
				else if (orientation == Display::EOrientation::BOTTOM) {
					c = LAST - x;
					l = LAST - y;
				}
				*p++ = pixel(c - r.x, l - r.y);
			}
		}
		if (!cyberpi_lcd_image(d.x, d.y + top, d.w, rows, buf)) {
			return false;
		}
	}
	return true;
}

bool
Display::fillRect(int x, int y, int w, int h, uint16_t color)
{
	const rect_t	r = { x, y, w, h };
	Lock			lock(EBus::HUB);

	if (!lcdOk || !fits(r)) {
		return false;
	}
	const rect_t	d = to_lcd(r);

	cells = 0;
	return check(cyberpi_lcd_fill(d.x, d.y, d.w, d.h, color));
}

bool
Display::drawImage(int x, int y, int w, int h, const uint16_t *pixels)
{
	const rect_t	r = { x, y, w, h };
	Lock			lock(EBus::HUB);

	if (!lcdOk || !fits(r)) {
		return false;
	}
	cells = 0;
	if (orientation == EOrientation::TOP) {
		return check(cyberpi_lcd_image(x, y, w, h, pixels));
	}
	return check(draw_turned(r, [=](int c, int l) { return pixels[l * w + c]; }));
}

bool
Display::drawText(int x, int y, const char *cell, int cols, int rows, uint16_t fg, uint16_t bg)
{
	/*  先に数を確かめて，掛け算があふれないようにする */
	if (cols < 1 || cols > WIDTH / CHAR_WIDTH || rows < 1 || rows > HEIGHT / CHAR_HEIGHT) {
		return false;
	}
	const rect_t	r = { x, y, cols * CHAR_WIDTH, rows * CHAR_HEIGHT };
	Lock			lock(EBus::HUB);

	if (!lcdOk || !fits(r)) {
		return false;
	}
	cells = 0;
	if (orientation == EOrientation::TOP) {
		return check(cyberpi_lcd_text(x, y, cell, cols, rows, fg, bg));
	}
	return check(draw_turned(r, [=](int c, int l) {
		uint8_t	bits = column(&cell[l / CHAR_HEIGHT * cols], cols, c);

		return ((bits >> (l % CHAR_HEIGHT)) & 1U) != 0U ? fg : bg;
	}));
}

bool
Display::drawText(int x, int y, const char *text, uint16_t fg, uint16_t bg)
{
	int		len = length(text);

	return len == 0 || drawText(x, y, text, len, 1, fg, bg);
}

bool
Display::hasError() const
{
	return !lcdOk;
}
