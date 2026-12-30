/*
 *  ソフトウェア I2C マスタ。説明は cyberpi_i2c.h。
 */
#include "cyberpi_i2c.h"
#include "cyberpi_port.h"

#define STRETCH_LIMIT	1000	/* SCL が H に戻るのを待つ回数の上限 */

/* SCL を放して H になるまで待つ（クロックストレッチ） */
static bool
scl_high(void)
{
	int		i;

	cyberpi_port_scl(true);
	for (i = 0; i < STRETCH_LIMIT; i++) {
		if (cyberpi_port_scl_in()) {
			cyberpi_port_i2c_wait();
			return true;
		}
		cyberpi_port_i2c_wait();
	}
	return false;
}

static void
scl_low(void)
{
	cyberpi_port_scl(false);
	cyberpi_port_i2c_wait();
}

/* 開始（反復開始も同じ手順。SCL が L でも H でも呼べる） */
static bool
start(void)
{
	cyberpi_port_sda(true);
	cyberpi_port_i2c_wait();
	if (!scl_high()) {
		return false;
	}
	cyberpi_port_sda(false);
	cyberpi_port_i2c_wait();
	scl_low();
	return true;
}

static void
stop(void)
{
	cyberpi_port_sda(false);
	cyberpi_port_i2c_wait();
	(void) scl_high();
	cyberpi_port_sda(true);
	cyberpi_port_i2c_wait();
}

/* 1 バイト送る。ACK が返れば true */
static bool
put_byte(uint8_t b)
{
	int		i;
	bool	ack;

	for (i = 7; i >= 0; i--) {
		cyberpi_port_sda(((b >> i) & 1U) != 0U);
		cyberpi_port_i2c_wait();
		if (!scl_high()) {
			return false;
		}
		scl_low();
	}
	cyberpi_port_sda(true);
	cyberpi_port_i2c_wait();
	if (!scl_high()) {
		return false;
	}
	ack = !cyberpi_port_sda_in();
	scl_low();
	return ack;
}

/* 1 バイト受けて，続きを読むなら ACK，最後なら NACK を返す */
static bool
get_byte(uint8_t *b, bool ack)
{
	int		i;
	uint8_t	v = 0U;

	cyberpi_port_sda(true);
	for (i = 0; i < 8; i++) {
		cyberpi_port_i2c_wait();
		if (!scl_high()) {
			return false;
		}
		v = (uint8_t) ((v << 1) | (cyberpi_port_sda_in() ? 1U : 0U));
		scl_low();
	}
	cyberpi_port_sda(!ack);
	cyberpi_port_i2c_wait();
	if (!scl_high()) {
		return false;
	}
	scl_low();
	cyberpi_port_sda(true);
	*b = v;
	return true;
}

void
cyberpi_i2c_init(void)
{
	int		i;

	/*
	 *  前回の転送の途中でリセットされると，相手が SDA を L に握ったまま残る
	 *  ことがある（電源は切れていないので相手は続きを待っている）。
	 *  最大 9 クロックで放す。
	 */
	cyberpi_port_sda(true);
	for (i = 0; i < 9; i++) {
		if (!scl_high() || cyberpi_port_sda_in()) {
			break;
		}
		scl_low();
	}
	scl_low();
	stop();
}

static bool
write_once(uint8_t addr, uint8_t reg, uint8_t val)
{
	bool	ok;

	ok = start()
		&& put_byte((uint8_t) (addr << 1))
		&& put_byte(reg)
		&& put_byte(val);
	stop();
	return ok;
}

static bool
read_once(uint8_t addr, uint8_t reg, uint8_t *buf, int len)
{
	bool	ok;
	int		i;

	ok = start()
		&& put_byte((uint8_t) (addr << 1))
		&& put_byte(reg)
		&& start()
		&& put_byte((uint8_t) ((addr << 1) | 1U));
	for (i = 0; ok && i < len; i++) {
		ok = get_byte(&buf[i], i < len - 1);
	}
	stop();
	return ok;
}

/*  相手のレジスタは同じ値を何度書いても・読んでも同じなので，そのまま送り直せる */
bool
cyberpi_i2c_write(uint8_t addr, uint8_t reg, uint8_t val)
{
	int		i;

	for (i = 0; i < CYBERPI_I2C_TRIES; i++) {
		if (write_once(addr, reg, val)) {
			return true;
		}
	}
	return false;
}

bool
cyberpi_i2c_read_n(uint8_t addr, uint8_t reg, uint8_t *buf, int len)
{
	int		i;

	for (i = 0; i < CYBERPI_I2C_TRIES; i++) {
		if (read_once(addr, reg, buf, len)) {
			return true;
		}
	}
	return false;
}

bool
cyberpi_i2c_read(uint8_t addr, uint8_t reg, uint8_t *val)
{
	return cyberpi_i2c_read_n(addr, reg, val, 1);
}
