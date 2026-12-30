/*
 *  CyberPi のスピーカー・マイク確認アプリ
 *
 *  液晶にマイクの音量を出し続ける。
 *    A  4 つの高さの音を順に鳴らし，マイクで拾えたかを周波数ごとに調べる
 *    B  2 秒録音して再生する
 *
 *  USB シリアル（UART0，115200bps）からは 1 行ずつ命令を受ける。
 *    c                    A と同じ
 *    n                    A と同じ測定を，アンプを切って行う（音が空気を伝わっていることの対照）
 *    r                    B と同じ
 *    t <Hz> <ms> <音量>   音を鳴らす（100〜4000Hz，3000ms まで，音量 1〜127）
 *    m <回数>             マイクの音量を 0.1 秒ごとに出す（1〜100 回）
 *    v <音量>             A と B の音量（1〜127。はじめは 16）
 *    x                    マイクの生の値を左右 16 個ずつ出す
 */
#include <kernel.h>
#include <stdbool.h>
#include <stdint.h>
#include <t_syslog.h>
#include "syssvc/serial.h"
#include "kernel_cfg.h"
#include "target_syssvc.h"
#include "audio_dsp.h"
#include "cyberpi_audio.h"
#include "audio_check.h"
#include "cyberpi_board.h"
#include "cyberpi_lcd.h"
#include "cyberpi_port.h"
#include "demo_restart_esp32.h"

#define PORTID			1
#define COLS			(CYBERPI_LCD_W / CYBERPI_CHAR_W)		/* 21 */
#define BLOCK			CYBERPI_AUDIO_BLOCK
#define RATE			CYBERPI_AUDIO_RATE

#define WINDOW			1600	/* 0.1 秒。10Hz の倍数の成分を正確に分けられる */
#define SETTLE_BLOCKS	25		/* 鳴らし始めてから測るまで（0.2 秒） */
#define RECORD_BLOCKS	250		/* 2 秒 */
#define DEFAULT_VOLUME	16		/* 32 では，マイクの入力が振り切れる */
#define MIN_PEAK		1000	/* 再生でこれより小さい音は持ち上げない（雑音が大きくなる） */
/* 合格: 静かなときの 8 倍以上で，ほかの高さの成分の 4 倍以上 */
#define PASS_OVER_QUIET	8
#define PASS_OVER_OTHER	4

static const uint32_t	tone_hz[] = { 500U, 1000U, 2000U, 3000U };
#define NUM_TONE		((int) (sizeof(tone_hz) / sizeof(tone_hz[0])))

static int16_t	record[RECORD_BLOCKS * BLOCK];
static int32_t	volume = DEFAULT_VOLUME;
static uint16_t	keys_prev, keys_hit;
static bool		board_ok;

static void
put(const char *s)
{
	uint_t	n = 0U;

	while (s[n] != '\0') {
		n++;
	}
	(void) serial_wri_dat(PORTID, s, n);
}

static char *
append(char *p, const char *s)
{
	while (*s != '\0') {
		*p++ = *s++;
	}
	*p = '\0';
	return p;
}

/* 0 以上の数を幅 width に右詰めで書く */
static char *
append_num(char *p, int32_t v, int width)
{
	char	buf[12];
	int		i = 11;

	buf[i] = '\0';
	do {
		buf[--i] = (char) ('0' + v % 10);
		v /= 10;
	} while (v != 0);
	while (11 - i < width) {
		buf[--i] = ' ';
	}
	return append(p, &buf[i]);
}

static void
lcd_row(int row, const char *s)
{
	char	cells[COLS];
	int		i;

	for (i = 0; i < COLS; i++) {
		cells[i] = (*s != '\0') ? *s++ : ' ';
	}
	if (board_ok) {
		(void) cyberpi_lcd_text(0, row * CYBERPI_CHAR_H, cells, COLS, 1, 0xFFFFU, 0x0000U);
	}
}

static void
show(int row, const char *s)
{
	lcd_row(row, s);
	put(s);
	put("\n");
}

/* n 個（BLOCK 単位で）読み，はじめの n 個を s に入れる。左チャネルだけ使う */
static bool
capture(int16_t *s, int n)
{
	int16_t		b[BLOCK];
	uint16_t	keys;
	int			i, k;

	for (i = 0; i < n; i += BLOCK) {
		if (!cyberpi_mic_read(b, NULL)) {
			return false;
		}
		for (k = 0; k < BLOCK && i + k < n; k++) {
			s[i + k] = b[k];
		}
		if (cyberpi_buttons(&keys)) {
			keys_hit |= (uint16_t) (keys & ~keys_prev);
			keys_prev = keys;
		}
	}
	return true;
}

typedef struct {
	uint32_t	phase, step;
	int32_t		volume;
} tone_t;

static bool
tone_write(tone_t *t)
{
	int8_t	b[BLOCK];
	int		i;

	for (i = 0; i < BLOCK; i++) {
		b[i] = (int8_t) (audio_sin((uint16_t) (t->phase >> 16)) * t->volume / 32767);
		t->phase += t->step;
	}
	return cyberpi_spk_write(b);
}

static bool
play_tone(uint32_t hz, uint32_t ms, int32_t vol)
{
	tone_t	t = { 0U, audio_step(hz, RATE), vol };
	int		n = (int) (ms * (RATE / 1000U) / BLOCK) + 1;
	bool	ok;

	ok = cyberpi_spk_start();
	while (ok && n-- > 0) {
		demo_wdt_feed();
		ok = tone_write(&t);
	}
	cyberpi_spk_stop();
	return ok;
}

/* 鳴らしながら録る。hz が 0 なら鳴らさない */
static bool
play_and_capture(uint32_t hz, int16_t *s)
{
	tone_t	t = { 0U, audio_step(hz, RATE), (hz != 0U) ? volume : 0 };
	int16_t	b[BLOCK];
	int		i, k, n = 0;

	for (i = 0; i < SETTLE_BLOCKS; i++) {
		if (!tone_write(&t)) {
			return false;
		}
	}
	cyberpi_mic_flush();
	while (n < WINDOW) {
		if (!tone_write(&t) || !cyberpi_mic_read(b, NULL)) {
			return false;
		}
		for (k = 0; k < BLOCK && n < WINDOW; k++) {
			s[n++] = b[k];
		}
	}
	return true;
}

static void
self_check(bool amp)
{
	int32_t	quiet[NUM_TONE], level, other, v;
	char	line[64], *p;
	int		i, k, pass = 0;
	bool	ok;

	show(5, amp ? "tone check" : "tone check (amp off)");
	/*  音量の自動調整が入っていると大きさを比べられない */
	ok = cyberpi_mic_start(false) && cyberpi_spk_start() && cyberpi_amp(amp)
			&& play_and_capture(0U, record);
	for (i = 0; ok && i < NUM_TONE; i++) {
		quiet[i] = audio_tone_level(record, WINDOW, tone_hz[i], RATE);
	}
	show(6, "   Hz quiet  tone oth");
	for (i = 0; ok && i < NUM_TONE; i++) {
		demo_wdt_feed();
		ok = play_and_capture(tone_hz[i], record);
		level = audio_tone_level(record, WINDOW, tone_hz[i], RATE);
		for (other = 0, k = 0; k < NUM_TONE; k++) {
			v = (k != i) ? audio_tone_level(record, WINDOW, tone_hz[k], RATE) : 0;
			other = (v > other) ? v : other;
		}
		p = append_num(line, (int32_t) tone_hz[i], 5);
		p = append_num(p, quiet[i], 5);
		p = append_num(p, level, 6);
		p = append_num(p, other, 5);
		show(7 + i, line);
		if (level >= PASS_OVER_QUIET * (quiet[i] + 1) && level >= PASS_OVER_OTHER * other) {
			pass++;
		}
	}
	cyberpi_spk_stop();
	if (!ok) {
		show(11, "audio error");
	}
	else {
		p = append_num(line, pass, 1);
		(void) append(p, "/4 tones heard");
		show(11, line);
	}
	(void) cyberpi_mic_start(true);
}

static void
record_and_play(void)
{
	int8_t	b[BLOCK];
	char	line[32];
	int32_t	peak, v;
	int		i, k;
	bool	ok;

	show(13, "recording: speak now");
	cyberpi_mic_flush();
	demo_wdt_feed();
	ok = capture(record, RECORD_BLOCKS * BLOCK);
	demo_wdt_feed();
	peak = audio_peak(record, RECORD_BLOCKS * BLOCK);
	(void) append_num(append(line, "playing: peak "), peak, 1);
	show(13, line);
	peak = (peak < MIN_PEAK) ? MIN_PEAK : peak;
	ok = ok && cyberpi_spk_start();
	for (i = 0; ok && i < RECORD_BLOCKS; i++) {
		demo_wdt_feed();
		for (k = 0; k < BLOCK; k++) {
			/*  いちばん大きいところが音量いっぱいになるようにそろえる */
			v = record[i * BLOCK + k] * volume / peak;
			b[k] = (int8_t) ((v > 127) ? 127 : (v < -127) ? -127 : v);
		}
		ok = cyberpi_spk_write(b);
	}
	cyberpi_spk_stop();
	show(13, ok ? "played" : "audio error");
	cyberpi_mic_flush();
}

/* 音量の行と棒を書き換える */
static void
show_level(void)
{
	char	line[32];
	int32_t	rms = audio_rms(record, WINDOW);
	int32_t	i;

	(void) append_num(append(line, "mic rms"), rms, 6);
	lcd_row(3, line);
	/*  2 倍ごとに 1 目盛 */
	for (i = 0; i < COLS && (rms >> i) != 0; i++) {
		line[i] = '#';
	}
	line[i] = '\0';
	lcd_row(4, line);
}

static void
cmd_mic(int32_t n)
{
	char	line[48], *p;

	cyberpi_mic_flush();
	while (n-- > 0) {
		demo_wdt_feed();
		if (!capture(record, WINDOW)) {
			put("no data\n");
			return;
		}
		p = append_num(append(line, "rms"), audio_rms(record, WINDOW), 6);
		p = append_num(append(p, " peak"), audio_peak(record, WINDOW), 6);
		(void) append(p, "\n");
		put(line);
	}
}

/* 左右のチャネルの始めの 16 個（配線と形式の確認用） */
static void
cmd_raw(void)
{
	static const char	hex[] = "0123456789ABCDEF";
	int16_t				ch[2][BLOCK];
	int					c, i, k;
	char				s[6] = " 0000";

	cyberpi_mic_flush();
	if (!cyberpi_mic_read(ch[0], ch[1])) {
		put("no data\n");
		return;
	}
	for (c = 0; c < 2; c++) {
		put((c == 0) ? "L:" : "R:");
		for (i = 0; i < 16; i++) {
			for (k = 0; k < 4; k++) {
				s[1 + k] = hex[((uint16_t) ch[c][i] >> (12 - 4 * k)) & 0xFU];
			}
			put(s);
		}
		put("\n");
	}
}

/* 空白で区切られた正の数を読む。無ければ 0 */
static int32_t
next_num(const char **pp)
{
	const char	*p = *pp;
	int32_t		v = 0;

	while (*p == ' ') {
		p++;
	}
	for (; *p >= '0' && *p <= '9' && v < 100000; p++) {
		v = v * 10 + (*p - '0');
	}
	*pp = p;
	return v;
}

static void
execute(const char *line)
{
	const char	*p = line + 1;
	int32_t		a = (line[0] != '\0') ? next_num(&p) : 0, ms, vol;

	switch (line[0]) {
	case '\0':
		return;
	case 'c':
	case 'n':
		self_check(line[0] == 'c');
		break;
	case 'r':
		record_and_play();
		break;
	case 'x':
		cmd_raw();
		break;
	case 't':
		ms = next_num(&p);
		vol = next_num(&p);
		if (a < 100 || a > 4000 || ms < 1 || ms > 3000 || vol < 1 || vol > 127) {
			put("usage: t <100..4000 Hz> <1..3000 ms> <1..127>\n");
		}
		else if (!play_tone((uint32_t) a, (uint32_t) ms, vol)) {
			put("audio error\n");
		}
		break;
	case 'm':
		if (a >= 1 && a <= 100) {
			cmd_mic(a);
		}
		else {
			put("usage: m <1..100>\n");
		}
		break;
	case 'v':
		if (a >= 1 && a <= 127) {
			volume = a;
		}
		else {
			put("usage: v <1..127>\n");
		}
		break;
	default:
		put("commands: c / n / r / t <Hz> <ms> <volume> / m <n> / v <volume> / x\n");
		break;
	}
	put("ok\n");
}

void
audio_task(EXINF exinf)
{
	static char		line[64];
	T_SERIAL_RPOR	rpor;
	uint_t			n = 0U;
	bool			mic_ok;
	char			c;

	(void) exinf;
	demo_wdt_start(DEMO_WDT_TIMEOUT_MS);
	(void) serial_opn_por(PORTID);		/* ログタスクが先に開いていれば E_OBJ でよい */
	(void) serial_ctl_por(PORTID, IOCTL_CRLF | IOCTL_FCSND);
	put("CyberPi audio check: ");
	put(demo_reset_reason_str());
	put("\n");
	cyberpi_port_init();
	board_ok = cyberpi_board_init() && cyberpi_lcd_init()
				&& cyberpi_lcd_fill(0, 0, CYBERPI_LCD_W, CYBERPI_LCD_H, 0x0000U);
	if (!board_ok) {
		put("no LCD/buttons\n");
	}
	show(0, "CyberPi audio check");
	show(1, "A:tones  B:rec+play");
	mic_ok = cyberpi_mic_start(true);
	if (!mic_ok) {
		show(3, "microphone not found");
	}

	for (;;) {
		demo_wdt_feed();
		if (mic_ok && capture(record, WINDOW)) {
			show_level();
		}
		else {
			(void) dly_tsk(100000U);
		}
		if ((keys_hit & CYBERPI_KEY_A) != 0U) {
			self_check(true);
		}
		else if ((keys_hit & CYBERPI_KEY_B) != 0U) {
			record_and_play();
		}
		keys_hit = 0U;
		while (serial_ref_por(PORTID, &rpor) == E_OK && rpor.reacnt > 0U
				&& serial_rea_dat(PORTID, &c, 1U) == 1) {
			if (c == '\r' || c == '\n') {
				line[n] = '\0';
				n = 0U;
				execute(line);
			}
			else if (n < sizeof(line) - 1U) {
				line[n++] = c;
			}
		}
	}
}
