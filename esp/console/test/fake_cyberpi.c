/*
 *  CyberPi の偽物。説明は fake_cyberpi.h。
 */
#include <string.h>
#include "fake_cyberpi.h"
#include "cyberpi_port.h"

fake_t	fake;

/* ---- I2C ---- */
static bool		m_sda, m_scl;		/* マスタが放しているか */
static bool		s_sda;				/* スレーブが放しているか */
static bool		scl_line, sda_line;	/* 直前の線のレベル */
static int		stretch_left;
static enum { IDLE, ADDR, REG, WDATA, RDATA, IGNORE } st;
static int		bit;				/* このバイトで済んだ SCL の立上り */
static uint8_t	sh, reg;
static int		dev;
static bool		acked;

static uint8_t
reg_read(int d, uint8_t r)
{
	if (d == 0 && r == 0x00U) return fake.in0;
	if (d == 0 && r == 0x01U) return fake.in1;
	if (d < 2 && r == 0x10U) return 0x23U;
	return fake.aw[d][r];
}

static void
reg_write(int d, uint8_t r, uint8_t v)
{
	fake.writes++;
	if (d < 2 && r == 0x7FU) {				/* ソフトリセット: 既定は全部出力・GPIO モード */
		memset(fake.aw[d], 0, 256);
		fake.aw[d][0x12] = 0xFFU;
		fake.aw[d][0x13] = 0xFFU;
		return;
	}
	fake.aw[d][r] = v;
}

static void
on_rise(bool sda)
{
	if (st == IDLE || st == IGNORE) return;
	if (bit < 8) {
		if (st != RDATA) sh = (uint8_t) ((sh << 1) | (sda ? 1U : 0U));
	}
	else if (st == RDATA) {
		acked = !sda;				/* マスタの ACK/NACK */
	}
	bit++;
}

static void
on_fall(void)
{
	if (st == IDLE || st == IGNORE) return;
	if (bit == 8) {					/* 8 ビット済んだ: ACK を出す番 */
		if (st == ADDR) {
			dev = (sh >> 1) == 0x58U ? 0 : (sh >> 1) == 0x5BU ? 1
				: (sh >> 1) == 0x69U ? 2 : -1;
			if (dev < 0 || fake.absent || fake.nack_next > 0) {
				if (fake.nack_next > 0) fake.nack_next--;
				st = IGNORE;
				s_sda = true;
				return;
			}
		}
		if (st == WDATA) reg_write(dev, reg, sh);
		if (st == REG) reg = sh;
		s_sda = (st == RDATA);		/* 受信側のときだけ ACK */
	}
	else if (bit >= 9) {			/* 次のバイトへ */
		bit = 0;
		s_sda = true;
		if (st == RDATA && dev == 2) reg++;			/* 番地が進むのはセンサーだけ */
		if (st == ADDR) st = (sh & 1U) ? RDATA : REG;
		else if (st == REG) st = WDATA;
		else if (st == RDATA && !acked) st = IGNORE;
		if (st == RDATA) sh = reg_read(dev, reg);
	}
	if (st == RDATA && bit < 8) s_sda = ((sh >> (7 - bit)) & 1U) != 0U;
}

static void
settle(void)
{
	bool	scl = m_scl && stretch_left == 0;
	bool	sda = m_sda && s_sda && fake.sda_stuck_clocks == 0;

	if (scl_line && scl && sda != sda_line) {
		if (!sda) {					/* 開始 */
			st = ADDR; bit = 0; s_sda = true;
		}
		else {						/* 停止 */
			if (st != IDLE && st != IGNORE && bit != 1 && bit != 0) fake.i2c_errors++;
			st = IDLE; s_sda = true;
		}
	}
	else if (!scl_line && scl) {
		on_rise(sda);
	}
	else if (scl_line && !scl) {
		if (fake.sda_stuck_clocks > 0) fake.sda_stuck_clocks--;
		on_fall();
	}
	scl_line = scl;
	sda_line = m_sda && s_sda && fake.sda_stuck_clocks == 0;
}

void
cyberpi_port_sda(bool release) { m_sda = release; settle(); }

void
cyberpi_port_scl(bool release)
{
	if (release && !m_scl) stretch_left = fake.stretch;
	m_scl = release;
	settle();
}

bool cyberpi_port_sda_in(void) { return sda_line; }
bool cyberpi_port_scl_in(void) { return scl_line; }

void
cyberpi_port_i2c_wait(void)
{
	if (m_scl && stretch_left > 0) { stretch_left--; settle(); }
}

/* ---- SPI / ST7735 ---- */
static uint8_t	cmd;
static int		nparam;
static int		xs, xe, ys, ye, cx, cy;
static uint8_t	hi;

static void
lcd_data(uint8_t b)
{
	int		n = nparam++;

	switch (cmd) {
	case 0x2A: if (n == 1) xs = b; if (n == 3) xe = b; break;
	case 0x2B: if (n == 1) ys = b; if (n == 3) ye = b; break;
	case 0x36: fake.madctl = b; break;
	case 0x3A: fake.colmod = b; break;
	case 0x2C:
		if ((n & 1) == 0) { hi = b; break; }
		if (cy > ye || cx >= 132 || cy >= 132) { fake.spi_errors++; break; }
		fake.gram[cy][cx] = (uint16_t) ((hi << 8) | b);
		if (++cx > xe) { cx = xs; cy++; }
		break;
	default: break;
	}
}

void
cyberpi_port_spi_write(const uint8_t *data, int len)
{
	/* ポート 1 が出力で，GPIO モードのときだけピンに値が出る */
	uint8_t	p1 = fake.aw[0][0x03] & (uint8_t) ~fake.aw[0][0x05] & fake.aw[0][0x13];

	if ((p1 & 0x20U) == 0U) { fake.spi_errors++; return; }		/* リセット中 */
	while (len-- > 0) {
		if ((p1 & 0x10U) != 0U) { lcd_data(*data++); continue; }
		cmd = *data++;
		nparam = 0;
		if (cmd == 0x01) { fake.awake = false; fake.display_on = false; }
		if (cmd == 0x11) fake.awake = true;
		if (cmd == 0x29) fake.display_on = true;
		if (cmd == 0x2C) { cx = xs; cy = ys; }
	}
}

void cyberpi_port_init(void) { }
void cyberpi_port_delay_ms(uint32_t ms) { fake.ms += ms; fake.aw[2][0x47] ^= fake.shake; }

uint16_t fake_px(int x, int y) { return fake.gram[y + 2][x + 3]; }

void
fake_reset(void)
{
	memset(&fake, 0, sizeof(fake));
	memset(fake.gram, 0xA5, sizeof(fake.gram));
	fake.in0 = 0xFFU;
	fake.in1 = 0xFFU;
	m_sda = m_scl = s_sda = scl_line = sda_line = true;
	stretch_left = 0;
	st = IDLE;
}
