/*
 *  mBot2 Shield と超音波・Quad RGB センサーのドライバ。説明は mbot2_shield.h。
 */
#include "mbot2_shield.h"
#include "mbot2_uart.h"

#define ID_ALL				0xFFU
#define TYPE_ASSIGN_ID		0x10U
#define TYPE_RESET_BLOCK	0x11U
#define TYPE_SHIELD			0x67U
#define SUBTYPE_SHIELD		0x07U
#define TYPE_ULTRASONIC		0x63U
#define SUBTYPE_ULTRASONIC	0x0FU
#define TYPE_QUAD			0x63U
#define SUBTYPE_QUAD		0x20U

#define CMD_CAR_SPEED_EACH	0x05U
#define CMD_CAR_STOP		0x09U
#define CMD_EM_POWER_BOTH	0x12U
#define CMD_EM_SPEED		0x13U
#define CMD_EM_GET_POS		0x1AU
#define CMD_EM_GET_SPEED	0x1BU
#define CMD_SERVO_SET		0x51U
#define CMD_SERVO_RELEASE	0x55U
#define CMD_SERVO_GET		0x5AU
#define CMD_BATTERY			0x71U
#define CMD_US_GET_CM		0x01U		/* 超音波センサー */
#define CMD_QUAD_GET_ALL	0x07U		/* Quad RGB センサー */
#define CMD_QUAD_GET_RGB	0x08U

#define RESET_WAIT_MS		100U		/* 再起動の命令を送ってから探し直すまで */
#define ASSIGN_INTERVAL_MS	100U		/* 純正ファームの起動直後と同じ間隔 */

static neurons_parser_t	parser[MBOT2_NUM_BUS];

static void
send(int bus, const uint8_t *payload, int len)
{
	uint8_t	frame[NEURONS_FRAME_MAX];
	int		n = neurons_frame(frame, payload, len);

	mbot2_uart_write(bus, frame, n);
}

/* 届いている分を読む。1 フレームそろったらそのペイロード長を返す */
static int
receive(int bus)
{
	int		c, n;

	while ((c = mbot2_uart_read(bus)) >= 0) {
		n = neurons_parse(&parser[bus], (uint8_t) c);
		if (n > 0) {
			return n;
		}
	}
	return 0;
}

static uint8_t *
begin(uint8_t *p, uint8_t id, uint8_t cmd)
{
	p[0] = id;
	p[1] = TYPE_SHIELD;
	p[2] = SUBTYPE_SHIELD;
	p[3] = cmd;
	return p + 4;
}

/* assign_id に応答した装置のうち，種類が一致するものを探す */
static bool
probe(mbot2_dev_t *sh, uint8_t type, uint8_t subtype, uint32_t timeout_ms)
{
	static const uint8_t	assign[] = { ID_ALL, TYPE_ASSIGN_ID, 0x00U };
	uint32_t				t;
	int						bus, n;

	sh->bus = -1;
	sh->id = 0U;
	for (bus = 0; bus < MBOT2_NUM_BUS; bus++) {
		neurons_parser_init(&parser[bus]);
	}
	for (t = 0U; t < timeout_ms; t++) {
		for (bus = 0; bus < MBOT2_NUM_BUS; bus++) {
			const uint8_t	*r = parser[bus].buf;

			if (t % ASSIGN_INTERVAL_MS == 0U) {
				send(bus, assign, (int) sizeof(assign));
			}
			while ((n = receive(bus)) > 0) {
				if (n >= 4 && r[1] == TYPE_ASSIGN_ID && r[2] == type && r[3] == subtype) {
					sh->bus = bus;
					sh->id = r[0];
					return true;
				}
			}
		}
		mbot2_uart_wait_ms(1U);
	}
	return false;
}

bool
mbot2_shield_probe(mbot2_dev_t *sh, uint32_t timeout_ms)
{
	return probe(sh, TYPE_SHIELD, SUBTYPE_SHIELD, timeout_ms);
}

bool
mbot2_ultrasonic_probe(mbot2_dev_t *us, uint32_t timeout_ms)
{
	return probe(us, TYPE_ULTRASONIC, SUBTYPE_ULTRASONIC, timeout_ms);
}

/* 問い合わせて，同じ装置・同じコマンドの応答を待つ。戻り値はコマンドの次からの長さ（-1: 応答なし） */
static int
query(const mbot2_dev_t *sh, const uint8_t *req, int len, const uint8_t **data)
{
	const uint8_t	*r;
	uint32_t		t;
	int				n;

	if (sh->bus < 0) {
		return -1;
	}
	r = parser[sh->bus].buf;
	while (receive(sh->bus) > 0) {
		/* 前の問い合わせに遅れて届いた応答を捨てる */
	}
	send(sh->bus, req, len);
	for (t = 0U; t < MBOT2_REPLY_MS; t++) {
		while ((n = receive(sh->bus)) > 0) {
			if (n >= 4 && r[0] == req[0] && r[1] == req[1] && r[2] == req[2] && r[3] == req[3]) {
				*data = r + 4;
				return n - 4;
			}
		}
		mbot2_uart_wait_ms(1U);
	}
	return -1;
}

bool
mbot2_motor_speed(const mbot2_dev_t *sh, int motor, int rpm)
{
	uint8_t	buf[16], *p;

	if (sh->bus < 0 || (motor != MBOT2_EM1 && motor != MBOT2_EM2)
			|| rpm > MBOT2_SPEED_MAX || rpm < -MBOT2_SPEED_MAX) {
		return false;
	}
	p = begin(buf, sh->id, CMD_EM_SPEED);
	*p++ = (uint8_t) motor;
	p = neurons_put(p, neurons_float_from_int(rpm), 5);
	send(sh->bus, buf, (int) (p - buf));
	return true;
}

bool
mbot2_drive(const mbot2_dev_t *sh, int left_rpm, int right_rpm, uint32_t ms)
{
	uint8_t	buf[32], *p;

	/*  ms = 0 は「止めるまで」の意味かもしれないので受けない */
	if (sh->bus < 0 || ms == 0U || ms > MBOT2_DRIVE_MS_MAX
			|| left_rpm > MBOT2_SPEED_MAX || left_rpm < -MBOT2_SPEED_MAX
			|| right_rpm > MBOT2_SPEED_MAX || right_rpm < -MBOT2_SPEED_MAX) {
		return false;
	}
	p = begin(buf, sh->id, CMD_CAR_SPEED_EACH);
	p = neurons_put(p, neurons_float_from_int(left_rpm), 5);
	p = neurons_put(p, neurons_float_from_int(right_rpm), 5);
	p = neurons_put(p, ms, 5);
	p = neurons_put(p, 0U, 2);			/* 加速・減速の時間 */
	p = neurons_put(p, 0U, 2);
	send(sh->bus, buf, (int) (p - buf));
	return true;
}

/*
 *  角度と速度の問い合わせ。応答は [番号] [32 ビットの値] で，番号は要求が 1 始まり
 *  なのに応答は 0 始まりである（実機で確認。出力の問い合わせ 0x1C は 1 始まりで返る）。
 */
static bool
query_motor(const mbot2_dev_t *sh, uint8_t cmd, int motor, uint32_t *val)
{
	uint8_t			buf[8], *p;
	const uint8_t	*d;

	p = begin(buf, sh->id, cmd);
	*p++ = (uint8_t) motor;
	if (query(sh, buf, (int) (p - buf), &d) != 6 || d[0] != (uint8_t) (motor - 1)) {
		return false;
	}
	*val = neurons_get(d + 1, 5);
	return true;
}

bool
mbot2_motor_get_angle(const mbot2_dev_t *sh, int motor, int32_t *deg)
{
	uint32_t	v;

	if (!query_motor(sh, CMD_EM_GET_POS, motor, &v)) {
		return false;
	}
	*deg = (int32_t) v;
	return true;
}

bool
mbot2_motor_get_speed(const mbot2_dev_t *sh, int motor, int32_t *milli_rpm)
{
	uint32_t	v;

	if (!query_motor(sh, CMD_EM_GET_SPEED, motor, &v)) {
		return false;
	}
	*milli_rpm = neurons_float_to_milli(v);
	return true;
}

bool
mbot2_battery_mv(const mbot2_dev_t *sh, int32_t *mv)
{
	uint8_t			buf[4];
	const uint8_t	*d;

	(void) begin(buf, sh->id, CMD_BATTERY);
	if (query(sh, buf, 4, &d) != 5) {
		return false;
	}
	*mv = neurons_float_to_milli(neurons_get(d, 5));
	return true;
}

bool
mbot2_servo_set(const mbot2_dev_t *sh, int port, int deg)
{
	uint8_t	buf[8], *p;

	/*  番号 0 は「すべて」の意味なので受けない */
	if (sh->bus < 0 || port < 1 || port > MBOT2_NUM_SERVO || deg < 0 || deg > MBOT2_SERVO_MAX) {
		return false;
	}
	p = begin(buf, sh->id, CMD_SERVO_SET);
	*p++ = (uint8_t) port;
	p = neurons_put(p, (uint32_t) deg, 2);
	send(sh->bus, buf, (int) (p - buf));
	return true;
}

bool
mbot2_servo_release(const mbot2_dev_t *sh, int port)
{
	uint8_t	buf[8], *p;

	if (sh->bus < 0 || port < 1 || port > MBOT2_NUM_SERVO) {
		return false;
	}
	p = begin(buf, sh->id, CMD_SERVO_RELEASE);
	*p++ = (uint8_t) port;
	send(sh->bus, buf, (int) (p - buf));
	return true;
}

bool
mbot2_servo_get(const mbot2_dev_t *sh, int port, int32_t *deg)
{
	uint8_t			buf[8], *p;
	const uint8_t	*d;

	if (port < 1 || port > MBOT2_NUM_SERVO) {
		return false;
	}
	p = begin(buf, sh->id, CMD_SERVO_GET);
	*p++ = (uint8_t) port;
	/*  応答の番号は，モータの角度と違って 1 始まり（実機で確認） */
	if (query(sh, buf, (int) (p - buf), &d) != 3 || d[0] != (uint8_t) port) {
		return false;
	}
	*deg = (int32_t) neurons_get(d + 1, 2);
	return true;
}

bool
mbot2_ultrasonic_init(mbot2_dev_t *us, uint32_t timeout_ms)
{
	uint8_t	req[2];

	if (!mbot2_ultrasonic_probe(us, timeout_ms)) {
		return false;
	}
	req[0] = us->id;
	req[1] = TYPE_RESET_BLOCK;
	send(us->bus, req, (int) sizeof(req));
	mbot2_uart_wait_ms(RESET_WAIT_MS);
	return mbot2_ultrasonic_probe(us, timeout_ms);
}

bool
mbot2_ultrasonic_mm(const mbot2_dev_t *us, int32_t *mm)
{
	const uint8_t	req[] = { us->id, TYPE_ULTRASONIC, SUBTYPE_ULTRASONIC, CMD_US_GET_CM };
	const uint8_t	*d;

	if (query(us, req, (int) sizeof(req), &d) != 5) {
		return false;
	}
	/*  cm の float で届く。1/1000cm → mm */
	*mm = (neurons_float_to_milli(neurons_get(d, 5)) + 50) / 100;
	return true;
}

bool
mbot2_quad_probe(mbot2_dev_t *q, uint32_t timeout_ms)
{
	return probe(q, TYPE_QUAD, SUBTYPE_QUAD, timeout_ms);
}

bool
mbot2_quad_read(const mbot2_dev_t *q, mbot2_quad_t *val)
{
	const uint8_t	req[] = { q->id, TYPE_QUAD, SUBTYPE_QUAD, CMD_QUAD_GET_ALL };
	const uint8_t	*d;
	int				i;

	/*  明るさ 2 バイト x4，白黒 1 バイト x4，ずれ 3 バイト（int16），色 1 バイト x4 */
	if (query(q, req, (int) sizeof(req), &d) != 19) {
		return false;
	}
	for (i = 0; i < MBOT2_QUAD_CH; i++) {
		val->intensity[i] = (uint16_t) neurons_get(d + 2 * i, 2);
		val->white[i] = d[8 + i];
		val->color[i] = d[15 + i];
	}
	val->offset = (int16_t) (uint16_t) neurons_get(d + 12, 3);
	return true;
}

bool
mbot2_quad_rgb(const mbot2_dev_t *q, uint16_t rgb[MBOT2_QUAD_CH][3])
{
	const uint8_t	req[] = { q->id, TYPE_QUAD, SUBTYPE_QUAD, CMD_QUAD_GET_RGB };
	const uint8_t	*d;
	int				i;

	if (query(q, req, (int) sizeof(req), &d) != 24) {
		return false;
	}
	for (i = 0; i < MBOT2_QUAD_CH * 3; i++) {
		rgb[i / 3][i % 3] = (uint16_t) neurons_get(d + 2 * i, 2);
	}
	return true;
}

const char *
mbot2_quad_color_name(uint8_t color)
{
	static const char *const	name[] = {
		"wht", "pur", "red", "org", "yel", "grn", "cyn", "blu", "pnk", "blk"
	};

	return (color < sizeof(name) / sizeof(name[0])) ? name[color] : "???";
}

void
mbot2_motor_stop(const mbot2_dev_t *sh)
{
	uint8_t	id = (sh->bus < 0) ? ID_ALL : sh->id;
	uint8_t	buf[16], *p;
	int		bus;

	for (bus = 0; bus < MBOT2_NUM_BUS; bus++) {
		if (sh->bus >= 0 && bus != sh->bus) {
			continue;
		}
		p = begin(buf, id, CMD_CAR_STOP);
		p = neurons_put(p, 0U, 2);			/* 減速時間 0ms */
		send(bus, buf, (int) (p - buf));
		p = begin(buf, id, CMD_EM_POWER_BOTH);
		p = neurons_put(p, 0U, 5);
		p = neurons_put(p, 0U, 5);
		send(bus, buf, (int) (p - buf));
	}
}
