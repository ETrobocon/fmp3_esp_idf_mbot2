/*
 *  mBot2 Shield のモータ確認アプリ
 *
 *  USB シリアル（UART0，115200bps）から 1 行ずつ命令を受ける。起動しただけでは回さない。
 *    p                      Shield を探す（応答の生データも出す）
 *    l                      受信線が外から H に駆動されているか（相手がつながっているか）
 *    u <回数>               超音波センサーの距離を 0.1 秒ごとに出す（1〜100 回）
 *    q <回数>               Quad RGB センサーの値を 0.1 秒ごとに出す（1〜100 回）
 *    r                      超音波センサーを再起動する
 *    g <回数>               モーションセンサーの値を 0.1 秒ごとに出す（1〜100 回）
 *    z                      角速度のずれを測り直し，yaw を 0 にする（静止させて使う）
 *    b <回数>               光センサーの明るさを 0.1 秒ごとに出す（1〜100 回。0〜4095）
 *    i                      電池電圧と両モータの角度・速度
 *    m <1|2> <rpm> <ms>     モータを指定時間だけ回し，角度と速度を出す
 *    d <左rpm> <右rpm> <ms>  両輪を同時に回す（前進が正）。時間は Shield が測って止め，
 *                           その GRACE_MS 後に CyberPi からも停止を送る
 *    s                      止める
 *    x <1|2> <16進 ...>     ペイロードをフレームにしてバスへ送り，0.3 秒間の応答を出す
 *
 *  液晶の一番上の行には光センサーの明るさ，一番下の行には超音波センサーの距離を出し続ける
 *  （走行試験の間は止まる）。
 *  走行試験をするまでは，Quad RGB センサー（車体の左から L2 L1 R1 R2）とモーションセンサーの
 *  値も出し続ける。
 *  USB を外して床で走らせるときは，CyberPi のボタンを使う。
 *    A  3 秒後に 30・45・60rpm で前進と後進を 1 秒ずつ行い，結果を液晶に出す
 *    ジョイスティックを押し込む  3 秒後に白地の黒線を追い始める。次のどれかで止まり，
 *       理由と記録を液晶に出す: B，線を見失う，4 個とも黒が続く，前方 TRACE_NEAR_MM 以内に物，
 *       センサーの応答なし，TRACE_LIMIT_S 秒
 *    B  途中でやめて止める。結果を消してセンサーの表示に戻す。z と同じことも行う
 *    MENU  ロボットアームの手動操作に入る（もう一度押すと戻る）。車輪は回らない
 *       ジョイスティックの上下で腕（S4）を上げ下げし，左右で手先（S3）を開閉する（右で閉じる）。
 *       倒している間だけ少しずつ動き，決めた範囲の端で止まる。力を抜いた後と起動後の 1 回目は，
 *       範囲の中ほど（90 度）へ一気に動く。
 *       B で両方の力を抜く
 *
 *  回しすぎないための決まり:
 *    - m は MAX_RPM・MAX_MS を超える値を受けない。時間は CyberPi 側で測るので，
 *      USB が抜けても止まる。
 *    - ライントレースは TRACE_HOLD_MS だけ回す命令を送り直し続ける。CyberPi が止まれば
 *      Shield がその時間で止める。
 *    - 起動時と m・x の最後に必ず停止を送る。タスクが固まったら RWDT で再起動し，
 *      起動時の停止で止まる。
 */
#include <kernel.h>
#include <stdbool.h>
#include <stdint.h>
#include <t_syslog.h>
#include "syssvc/serial.h"
#include "kernel_cfg.h"
#include "target_syssvc.h"
#include "arm_jog.h"
#include "cyberpi_board.h"
#include "cyberpi_imu.h"
#include "cyberpi_lcd.h"
#include "cyberpi_light.h"
#include "cyberpi_port.h"
#include "demo_restart_esp32.h"
#include "line_follow.h"
#include "mbot2_motor.h"
#include "mbot2_shield.h"
#include "mbot2_uart.h"

#define PORTID			1
#define MAX_RPM			60
#define MAX_MS			3000
#define GRACE_MS		400U
#define SAMPLE_US		100000U
#define PROBE_MS		1000U

#define COLS			(CYBERPI_LCD_W / CYBERPI_CHAR_W)		/* 21 */
#define ROWS			(CYBERPI_LCD_H / CYBERPI_CHAR_H)		/* 16 */
#define DIST_ROW		(ROWS - 1)
#define QUAD_ROW		3			/* ここから QUAD_ROWS 行 */
#define QUAD_ROWS		8
#define IMU_ROW			11			/* ここから 4 行 */
#define DIST_US			200000U
#define ARM_ROW			5
#define ARM_STEP_US		30000U		/* 1 度動かす間隔 */
#define ZERO_SAMPLES	50			/* 静止時の角速度を平均する回数（10ms ごと） */
#define ZERO_SPREAD		300			/* これ以上ばらつけば動いていると見なす（1/100 度/秒） */
#define COURSE_MS		1000U
#define COURSE_WAIT_S	3
#define COURSE_REST_MS	1000U
/* 定常の速さを測る区間（走り始めと止まり際を除く） */
#define STEADY_FROM_MS	400U
#define STEADY_TO_MS	900U

#define TRACE_LIMIT_S	60U
#define TRACE_CYCLE_US	10000U
#define TRACE_HOLD_MS	300U
#define TRACE_NEAR_MM	100
#define TRACE_NEAR_EVERY	5U		/* 距離は何周期に 1 回見るか */
#define TRACE_MAX_ERR	3		/* 続けて応答がなければ止まる回数 */

static mbot2_dev_t	shield;
static mbot2_dev_t		sonar;
static mbot2_dev_t		quad;
static bool				quad_view = true;	/* 走行試験の結果を出している間は false */
static bool				board_ok;		/* 液晶とボタンが使える */

static bool				imu_ok;
static cyberpi_imu_t	imu;			/* 最後に読んだ値（角速度はずれを引いた後） */
static int32_t			gyro_zero[3];	/* 静止しているときの角速度 */
static bool				zero_ok;		/* gyro_zero を測れた */
static int64_t			yaw;			/* z まわりの角度（1/100 度 × 10^6） */
static SYSTIM			t_imu;

static void
put(const char *s)
{
	uint_t	n = 0U;

	while (s[n] != '\0') {
		n++;
	}
	(void) serial_wri_dat(PORTID, s, n);
}

/* v を 10 進で書き，先頭を返す。buf は 12 バイト */
static char *
format_int(char *buf, int32_t v)
{
	int			i = 11;
	uint32_t	u = (v < 0) ? 0U - (uint32_t) v : (uint32_t) v;

	buf[i] = '\0';
	do {
		buf[--i] = (char) ('0' + u % 10U);
		u /= 10U;
	} while (u != 0U);
	if (v < 0) {
		buf[--i] = '-';
	}
	return &buf[i];
}

static void
put_int(int32_t v)
{
	char	buf[12];

	put(format_int(buf, v));
}

static void
put_hex(uint8_t v)
{
	static const char	hex[] = "0123456789ABCDEF";
	char				buf[4] = { ' ', hex[v >> 4], hex[v & 0xFU], '\0' };

	put(buf);
}

/* 空白で区切られた数を 1 つ読む。無ければ false */
static bool
next_num(const char **pp, int base, int32_t *val)
{
	const char	*p = *pp;
	int32_t		v = 0;
	bool		neg = false, any = false;
	int			d;

	while (*p == ' ') {
		p++;
	}
	if (*p == '-') {
		neg = true;
		p++;
	}
	for (; *p != '\0' && *p != ' '; p++) {
		if (*p >= '0' && *p <= '9') {
			d = *p - '0';
		}
		else if ((*p | 0x20) >= 'a' && (*p | 0x20) <= 'f') {
			d = (*p | 0x20) - 'a' + 10;
		}
		else {
			return false;
		}
		if (d >= base || v > 1000000) {
			return false;
		}
		v = v * base + d;
		any = true;
	}
	*pp = p;
	*val = neg ? -v : v;
	return any;
}

static uint32_t
elapsed_us(SYSTIM from)
{
	SYSTIM	now;

	(void) get_tim(&now);
	return (uint32_t) (now - from);
}

/* 両方のバスに届いたバイトをそのまま出す */
static void
dump(uint32_t ms)
{
	SYSTIM	t0;
	int		bus, c, last = -1;

	(void) get_tim(&t0);
	while (elapsed_us(t0) < ms * 1000U) {
		for (bus = 0; bus < MBOT2_NUM_BUS; bus++) {
			while ((c = mbot2_uart_read(bus)) >= 0) {
				if (bus != last || c == (int) NEURONS_HEAD) {
					put("\nRX bus");
					put_int(bus + 1);
					put(":");
					last = bus;
				}
				put_hex((uint8_t) c);
			}
		}
		(void) dly_tsk(1000U);
	}
	put("\n");
}

static void
print_motor(int motor)
{
	int32_t	v;

	put(" EM");
	put_int(motor);
	put(": angle=");
	if (mbot2_motor_get_angle(&shield, motor, &v)) {
		put_int(v);
	}
	else {
		put("?");
	}
	put(" mrpm=");
	if (mbot2_motor_get_speed(&shield, motor, &v)) {
		put_int(v);
	}
	else {
		put("?");
	}
}

static void
cmd_info(void)
{
	int32_t	mv;

	put("battery_mV=");
	if (mbot2_battery_mv(&shield, &mv)) {
		put_int(mv);
	}
	else {
		put("?");
	}
	print_motor(MBOT2_EM1);
	print_motor(MBOT2_EM2);
	put("\n");
}

static void
cmd_probe(void)
{
	if (mbot2_shield_probe(&shield, PROBE_MS)) {
		put("shield found: bus=");
		put_int(shield.bus + 1);
		put(" id=");
		put_int(shield.id);
		put("\n");
	}
	else {
		put("shield not found\n");
	}
}

static void
cmd_move(const char *p)
{
	SYSTIM		t0;
	int32_t		motor, rpm, ms;
	uint32_t	t;

	if (!next_num(&p, 10, &motor) || !next_num(&p, 10, &rpm) || !next_num(&p, 10, &ms)
			|| (motor != MBOT2_EM1 && motor != MBOT2_EM2)
			|| rpm > MAX_RPM || rpm < -MAX_RPM || ms <= 0 || ms > MAX_MS) {
		put("usage: m <1|2> <rpm:-60..60> <ms:1..3000>\n");
		return;
	}
	cmd_info();
	(void) get_tim(&t0);
	if (!mbot2_motor_speed(&shield, (int) motor, (int) rpm)) {
		put("shield not found\n");
		return;
	}
	while ((t = elapsed_us(t0)) < (uint32_t) ms * 1000U) {
		demo_wdt_feed();
		/*  問い合わせは応答がなくても 2 回で MBOT2_REPLY_MS×2。残りが短ければ待つだけ */
		if ((uint32_t) ms * 1000U - t > SAMPLE_US + 2U * MBOT2_REPLY_MS * 1000U) {
			put("t=");
			put_int((int32_t) (t / 1000U));
			print_motor((int) motor);
			put("\n");
			(void) dly_tsk(SAMPLE_US);
		}
		else {
			(void) dly_tsk(1000U);
		}
	}
	mbot2_motor_stop(&shield);
	put("stop at ms=");
	put_int((int32_t) (elapsed_us(t0) / 1000U));
	put("\n");
	(void) dly_tsk(500000U);
	cmd_info();
}

static void
cmd_drive(const char *p)
{
	SYSTIM		t0;
	int32_t		left, right, ms;
	uint32_t	t;

	if (!next_num(&p, 10, &left) || !next_num(&p, 10, &right) || !next_num(&p, 10, &ms)
			|| left > MAX_RPM || left < -MAX_RPM || right > MAX_RPM || right < -MAX_RPM
			|| ms <= 0 || ms > MAX_MS) {
		put("usage: d <left rpm:-60..60> <right rpm> <ms:1..3000>\n");
		return;
	}
	cmd_info();
	(void) get_tim(&t0);
	if (!mbot2_drive(&shield, (int) left, (int) right, (uint32_t) ms)) {
		put("shield not found\n");
		return;
	}
	while ((t = elapsed_us(t0) / 1000U) < (uint32_t) ms + GRACE_MS) {
		demo_wdt_feed();
		put("t=");
		put_int((int32_t) t);
		print_motor(MBOT2_EM1);
		print_motor(MBOT2_EM2);
		put("\n");
		(void) dly_tsk(SAMPLE_US);
	}
	mbot2_motor_stop(&shield);
	put("stop at ms=");
	put_int((int32_t) (elapsed_us(t0) / 1000U));
	put("\n");
	(void) dly_tsk(500000U);
	cmd_info();
}

static void
cmd_raw(const char *p)
{
	uint8_t	payload[NEURONS_PAYLOAD_MAX], frame[NEURONS_FRAME_MAX];
	int32_t	bus, v;
	int		n = 0, i, len;

	if (!next_num(&p, 10, &bus) || bus < 1 || bus > MBOT2_NUM_BUS) {
		put("usage: x <1|2> <hex ...>\n");
		return;
	}
	while (n < NEURONS_PAYLOAD_MAX && next_num(&p, 16, &v)) {
		payload[n++] = (uint8_t) v;
	}
	len = neurons_frame(frame, payload, n);
	put("TX bus");
	put_int(bus);
	put(":");
	for (i = 0; i < len; i++) {
		put_hex(frame[i]);
	}
	mbot2_uart_write((int) bus - 1, frame, len);
	dump(300U);
	mbot2_motor_stop(&shield);
}

/* 液晶の 1 行を書き換える */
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

/* 液晶の 1 行を書き換え，シリアルにも出す */
static void
show(int row, const char *s)
{
	lcd_row(row, s);
	put(s);
	put("\n");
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

static char *
append_int(char *p, int32_t v)
{
	char	buf[12];

	return append(p, format_int(buf, v));
}

/* 0.1 単位の値を小数で書く */
static char *
append_tenth(char *p, int32_t v)
{
	if (v < 0) {
		p = append(p, "-");
		v = -v;
	}
	p = append_int(p, v / 10);
	p = append(p, ".");
	return append_int(p, v % 10);
}

static void
show_distance(void)
{
	char	line[32], *p;
	int32_t	mm;

	p = append(line, "dist ");
	if (sonar.bus < 0) {
		(void) append(p, "no sensor");
	}
	else if (!mbot2_ultrasonic_mm(&sonar, &mm)) {
		(void) append(p, "no reply");
	}
	else if (mm >= MBOT2_ULTRASONIC_MAX_MM) {
		(void) append(p, "out of range");
	}
	else {
		(void) append(append_tenth(p, mm), " cm");
	}
	lcd_row(DIST_ROW, line);
}

static void
show_light(void)
{
	char	line[32], *p;
	int32_t	v;

	p = append(line, "mBot2 chk  light ");
	if (cyberpi_light_read(&v)) {
		(void) append_int(p, v);
	}
	else {
		(void) append(p, "?");
	}
	lcd_row(0, line);
}

static void
cmd_light(const char *p)
{
	int32_t	n, v;

	if (!next_num(&p, 10, &n) || n < 1 || n > 100) {
		put("usage: b <1..100>\n");
		return;
	}
	put("light:");
	while (n-- > 0) {
		demo_wdt_feed();
		put(" ");
		if (cyberpi_light_read(&v)) {
			put_int(v);
		}
		else {
			put("?");
		}
		(void) dly_tsk(SAMPLE_US);
	}
	put("\n");
}

static void
cmd_ultrasonic(const char *p)
{
	int32_t	n, mm;

	if (!next_num(&p, 10, &n) || n < 1 || n > 100) {
		put("usage: u <1..100>\n");
		return;
	}
	if (!mbot2_ultrasonic_probe(&sonar, PROBE_MS)) {
		put("ultrasonic sensor not found\n");
		return;
	}
	put("ultrasonic id=");
	put_int(sonar.id);
	put(" mm:");
	while (n-- > 0) {
		demo_wdt_feed();
		put(" ");
		if (mbot2_ultrasonic_mm(&sonar, &mm)) {
			put_int(mm);
		}
		else {
			put("?");
		}
		(void) dly_tsk(SAMPLE_US);
	}
	put("\n");
}

/* 1 回読み，前回からの角度を yaw に足す */
static bool
imu_update(void)
{
	int32_t		last = imu.gyro[2];
	uint32_t	dt;
	int			i;

	if (!imu_ok || !cyberpi_imu_read(&imu)) {
		return false;
	}
	dt = elapsed_us(t_imu);
	(void) get_tim(&t_imu);
	for (i = 0; i < 3; i++) {
		imu.gyro[i] -= gyro_zero[i];
	}
	yaw += (int64_t) (last + imu.gyro[2]) * (int64_t) dt / 2;
	return true;
}

/* 静止しているときの角速度を測り，yaw を 0 にする。動いていれば前の値を残して false */
static bool
imu_zero(void)
{
	cyberpi_imu_t	v;
	int32_t			sum[3] = { 0, 0, 0 }, lo[3], hi[3];
	int				n, i;
	bool			still = true;

	if (!imu_ok) {
		return false;
	}
	for (n = 0; n < ZERO_SAMPLES; n++) {
		demo_wdt_feed();
		if (!cyberpi_imu_read(&v)) {
			return false;
		}
		for (i = 0; i < 3; i++) {
			lo[i] = (n == 0 || v.gyro[i] < lo[i]) ? v.gyro[i] : lo[i];
			hi[i] = (n == 0 || v.gyro[i] > hi[i]) ? v.gyro[i] : hi[i];
			sum[i] += v.gyro[i];
		}
		(void) dly_tsk(10000U);
	}
	for (i = 0; i < 3; i++) {
		still = still && hi[i] - lo[i] < ZERO_SPREAD;
	}
	for (i = 0; still && i < 3; i++) {
		gyro_zero[i] = (sum[i] + ((sum[i] >= 0) ? ZERO_SAMPLES / 2 : -ZERO_SAMPLES / 2))
						/ ZERO_SAMPLES;
	}
	zero_ok = zero_ok || still;
	imu.gyro[2] = 0;
	yaw = 0;
	(void) get_tim(&t_imu);
	return still;
}

static int32_t
yaw_ddeg(void)
{
	return (int32_t) (yaw / 10000000);
}

/* v を幅 width に右詰めで書く。入らなければそのまま */
static char *
append_right(char *p, int32_t v, bool tenth, int width)
{
	char	buf[16];
	int		len = (int) ((tenth ? append_tenth(buf, v) : append_int(buf, v)) - buf);

	while (len++ < width) {
		*p++ = ' ';
	}
	return append(p, buf);
}

static void
show_imu(void)
{
	char	line[48], *p;
	int32_t	roll, pitch;
	int		i;

	if (!imu_ok) {
		lcd_row(IMU_ROW, "motion: no sensor");
		return;
	}
	cyberpi_imu_tilt(&imu, &roll, &pitch);
	p = append(line, "acc");
	for (i = 0; i < 3; i++) {
		p = append_right(p, imu.acc[i], false, 6);
	}
	lcd_row(IMU_ROW, line);
	p = append(line, "gyr");
	for (i = 0; i < 3; i++) {
		p = append_right(p, imu.gyro[i] / 100, false, 6);
	}
	lcd_row(IMU_ROW + 1, line);
	p = append_right(append(line, "rol"), roll, true, 6);
	(void) append_right(append(p, " pit"), pitch, true, 7);
	lcd_row(IMU_ROW + 2, line);
	/*  ずれを測れていなければ，静止させて B を押すように促す */
	p = append_right(append(line, "yaw"), yaw_ddeg(), true, 7);
	(void) append(p, zero_ok ? "" : " still+B");
	lcd_row(IMU_ROW + 3, line);
}

static void
cmd_imu(const char *p)
{
	char	line[80], *q;
	SYSTIM	t0;
	int32_t	n, roll, pitch;
	int		i;

	if (!next_num(&p, 10, &n) || n < 1 || n > 100) {
		put("usage: g <1..100>\n");
		return;
	}
	if (!imu_ok) {
		put("motion sensor not found\n");
		return;
	}
	put(zero_ok ? "" : "gyro offset unknown: keep still and send z\n");
	put("acc x y z [mg] / gyro x y z [dps] / roll pitch yaw [deg]\n");
	while (n-- > 0) {
		demo_wdt_feed();
		(void) get_tim(&t0);
		do {
			if (!imu_update()) {
				put("no reply\n");
				return;
			}
			(void) dly_tsk(10000U);
		} while (elapsed_us(t0) < SAMPLE_US);
		cyberpi_imu_tilt(&imu, &roll, &pitch);
		q = line;
		for (i = 0; i < 3; i++) {
			q = append_right(q, imu.acc[i], false, 6);
		}
		q = append(q, " /");
		for (i = 0; i < 3; i++) {
			q = append_right(q, imu.gyro[i] / 10, true, 8);
		}
		q = append(q, " /");
		q = append_right(q, roll, true, 7);
		q = append_right(q, pitch, true, 7);
		q = append_right(q, yaw_ddeg(), true, 8);
		(void) append(q, "\n");
		put(line);
	}
}

/* 行 row の見出しの右に，4 個の値を車体の左から並べる */
static void
quad_row(char *cells, int row, const char *head, const char *const val[MBOT2_QUAD_CH])
{
	char	*line = cells + row * COLS;
	int		i, len;

	for (i = 0; head[i] != '\0'; i++) {
		line[i] = head[i];
	}
	for (i = 0; i < MBOT2_QUAD_CH; i++) {
		const char	*s = val[MBOT2_QUAD_CH - 1 - i];

		for (len = 0; s[len] != '\0' && len < 4; len++) {
		}
		while (len-- > 0) {
			/*  1 列 4 文字で右にそろえる */
			line[5 + 4 * i + 3 - len] = *s++;
		}
	}
}

static void
quad_num_row(char *cells, int row, const char *head, const int32_t v[MBOT2_QUAD_CH])
{
	char		buf[MBOT2_QUAD_CH][12];
	const char	*s[MBOT2_QUAD_CH];
	int			i;

	for (i = 0; i < MBOT2_QUAD_CH; i++) {
		s[i] = format_int(buf[i], v[i]);
	}
	quad_row(cells, row, head, s);
}

/* センサーの値を QUAD_ROWS 行の文字にする。読めなければ false */
static bool
quad_cells(char *cells)
{
	static const char *const	ch[MBOT2_QUAD_CH] = { "R2", "R1", "L1", "L2" };
	static const char *const	rgb_head[3] = { "R", "G", "B" };
	mbot2_quad_t				q;
	uint16_t					rgb[MBOT2_QUAD_CH][3];
	int32_t						v[MBOT2_QUAD_CH];
	const char					*s[MBOT2_QUAD_CH];
	char						buf[32], *p;
	int							i, k;

	if (!mbot2_quad_read(&quad, &q) || !mbot2_quad_rgb(&quad, rgb)) {
		return false;
	}
	for (i = 0; i < COLS * QUAD_ROWS; i++) {
		cells[i] = ' ';
	}
	quad_row(cells, 0, "", ch);
	for (i = 0; i < MBOT2_QUAD_CH; i++) {
		v[i] = q.white[i];
	}
	quad_num_row(cells, 1, "white", v);
	for (i = 0; i < MBOT2_QUAD_CH; i++) {
		v[i] = q.intensity[i];
		s[i] = mbot2_quad_color_name(q.color[i]);
	}
	quad_num_row(cells, 2, "gray", v);
	quad_row(cells, 3, "col", s);
	for (k = 0; k < 3; k++) {
		for (i = 0; i < MBOT2_QUAD_CH; i++) {
			v[i] = rgb[i][k];
		}
		quad_num_row(cells, 4 + k, rgb_head[k], v);
	}
	p = append(buf, "offset ");
	p = append_int(p, q.offset);
	for (i = 0; i < (int) (p - buf) && i < COLS; i++) {
		cells[7 * COLS + i] = buf[i];
	}
	return true;
}

static void
show_quad(void)
{
	static char	cells[COLS * QUAD_ROWS];

	if (quad.bus >= 0 && quad_cells(cells)) {
		(void) cyberpi_lcd_text(0, QUAD_ROW * CYBERPI_CHAR_H, cells, COLS, QUAD_ROWS,
								0xFFFFU, 0x0000U);
	}
	else {
		lcd_row(QUAD_ROW, quad.bus < 0 ? "quad: no sensor" : "quad: no reply");
	}
}

static void
cmd_quad(const char *p)
{
	mbot2_quad_t	q;
	uint16_t		rgb[MBOT2_QUAD_CH][3];
	int32_t			n;
	int				i;

	if (!next_num(&p, 10, &n) || n < 1 || n > 100) {
		put("usage: q <1..100>\n");
		return;
	}
	if (!mbot2_quad_probe(&quad, PROBE_MS)) {
		put("quad RGB sensor not found\n");
		return;
	}
	put("quad id=");
	put_int(quad.id);
	put("  L2 L1 R1 R2: white/gray/color(R,G,B)\n");
	while (n-- > 0) {
		demo_wdt_feed();
		if (!mbot2_quad_read(&quad, &q) || !mbot2_quad_rgb(&quad, rgb)) {
			put("?\n");
			continue;
		}
		for (i = MBOT2_QUAD_CH - 1; i >= 0; i--) {
			put_int(q.white[i]);
			put("/");
			put_int(q.intensity[i]);
			put("/");
			put(mbot2_quad_color_name(q.color[i]));
			put("(");
			put_int(rgb[i][0]);
			put(",");
			put_int(rgb[i][1]);
			put(",");
			put_int(rgb[i][2]);
			put(") ");
		}
		put("offset ");
		put_int(q.offset);
		put("\n");
		(void) dly_tsk(SAMPLE_US);
	}
}

static void
clear_rows(void)
{
	int	i;

	for (i = 2; i < DIST_ROW; i++) {
		lcd_row(i, "");
	}
}

static void
show_menu(void)
{
	show(0, "mBot2 motor check");
	show(1, "A:run B:stop MENU:arm");
	show(2, "push stick:line trace");
}

static bool
stop_pressed(void)
{
	uint16_t	keys;

	/*  読めないときも止める側に倒す */
	return !cyberpi_buttons(&keys) || (keys & CYBERPI_KEY_B) != 0U;
}

/* ms だけ待つ。B が押されたら false */
static bool
wait_or_stop(uint32_t ms)
{
	SYSTIM	t0;

	(void) get_tim(&t0);
	while (elapsed_us(t0) < ms * 1000U) {
		demo_wdt_feed();
		if (stop_pressed()) {
			return false;
		}
		(void) dly_tsk(10000U);
	}
	return true;
}

/* 走行を止めた B を離すまで待つ（押したままだと，結果を消す操作と区別できない） */
static void
wait_release(void)
{
	SYSTIM	t0;

	(void) get_tim(&t0);
	while (stop_pressed() && elapsed_us(t0) < 5000000U) {
		demo_wdt_feed();
		(void) dly_tsk(10000U);
	}
	(void) dly_tsk(50000U);
}

/* 左右の車輪の角度（どちらも前進で増える向きに直す） */
static bool
wheel_angles(int32_t deg[2])
{
	if (!mbot2_motor_get_angle(&shield, MBOT2_EM1, &deg[0])
			|| !mbot2_motor_get_angle(&shield, MBOT2_EM2, &deg[1])) {
		return false;
	}
	deg[1] = -deg[1];
	return true;
}

/* 1 秒走り，角度の変化と定常の速さを 2 行で出す。続けられなければ false */
static bool
course_leg(int row, int rpm)
{
	SYSTIM		t0;
	int32_t		start[2], a[2], b[2], end[2], v[2];
	uint32_t	ta, tb;
	char		line[64], *p;
	int			i;
	bool		ok;

	if (!wheel_angles(start)) {
		show(row, "no reply");
		return false;
	}
	(void) get_tim(&t0);
	if (!mbot2_drive(&shield, rpm, rpm, COURSE_MS)) {
		return false;
	}
	ok = wait_or_stop(STEADY_FROM_MS);
	ta = elapsed_us(t0);
	ok = ok && wheel_angles(a) && wait_or_stop(STEADY_TO_MS - STEADY_FROM_MS);
	tb = elapsed_us(t0);
	ok = ok && wheel_angles(b) && wait_or_stop(COURSE_MS - STEADY_TO_MS + GRACE_MS);
	mbot2_motor_stop(&shield);
	if (!ok || !wheel_angles(end)) {
		show(row, "stopped");
		return false;
	}
	for (i = 0; i < 2; i++) {
		/*  度/us → 0.1rpm: 1rpm = 6 度/秒 */
		v[i] = (int32_t) ((int64_t) (b[i] - a[i]) * 10000000 / ((int64_t) (tb - ta) * 6));
	}
	p = append_int(line, rpm);
	p = append(p, ": L");
	p = append_int(p, end[0] - start[0]);
	p = append(p, " R");
	p = append_int(p, end[1] - start[1]);
	(void) append(p, " deg");
	show(row, line);
	p = append(line, "  ");
	p = append_tenth(p, v[0]);
	p = append(p, " / ");
	p = append_tenth(p, v[1]);
	(void) append(p, " rpm");
	show(row + 1, line);
	return true;
}

static void
course(void)
{
	static const int	rpm[] = { 30, -30, 45, -45, 60, -60 };
	char				line[32];
	int					i;

	quad_view = false;
	clear_rows();
	if (!mbot2_shield_probe(&shield, PROBE_MS)) {
		show(2, "shield not found");
		return;
	}
	for (i = COURSE_WAIT_S; i > 0; i--) {
		(void) append_int(append(line, "start in "), i);
		show(2, line);
		if (!wait_or_stop(1000U)) {
			show(2, "stopped");
			return;
		}
	}
	show(2, "running");
	for (i = 0; i < (int) (sizeof(rpm) / sizeof(rpm[0])); i++) {
		if (!course_leg(3 + 2 * i, rpm[i]) || !wait_or_stop(COURSE_REST_MS)) {
			show(2, "stopped");
			return;
		}
	}
	show(2, "done");
}

static bool
trace_read(uint32_t *white, int32_t *offset)
{
	mbot2_quad_t	q;
	int				i;

	if (!mbot2_quad_read(&quad, &q)) {
		return false;
	}
	*white = 0U;
	for (i = 0; i < MBOT2_QUAD_CH; i++) {
		*white |= (uint32_t) (q.white[i] & 1U) << i;
	}
	*offset = q.offset;
	return true;
}

static void
show_value(int row, const char *head, int32_t v, const char *unit)
{
	char	line[48];

	(void) append(append_int(append(line, head), v), unit);
	show(row, line);
}

static void
line_trace(void)
{
	line_follow_t	lf;
	SYSTIM			t0, t_prev;
	const char		*why = NULL;
	char			line[48];
	uint32_t		white, dt, dt_max = 0U, n = 0U, t;
	int32_t			offset, lo = 0, hi = 0, mm, start[2], end[2];
	int				i, l, r, err = 0;
	bool			start_ok;

	quad_view = false;
	clear_rows();
	if (!mbot2_shield_probe(&shield, PROBE_MS)) {
		show(2, "shield not found");
		return;
	}
	demo_wdt_feed();
	if (!mbot2_quad_probe(&quad, PROBE_MS) || !trace_read(&white, &offset)) {
		show(2, "quad not found");
		return;
	}
	if (white == LINE_ALL_WHITE || white == LINE_ALL_BLACK) {
		show(2, "put me on the line");
		return;
	}
	for (i = COURSE_WAIT_S; i > 0; i--) {
		(void) append_int(append(line, "trace in "), i);
		show(2, line);
		if (!wait_or_stop(1000U)) {
			show(2, "stopped");
			return;
		}
	}
	show(2, "tracing");
	start_ok = wheel_angles(start);
	line_follow_init(&lf);
	(void) get_tim(&t0);
	t_prev = t0;
	while (why == NULL) {
		demo_wdt_feed();
		dt = elapsed_us(t_prev);
		(void) get_tim(&t_prev);
		if (dt > dt_max) {
			dt_max = dt;
		}
		if (stop_pressed()) {
			why = "stopped by B";
		}
		else if (elapsed_us(t0) >= TRACE_LIMIT_S * 1000000U) {
			why = "time limit";
		}
		else if (n % TRACE_NEAR_EVERY == 0U && mbot2_ultrasonic_mm(&sonar, &mm)
				&& mm < TRACE_NEAR_MM) {
			why = "obstacle";
		}
		else if (!trace_read(&white, &offset)) {
			if (++err >= TRACE_MAX_ERR) {
				why = "quad no reply";
			}
		}
		else {
			err = 0;
			lo = (offset < lo) ? offset : lo;
			hi = (offset > hi) ? offset : hi;
			switch (line_follow_step(&lf, white, offset, (dt + 500U) / 1000U, &l, &r)) {
			case LINE_RUN:
				(void) mbot2_drive(&shield, l, r, TRACE_HOLD_MS);
				break;
			case LINE_LOST:
				why = "line lost";
				break;
			default:
				why = "all black";
				break;
			}
		}
		n++;
		if (why == NULL) {
			(void) dly_tsk(TRACE_CYCLE_US);
		}
	}
	mbot2_motor_stop(&shield);
	t = elapsed_us(t0);
	show(2, why);
	(void) append(append_tenth(append(line, "time "), (int32_t) (t / 100000U)), " s");
	show(4, line);
	(void) append(append_tenth(append(line, "cycle "), (int32_t) (t / n / 100U)), " ms");
	show(5, line);
	(void) append(append_tenth(append(line, "  max "), (int32_t) (dt_max / 100U)), " ms");
	show(6, line);
	show_value(7, "offset min ", lo, "");
	show_value(8, "offset max ", hi, "");
	show_value(9, "last offset ", lf.offset, "");
	(void) dly_tsk(GRACE_MS * 1000U);
	if (start_ok && wheel_angles(end)) {
		show_value(10, "left  ", end[0] - start[0], " deg");
		show_value(11, "right ", end[1] - start[1], " deg");
	}
}

typedef struct {
	const char	*head;
	int			port;
	uint16_t	inc, dec;		/* 角度を増やすキーと減らすキー */
	arm_jog_t	jog;
} arm_axis_t;

/*
 *  範囲は，Smart World 3-in-1 のロボットアームを付けた実機 1 台で，無理なく動いた両端（目視）。
 *  サーボの腕の付け方で変わるので，組み直したら測り直すこと。
 *    S4  80=腕が一番上，150=一番下    S3  20=手先が全開，149=全閉
 */
static arm_axis_t	arm[] = {
	{ "up/down    S4", 4, CYBERPI_KEY_DOWN, CYBERPI_KEY_UP, { 80, 150, 90, -1, true } },
	{ "left/right S3", 3, CYBERPI_KEY_RIGHT, CYBERPI_KEY_LEFT, { 20, 149, 90, -1, true } }
};
#define NUM_ARM			((int) (sizeof(arm) / sizeof(arm[0])))

static void
show_arm(int i)
{
	char	line[32], *p = append(line, arm[i].head);

	if (arm[i].jog.deg >= 0) {
		(void) append_right(p, arm[i].jog.deg, false, 4);
	}
	else {
		(void) append(p, "  --");
	}
	lcd_row(ARM_ROW + i, line);
}

static void
arm_release(void)
{
	int		i;

	for (i = 0; i < NUM_ARM; i++) {
		(void) mbot2_servo_release(&shield, arm[i].port);
		arm_jog_init(&arm[i].jog);
		show_arm(i);
	}
}

/* 手動操作。戻るときも，アームが落ちないように力は入れたままにする */
static void
arm_manual(void)
{
	char		line[32];
	uint16_t	keys, prev = CYBERPI_KEY_ALL;
	bool		moved[NUM_ARM] = { false }, held;
	int			i;

	quad_view = false;
	clear_rows();
	if (!mbot2_shield_probe(&shield, PROBE_MS)) {
		show(2, "shield not found");
		return;
	}
	mbot2_motor_stop(&shield);
	show(2, "arm  MENU:exit");
	show(3, "B:release");
	for (i = 0; i < NUM_ARM; i++) {
		arm[i].jog.wait = true;
		show_arm(i);
	}
	for (;;) {
		demo_wdt_feed();
		if (!cyberpi_buttons(&keys)) {
			arm_release();
			show(2, "arm: no buttons");
			return;
		}
		if ((keys & CYBERPI_KEY_B) != 0U) {
			if ((prev & CYBERPI_KEY_B) == 0U) {
				arm_release();
				show(ARM_ROW + NUM_ARM + 1, "released");
			}
		}
		else if ((keys & ~prev & CYBERPI_KEY_MENU) != 0U) {
			clear_rows();
			show_menu();
			quad_view = true;
			return;
		}
		else {
			for (i = 0; i < NUM_ARM; i++) {
				held = (keys & (arm[i].inc | arm[i].dec)) != 0U;
				if (arm_jog_step(&arm[i].jog, (keys & arm[i].inc) != 0U, (keys & arm[i].dec) != 0U)) {
					(void) mbot2_servo_set(&shield, arm[i].port, arm[i].jog.deg);
					show_arm(i);
					moved[i] = true;
				}
				else if (!held && moved[i]) {
					/*  止めた角度を記録に残す */
					(void) append_int(append(append_int(append(line, "S"), arm[i].port), " = "),
										arm[i].jog.deg);
					show(ARM_ROW + NUM_ARM + 1, line);
					moved[i] = false;
				}
			}
		}
		prev = keys;
		(void) dly_tsk(ARM_STEP_US);
	}
}

static void
execute(const char *line)
{
	switch (line[0]) {
	case 'p':
		cmd_probe();
		break;
	case 'l':
		put("rx driven high from outside: bus1=");
		put_int(mbot2_uart_rx_driven(0) ? 1 : 0);
		put(" bus2=");
		put_int(mbot2_uart_rx_driven(1) ? 1 : 0);
		put("\n");
		break;
	case 'i':
		cmd_info();
		break;
	case 'u':
		cmd_ultrasonic(line + 1);
		break;
	case 'q':
		cmd_quad(line + 1);
		break;
	case 'b':
		cmd_light(line + 1);
		break;
	case 'r':
		put(mbot2_ultrasonic_init(&sonar, PROBE_MS) ? "sensor restarted\n" : "sensor not found\n");
		break;
	case 'g':
		cmd_imu(line + 1);
		break;
	case 'z':
		put(imu_zero() ? "zeroed\n" : "moving or no sensor\n");
		break;
	case 'm':
		cmd_move(line + 1);
		break;
	case 'd':
		cmd_drive(line + 1);
		break;
	case 's':
		mbot2_motor_stop(&shield);
		put("stop\n");
		break;
	case 'x':
		cmd_raw(line + 1);
		break;
	case '\0':
		return;
	default:
		put("commands: p / l / i / u <n> / q <n> / r / g <n> / z / b <n> / m <1|2> <rpm> <ms> / d <left> <right> <ms> / s / x <1|2> <hex ...>\n");
		break;
	}
	put("ok\n");
}

void
motor_task(EXINF exinf)
{
	static char		line[160];
	uint16_t		keys = 0U, prev = 0U;
	SYSTIM			t_dist;
	T_SERIAL_RPOR	rpor;
	uint_t			n = 0U;
	uint8_t			id;
	char			c;

	(void) exinf;
	demo_wdt_start(DEMO_WDT_TIMEOUT_MS);
	shield.bus = -1;
	sonar.bus = -1;
	quad.bus = -1;
	mbot2_uart_init();
	mbot2_motor_stop(&shield);
	(void) serial_opn_por(PORTID);		/* ログタスクが先に開いていれば E_OBJ でよい */
	(void) serial_ctl_por(PORTID, IOCTL_CRLF | IOCTL_FCSND);
	put("MBOT2 motor check: ");
	put(demo_reset_reason_str());
	put("\n");
	cyberpi_port_init();
	board_ok = cyberpi_board_init() && cyberpi_lcd_init()
				&& cyberpi_lcd_fill(0, 0, CYBERPI_LCD_W, CYBERPI_LCD_H, 0x0000U);
	if (board_ok) {
		show_menu();
	}
	else {
		put("no LCD/buttons; serial only\n");
	}
	cyberpi_light_init();
	/*  board_ok でなくても，I2C の線の初期化は済んでいる */
	imu_ok = cyberpi_imu_init(&id);
	put("motion sensor id=");
	put_int(id);
	put(imu_ok ? (imu_zero() ? " zeroed\n" : " moving\n") : " not found\n");
	(void) mbot2_ultrasonic_init(&sonar, PROBE_MS);
	demo_wdt_feed();
	(void) mbot2_quad_probe(&quad, PROBE_MS);
	(void) get_tim(&t_dist);

	for (;;) {
		demo_wdt_feed();
		if (board_ok && cyberpi_buttons(&keys)) {
			if ((keys & ~prev & CYBERPI_KEY_B) != 0U) {
				mbot2_motor_stop(&shield);
				if (!quad_view) {
					clear_rows();
					show_menu();
					quad_view = true;
				}
				(void) imu_zero();
			}
			else if ((keys & ~prev & CYBERPI_KEY_A) != 0U) {
				course();
				wait_release();
			}
			else if ((keys & ~prev & CYBERPI_KEY_CENTER) != 0U) {
				line_trace();
				wait_release();
			}
			else if ((keys & ~prev & CYBERPI_KEY_MENU) != 0U) {
				arm_manual();
				keys = CYBERPI_KEY_ALL;		/* 押したままのキーで次の動作を始めない */
			}
			prev = keys;
		}
		(void) imu_update();
		if (board_ok && elapsed_us(t_dist) >= DIST_US) {
			(void) get_tim(&t_dist);
			show_distance();
			show_light();
			if (quad_view) {
				show_quad();
				show_imu();
			}
		}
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
		(void) dly_tsk(5000U);
	}
}
