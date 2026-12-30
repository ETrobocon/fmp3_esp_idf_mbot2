/*
 *  CyberPi sample1 デモ：表示タスク
 *
 *  sample1 と logtask はシリアルポート 2（仮想コンソール esp/console）を使う。
 *  本タスク（PRC1）がその出力を液晶の上 14 行に映し，下 2 行にコマンド選択
 *  （cmd_picker.h）を出す。同じ出力は USB シリアル（UART0，115200bps）にも流れ，
 *  PC から打った文字も sample1 へ届く。
 *
 *  試験用の定義（CMake の A1_CYBERPI_*）:
 *    DEMO_SELFTEST_KEYS        起動 2 秒後にその文字列をポート 2 へ入力する
 *    DEMO_NC_STALL_AFTER_MS    その時間のあと餌やりを止める
 *    DEMO_ALLOW_NO_BOARD       液晶・ボタンが無くても止まらない（QEMU 用）
 */
#include <kernel.h>
#include <stdint.h>
#include <string.h>
#include <t_syslog.h>
#include "syssvc/serial.h"
#include "kernel_cfg.h"
#include "target_syssvc.h"
#include "console_sio.h"
#include "term_model.h"
#include "cyberpi_board.h"
#include "cyberpi_lcd.h"
#include "cyberpi_port.h"
#include "cyberpi_sample1.h"
#include "cmd_picker.h"
#include "demo_restart_esp32.h"
#include "logo_cyp_rgb565.h"

#define COLS			(CYBERPI_LCD_W / CYBERPI_CHAR_W)		/* 21 */
#define PICKER_ROWS		2
#define TERM_ROWS		(CYBERPI_LCD_H / CYBERPI_CHAR_H - PICKER_ROWS)	/* 14 */
#define PICKER_Y		(TERM_ROWS * CYBERPI_CHAR_H)
#define COL_BLACK		0x0000U
#define COL_WHITE		0xFFFFU
#define COL_TERM_FG		0xC618U
#define COL_PICKER_BG	0x0010U		/* 紺 */
#define COL_CURSOR_BG	0xFFE0U		/* 黄 */
#define LOGO_SHOW_MS	3000U
#define BOARD_CHECK_MS	1000U		/* エキスパンダの健康診断と LED の点滅の周期 */
#define BOARD_FAIL_LIMIT	3		/* 失敗がこの回数続いたら RWDT に任せる */
#define LED_LEVEL		8U			/* 0-255。眩しいので暗く */
#define UART_PORTID		1

static char		term_cells[COLS * TERM_ROWS];
static term_t	term;
static picker_t	picker;
static bool		board_ok = true;	/* DEMO_ALLOW_NO_BOARD のときだけ false になりうる */

/*
 *  続行できない失敗: 餌やりをやめて RWDT のリセットを待つ（黒画面のまま餌を与え続けない）
 */
static void
give_up(const char *what)
{
#ifdef DEMO_ALLOW_NO_BOARD
	const char	*p = "CYPDEMO failed (DEMO_ALLOW_NO_BOARD): ";
#else /* DEMO_ALLOW_NO_BOARD */
	const char	*p = "CYPDEMO failed; waiting for the watchdog reset: ";
#endif /* DEMO_ALLOW_NO_BOARD */

	/*  syslog はこのタスクが UART へ写すので，ここで止まると出ない。直接書く。 */
	while (*p != '\0') {
		target_fput_log(*p++);
	}
	while (*what != '\0') {
		target_fput_log(*what++);
	}
	target_fput_log('\n');
#ifdef DEMO_ALLOW_NO_BOARD
	/*  ここから戻る。表示とボタンを使わずに続ける（nc_stall だけは呼出し側で止まる） */
	board_ok = false;
#else /* DEMO_ALLOW_NO_BOARD */
	for (;;) {
		dly_tsk(1000000U);
	}
#endif /* DEMO_ALLOW_NO_BOARD */
}

static void
lcd_ok(bool ok)
{
	if (!ok) {
		give_up("lcd");
	}
}

/* 1 行を中央に出す（ロゴ画面） */
static void
draw_centered(int y, const char *s)
{
	int		n = (int) strlen(s);

	if (n > COLS) {
		n = COLS;
	}
	if (n > 0) {
		lcd_ok(cyberpi_lcd_text((CYBERPI_LCD_W - n * CYBERPI_CHAR_W) / 2, y,
								s, n, 1, COL_BLACK, COL_WHITE));
	}
}

static void
show_logo(void)
{
	int		y = (CYBERPI_LCD_H - LOGO_CYP_H) / 2 - 16;

	lcd_ok(cyberpi_lcd_fill(0, 0, CYBERPI_LCD_W, CYBERPI_LCD_H, COL_WHITE));
	lcd_ok(cyberpi_lcd_image((CYBERPI_LCD_W - LOGO_CYP_W) / 2, y,
							 LOGO_CYP_W, LOGO_CYP_H, logo_cyp_rgb565));
	draw_centered(y + LOGO_CYP_H + 12, "FMP3 on CyberPi");
	draw_centered(y + LOGO_CYP_H + 28, demo_reset_reason_str());
}

static void
draw_picker(void)
{
	char		cells[COLS * PICKER_ROWS];
	const char	*desc = picker_desc(picker.index);
	char		c = picker_char(picker.index);
	int			i;

	memset(cells, ' ', sizeof(cells));
	for (i = 0; i < COLS; i++) {
		cells[i] = picker_char(picker.index - COLS / 2 + i);
	}
	for (i = 0; i < COLS && desc[i] != '\0'; i++) {
		cells[COLS + i] = desc[i];
	}
	lcd_ok(cyberpi_lcd_text(0, PICKER_Y, cells, COLS, PICKER_ROWS,
							COL_WHITE, COL_PICKER_BG));
	lcd_ok(cyberpi_lcd_text(COLS / 2 * CYBERPI_CHAR_W, PICKER_Y, &c, 1, 1,
							COL_BLACK, COL_CURSOR_BG));
}

/* 描き直す行を，連続する行ごとに 1 つの矩形にして送る */
static void
draw_term_dirty(void)
{
	uint32_t	mask;
	bool		scrolled;
	int			r, n;

	if (!board_ok || !term_take_dirty(&term, &mask, &scrolled)) {
		return;
	}
	for (r = 0; r < TERM_ROWS; r += n) {
		for (n = 0; r + n < TERM_ROWS && (mask & (1U << (r + n))) != 0U; n++) {
		}
		if (n == 0) {
			n = 1;
			continue;
		}
		lcd_ok(cyberpi_lcd_text(0, r * CYBERPI_CHAR_H, term_row(&term, r), COLS, n,
								COL_TERM_FG, COL_BLACK));
	}
}

static void
tee_and_feed_term(void)
{
	char	buf[128];
	int		n, i;

	while ((n = console_pop_output(buf, (int) sizeof(buf))) > 0) {
		for (i = 0; i < n; i++) {
			/*  serial.c が '\n' の前に付けた '\r' は target_fput_log も付ける */
			if (buf[i] != '\r') {
				target_fput_log(buf[i]);
			}
			term_putc(&term, buf[i]);
		}
	}
}

/* PC から UART0 に届いた文字を sample1 へ渡す */
static void
handle_uart(void)
{
	T_SERIAL_RPOR	rpor;
	char			c;

	while (serial_ref_por(UART_PORTID, &rpor) == E_OK && rpor.reacnt > 0U) {
		if (serial_rea_dat(UART_PORTID, &c, 1U) != 1) {
			break;
		}
		(void) console_push_input(c);
	}
}

static void
handle_buttons(uint16_t keys)
{
	int		before = picker.index;
	int		c = picker_step(&picker, keys, DEMO_PERIOD_MS);

	if (c != 0) {
		(void) console_push_input((char) c);
	}
	if (picker.index != before) {
		draw_picker();
	}
}

void
demo_task(EXINF exinf)
{
	uint32_t	check_elapsed = 0U;
	int			fail = 0;
	bool		led_on = false;
	uint16_t	keys;
#ifdef DEMO_NC_STALL_AFTER_MS
	uint32_t	stall_elapsed = 0U;
#endif /* DEMO_NC_STALL_AFTER_MS */
#ifdef DEMO_SELFTEST_KEYS
	uint32_t	elapsed = 0U;
	bool		keys_sent = false;
#endif /* DEMO_SELFTEST_KEYS */

	(void) exinf;
	/*  初期化より前に RWDT を起動する。失敗したら餌やりをやめて RWDT に任せる。 */
	demo_wdt_start(DEMO_WDT_TIMEOUT_MS);
	syslog(LOG_NOTICE, "CYPDEMO boot: %s", demo_reset_reason_str());
	cyberpi_port_init();
	if (!cyberpi_board_init()) {
		give_up("I/O expander");
	}
	else {
		lcd_ok(cyberpi_lcd_init());
	}
	/*  受信だけに使う。送信は tee_and_feed_term() が直接書く */
	if (serial_opn_por(UART_PORTID) == E_OK) {
		(void) serial_ctl_por(UART_PORTID, IOCTL_NULL);
	}
	demo_wdt_feed();
	if (board_ok) {
		show_logo();
		dly_tsk(LOGO_SHOW_MS * 1000U);
	}

	term_init(&term, term_cells, COLS, TERM_ROWS);
	picker_init(&picker);
	if (board_ok) {
		lcd_ok(cyberpi_lcd_fill(0, 0, CYBERPI_LCD_W, CYBERPI_LCD_H, COL_BLACK));
		draw_picker();
	}

	for (;;) {
#ifdef DEMO_NC_STALL_AFTER_MS
		if (stall_elapsed >= (uint32_t) DEMO_NC_STALL_AFTER_MS) {
			give_up("nc_stall");
			for (;;) {
				dly_tsk(1000000U);
			}
		}
		stall_elapsed += DEMO_PERIOD_MS;
#endif /* DEMO_NC_STALL_AFTER_MS */
		demo_wdt_feed();
		console_service();
		tee_and_feed_term();
		draw_term_dirty();
		handle_uart();
		if (board_ok) {
			/*
			 *  I2C が通らない，またはエキスパンダだけがリセットされて設定が
			 *  消えた状態が続いたら，RWDT で全体を初期化からやり直す。
			 */
			if (cyberpi_buttons(&keys)) {
				handle_buttons(keys);
			}
			check_elapsed += DEMO_PERIOD_MS;
			if (check_elapsed >= BOARD_CHECK_MS) {
				check_elapsed = 0U;
				led_on = !led_on;
				if (cyberpi_board_check()
						&& cyberpi_led(0, 0U, led_on ? LED_LEVEL : 0U, 0U)) {
					fail = 0;
				}
				else if (++fail >= BOARD_FAIL_LIMIT) {
					give_up("I/O expander at runtime");
				}
			}
		}
#ifdef DEMO_SELFTEST_KEYS
		if (!keys_sent && elapsed >= 2000U) {
			const char	*k = DEMO_SELFTEST_KEYS;
			while (*k != '\0') {
				(void) console_push_input(*k++);
			}
			keys_sent = true;
			syslog(LOG_NOTICE, "CYPDEMO selftest keys pushed");
		}
		elapsed += DEMO_PERIOD_MS;
#endif /* DEMO_SELFTEST_KEYS */
		dly_tsk(DEMO_PERIOD_MS * 1000U);
	}
}
