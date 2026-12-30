/*
 *  mBot2 Shield と mBuild 装置に共通の部分。説明は mbot2_dev.h。
 */
#include <stdarg.h>
#include <stddef.h>
#include "mbot2_dev.h"
#include "mbot2_uart.h"

#define ID_ALL				0xFFU
#define TYPE_ASSIGN_ID		0x10U
#define TYPE_RESET_BLOCK	0x11U
#define TYPE_VERSION		0x12U
#define TYPE_TEST_TRAFFIC	0x14U
#define TYPE_COMMON			0x61U		/* ここから上の type には subtype が付く */
#define COMMON_ACK			0x01U
#define COMMON_LED			0x02U
#define COMMON_HANDSHAKE	0x03U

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

/*
 *  assign_id を繰り返し送り，応答した装置を並べる。kind が 0 でなければ，その種類を
 *  1 台見つけたところで戻る。
 */
static int
scan(mbot2_found_t *list, int max, uint16_t kind, uint32_t time_ms)
{
	static const uint8_t	assign[] = { ID_ALL, TYPE_ASSIGN_ID, 0x00U };
	mbot2_found_t			f;
	uint32_t				t;
	int						bus, n, i, num = 0;

	for (bus = 0; bus < MBOT2_NUM_BUS; bus++) {
		/*
		 *  前の検出への返事が残っていると，再起動したばかりの装置を「見つけた」と取り違え，
		 *  ID が付かないまま終わる（実機では超音波センサーが以後応答しなかった）。先に捨てる
		 */
		while (mbot2_uart_read(bus) >= 0) {
		}
		neurons_parser_init(&parser[bus]);
	}
	for (t = 0U; t < time_ms; t++) {
		for (bus = 0; bus < MBOT2_NUM_BUS; bus++) {
			const uint8_t	*r = parser[bus].buf;

			if (t % ASSIGN_INTERVAL_MS == 0U) {
				send(bus, assign, (int) sizeof(assign));
			}
			while ((n = receive(bus)) > 0) {
				if (n < 3 || r[1] != TYPE_ASSIGN_ID || r[0] == ID_ALL) {
					continue;
				}
				f.dev.bus = bus;
				f.dev.id = r[0];
				f.kind = (uint16_t) ((uint32_t) r[2] << 8 | ((n >= 4) ? r[3] : 0U));
				if (kind != 0U && f.kind != kind) {
					continue;
				}
				for (i = 0; i < num && (list[i].dev.bus != bus || list[i].dev.id != f.dev.id); i++) {
				}
				if (i < max) {
					list[i] = f;
					num = (i == num) ? num + 1 : num;
				}
				if (kind != 0U) {
					return num;
				}
			}
		}
		mbot2_uart_wait_ms(1U);
	}
	return num;
}

int
mbot2_dev_scan(mbot2_found_t *list, int max, uint32_t time_ms)
{
	return scan(list, max, 0U, time_ms);
}

bool
mbot2_dev_probe(mbot2_dev_t *dev, uint16_t kind, uint32_t timeout_ms)
{
	mbot2_found_t	f;

	dev->bus = -1;
	dev->id = 0U;
	if (scan(&f, 1, kind, timeout_ms) == 0) {
		return false;
	}
	*dev = f.dev;
	return true;
}

/* 要求のペイロードを組む。入りきらなければ 0 */
static int
build(uint8_t *buf, uint8_t id, uint16_t kind, uint8_t cmd, const char *fmt, va_list ap)
{
	uint8_t			*p = buf;
	const uint8_t	*raw;
	int				v, n;

	*p++ = id;
	*p++ = (uint8_t) (kind >> 8);
	*p++ = (uint8_t) kind;
	*p++ = cmd;
	for (; *fmt != '\0'; fmt++) {
		if (*fmt == 'R') {
			raw = va_arg(ap, const uint8_t *);
			n = va_arg(ap, int);
			if (n < 0 || n > 127 || p - buf + 1 + n > NEURONS_PAYLOAD_MAX) {
				return 0;
			}
			*p++ = (uint8_t) n;
			while (n-- > 0) {
				*p++ = *raw++ & 0x7FU;
			}
			continue;
		}
		if (p - buf + 5 > NEURONS_PAYLOAD_MAX) {
			return 0;
		}
		v = va_arg(ap, int);
		switch (*fmt) {
		case 'B':
			p = neurons_put(p, (uint32_t) v, 1);
			break;
		case 'b':
			p = neurons_put(p, (uint32_t) v & 0xFFU, 2);
			break;
		case 'S':
			p = neurons_put(p, (uint32_t) v, 2);
			break;
		case 's':
			p = neurons_put(p, (uint32_t) v & 0xFFFFU, 3);
			break;
		case 'l':
			p = neurons_put(p, (uint32_t) v, 5);
			break;
		case 'f':
			p = neurons_put(p, neurons_float_from_int(v), 5);
			break;
		default:
			return 0;
		}
	}
	return (int) (p - buf);
}

bool
mbot2_dev_send(const mbot2_dev_t *dev, uint16_t kind, uint8_t cmd, const char *fmt, ...)
{
	uint8_t	buf[NEURONS_PAYLOAD_MAX];
	va_list	ap;
	int		n;

	if (dev->bus < 0) {
		return false;
	}
	va_start(ap, fmt);
	n = build(buf, dev->id, kind, cmd, fmt, ap);
	va_end(ap);
	if (n == 0) {
		return false;
	}
	send(dev->bus, buf, n);
	return true;
}

/* 送って，先頭の match バイトが同じ応答を待つ。戻り値は応答の全長（0: 応答なし） */
static int
exchange(const mbot2_dev_t *dev, const uint8_t *req, int len, int match)
{
	const uint8_t	*r;
	uint32_t		t;
	int				n, i;

	if (dev->bus < 0 || len == 0) {
		return 0;
	}
	r = parser[dev->bus].buf;
	while (receive(dev->bus) > 0) {
		/* 前の問い合わせに遅れて届いた応答を捨てる */
	}
	send(dev->bus, req, len);
	for (t = 0U; t < MBOT2_REPLY_MS; t++) {
		while ((n = receive(dev->bus)) > 0) {
			for (i = 0; i < match && i < n && r[i] == req[i]; i++) {
			}
			if (i == match) {
				return n;
			}
		}
		mbot2_uart_wait_ms(1U);
	}
	return 0;
}

const uint8_t *
mbot2_dev_query(const mbot2_dev_t *dev, uint16_t kind, uint8_t cmd, int want, const char *fmt, ...)
{
	uint8_t	buf[NEURONS_PAYLOAD_MAX];
	va_list	ap;
	int		n;

	va_start(ap, fmt);
	n = build(buf, dev->id, kind, cmd, fmt, ap);
	va_end(ap);
	return (exchange(dev, buf, n, 4) == 4 + want) ? parser[dev->bus].buf + 4 : NULL;
}

bool
mbot2_dev_receive(mbot2_msg_t *msg)
{
	int		bus, n, i, head;

	for (bus = 0; bus < MBOT2_NUM_BUS; bus++) {
		const uint8_t	*r = parser[bus].buf;

		n = receive(bus);
		if (n < 2) {
			continue;
		}
		msg->dev.bus = bus;
		msg->dev.id = r[0];
		msg->kind = (uint16_t) ((uint32_t) r[1] << 8);
		msg->cmd = 0U;
		head = 2;
		if (r[1] >= TYPE_COMMON && n >= 3) {
			msg->kind |= r[2];
			head = 3;
			if (r[1] != TYPE_COMMON && n >= 4) {
				msg->cmd = r[3];
				head = 4;
			}
		}
		msg->len = (uint8_t) (n - head);
		for (i = 0; i < n - head; i++) {
			msg->data[i] = r[head + i];
		}
		return true;
	}
	return false;
}

bool
mbot2_dev_report(const mbot2_dev_t *dev, uint16_t kind, uint8_t cmd, int mode, uint32_t period_ms)
{
	if (mode < MBOT2_REPORT_OFF || mode > MBOT2_REPORT_PERIOD
			|| period_ms < MBOT2_REPORT_MS_MIN || period_ms > MBOT2_REPORT_MS_MAX) {
		return false;
	}
	return mbot2_dev_send(dev, kind, cmd, "Bl", mode, (int) period_ms);
}

/* 命令番号の無い汎用命令 */
static bool
send_common(const mbot2_dev_t *dev, uint8_t *req, int len)
{
	if (dev->bus < 0) {
		return false;
	}
	req[0] = dev->id;
	send(dev->bus, req, len);
	return true;
}

bool
mbot2_dev_reset(const mbot2_dev_t *dev)
{
	uint8_t	req[] = { 0U, TYPE_RESET_BLOCK };

	return send_common(dev, req, (int) sizeof(req));
}

int
mbot2_dev_version(const mbot2_dev_t *dev, uint8_t *buf, int size)
{
	const uint8_t	req[] = { dev->id, TYPE_VERSION };
	int				n = exchange(dev, req, (int) sizeof(req), 2) - 2, i;

	if (n < 0) {
		return -1;
	}
	n = (n > size) ? size : n;
	for (i = 0; i < n; i++) {
		buf[i] = parser[dev->bus].buf[2 + i];
	}
	return n;
}

bool
mbot2_dev_test(const mbot2_dev_t *dev, const uint8_t data[5], uint8_t reply[5])
{
	uint8_t	req[7] = { dev->id, TYPE_TEST_TRAFFIC };
	int		i;

	for (i = 0; i < 5; i++) {
		req[2 + i] = data[i] & 0x7FU;
	}
	if (exchange(dev, req, (int) sizeof(req), 2) != 7) {
		return false;
	}
	for (i = 0; i < 5; i++) {
		reply[i] = parser[dev->bus].buf[2 + i];
	}
	return true;
}

bool
mbot2_dev_led(const mbot2_dev_t *dev, uint8_t r, uint8_t g, uint8_t b)
{
	uint8_t	req[9] = { 0U, TYPE_COMMON, COMMON_LED };

	(void) neurons_put(neurons_put(neurons_put(&req[3], r, 2), g, 2), b, 2);
	return send_common(dev, req, (int) sizeof(req));
}

bool
mbot2_dev_ack(const mbot2_dev_t *dev, int mode)
{
	uint8_t	req[] = { 0U, TYPE_COMMON, COMMON_ACK, (uint8_t) mode };

	return mode >= 0 && mode <= 127 && send_common(dev, req, (int) sizeof(req));
}

bool
mbot2_dev_handshake(const mbot2_dev_t *dev)
{
	uint8_t	req[] = { 0U, TYPE_COMMON, COMMON_HANDSHAKE };

	return send_common(dev, req, (int) sizeof(req));
}
