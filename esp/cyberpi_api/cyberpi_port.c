/*
 *  CyberPi のハードウェア接点（無印 ESP32）。説明は cyberpi_port.h。
 *
 *  ピン（Makeblock 公式ライブラリ CyberPi-Library-for-Arduino の定義と，それを
 *  実機で使っている the-parts-bin/cyberpi-doom の HARDWARE.md で一致を確認）:
 *    I2C  SDA=19 SCL=18
 *    LCD  MOSI=2 CLK=4 CS=12（D/C・RESET・バックライトは I2C エキスパンダの先）
 *    漢字 ROM（GT30L24A3W）が LCD と同じ SPI に居る。CS=27 を H にして黙らせる。
 *
 *  I2C はソフトウェアで振る。転送は 1 回数バイトで，割込み線も DPORT も要らない。
 *  SPI2 は 64 バイトの FIFO をポーリングで使う（DMA・割込みを使わない）。
 *
 *  レジスタの値は ESP-IDF v5.5.4 の components/soc/esp32/register/soc/
 *  {gpio,io_mux,spi,dport}_reg.h と include/soc/gpio_sig_map.h から写した
 *  （IDF のヘッダ群を FMP3 の翻訳単位へ持ち込まないため）。
 */
#include <kernel.h>
#include <sil.h>
#include "chip_dport.h"
#include "cyberpi_port.h"

#define PIN_SDA			19
#define PIN_SCL			18
#define PIN_LCD_MOSI	2
#define PIN_LCD_CLK		4
#define PIN_LCD_CS		12
#define PIN_FONT_CS		27

/* GPIO */
#define GPIO_BASE			0x3FF44000U
#define GPIO_OUT_W1TS		(GPIO_BASE + 0x08U)
#define GPIO_OUT_W1TC		(GPIO_BASE + 0x0CU)
#define GPIO_ENABLE_W1TS	(GPIO_BASE + 0x24U)
#define GPIO_IN				(GPIO_BASE + 0x3CU)
#define GPIO_PIN(n)			(GPIO_BASE + 0x88U + 4U * (n))
#define GPIO_PIN_OPENDRAIN	(1U << 2)
#define GPIO_OUT_SEL(n)		(GPIO_BASE + 0x530U + 4U * (n))
#define SIG_GPIO_OUT		256U		/* GPIO_OUT レジスタの値を出す */
#define SIG_HSPICLK_OUT		8U
#define SIG_HSPID_OUT		10U
#define SIG_HSPICS0_OUT		11U
#define OUT_SEL_OEN			(1U << 10)	/* 出力許可を GPIO_ENABLE から取る */

/* IO_MUX（番地はピン番号順に並んでいない） */
#define IO_MUX_GPIO2		0x3FF49040U
#define IO_MUX_GPIO4		0x3FF49048U
#define IO_MUX_GPIO12		0x3FF49034U
#define IO_MUX_GPIO18		0x3FF49070U
#define IO_MUX_GPIO19		0x3FF49074U
#define IO_MUX_GPIO27		0x3FF4902CU
#define IO_MUX_FUNC_GPIO	(2U << 12)
#define IO_MUX_DRV_20MA		(2U << 10)
#define IO_MUX_IE			(1U << 9)
#define IO_MUX_PU			(1U << 8)

/* DPORT */
#define DPORT_PERIP_CLK_EN	0x3FF000C0U
#define DPORT_PERIP_RST_EN	0x3FF000C4U
#define DPORT_SPI2			(1U << 6)

/* SPI2（HSPI） */
#define SPI2_BASE			0x3FF64000U
#define SPI_CMD				(SPI2_BASE + 0x00U)
#define SPI_CTRL			(SPI2_BASE + 0x08U)
#define SPI_CTRL2			(SPI2_BASE + 0x14U)
#define SPI_CLOCK			(SPI2_BASE + 0x18U)
#define SPI_USER			(SPI2_BASE + 0x1CU)
#define SPI_USER1			(SPI2_BASE + 0x20U)
#define SPI_USER2			(SPI2_BASE + 0x24U)
#define SPI_MOSI_DLEN		(SPI2_BASE + 0x28U)
#define SPI_PIN				(SPI2_BASE + 0x34U)
#define SPI_SLAVE			(SPI2_BASE + 0x38U)
#define SPI_W(n)			(SPI2_BASE + 0x80U + 4U * (n))
#define SPI_CMD_USR			(1U << 18)
#define SPI_USER_MOSI		(1U << 27)
#define SPI_USER_CS_SETUP	(1U << 5)
#define SPI_USER_CS_HOLD	(1U << 4)
#define SPI_PIN_CS1_DIS		(1U << 1)
#define SPI_PIN_CS2_DIS		(1U << 2)
#define SPI_FIFO_BYTES		64
/* 80MHz(APB) / 4 = 20MHz。N=3, H=1, L=3（公式ライブラリと同じ速度） */
#define SPI_CLOCK_20MHZ		((3U << 12) | (1U << 6) | 3U)

/* 400kHz の半周期 1.25us。関数呼出しとレジスタアクセスの分だけ実際は遅くなる */
#define I2C_HALF_NS			1250U

static inline void
wr(uint32_t addr, uint32_t val)
{
	sil_wrw_mem((void *) (uintptr_t) addr, val);
}

static inline uint32_t
rd(uint32_t addr)
{
	return sil_rew_mem((const void *) (uintptr_t) addr);
}

static void
pin_out(uint_t pin, uint32_t io_mux, uint32_t signal)
{
	wr(GPIO_OUT_W1TS, 1U << pin);		/* 切り替わる瞬間も H（CS を落とさない） */
	wr(GPIO_PIN(pin), 0U);
	wr(GPIO_OUT_SEL(pin), signal | OUT_SEL_OEN);
	wr(GPIO_ENABLE_W1TS, 1U << pin);
	wr(io_mux, IO_MUX_FUNC_GPIO | IO_MUX_DRV_20MA);
}

static void
pin_opendrain(uint_t pin, uint32_t io_mux)
{
	wr(GPIO_OUT_W1TS, 1U << pin);
	wr(GPIO_PIN(pin), GPIO_PIN_OPENDRAIN);
	wr(GPIO_OUT_SEL(pin), SIG_GPIO_OUT | OUT_SEL_OEN);
	wr(GPIO_ENABLE_W1TS, 1U << pin);
	wr(io_mux, IO_MUX_FUNC_GPIO | IO_MUX_DRV_20MA | IO_MUX_IE | IO_MUX_PU);
}

void
cyberpi_port_init(void)
{
	/*  2 コアで動いているので DPORT の読出しは chip_dport_read を通す */
	wr(DPORT_PERIP_CLK_EN, chip_dport_read(DPORT_PERIP_CLK_EN) | DPORT_SPI2);
	wr(DPORT_PERIP_RST_EN, chip_dport_read(DPORT_PERIP_RST_EN) | DPORT_SPI2);
	wr(DPORT_PERIP_RST_EN, chip_dport_read(DPORT_PERIP_RST_EN) & ~DPORT_SPI2);

	wr(SPI_SLAVE, 0U);
	wr(SPI_CTRL, 0U);					/* MSB から */
	wr(SPI_CTRL2, 0U);
	wr(SPI_CLOCK, SPI_CLOCK_20MHZ);
	wr(SPI_USER, SPI_USER_MOSI | SPI_USER_CS_SETUP | SPI_USER_CS_HOLD);
	wr(SPI_USER1, 0U);
	wr(SPI_USER2, 0U);
	wr(SPI_PIN, SPI_PIN_CS1_DIS | SPI_PIN_CS2_DIS);		/* モード 0・CS0 を使う */

	pin_out(PIN_FONT_CS, IO_MUX_GPIO27, SIG_GPIO_OUT);
	pin_out(PIN_LCD_CS, IO_MUX_GPIO12, SIG_HSPICS0_OUT);
	pin_out(PIN_LCD_CLK, IO_MUX_GPIO4, SIG_HSPICLK_OUT);
	pin_out(PIN_LCD_MOSI, IO_MUX_GPIO2, SIG_HSPID_OUT);
	pin_opendrain(PIN_SDA, IO_MUX_GPIO19);
	pin_opendrain(PIN_SCL, IO_MUX_GPIO18);
}

void
cyberpi_port_delay_ms(uint32_t ms)
{
	(void) dly_tsk(ms * 1000U);
}

void
cyberpi_port_sda(bool release)
{
	wr(release ? GPIO_OUT_W1TS : GPIO_OUT_W1TC, 1U << PIN_SDA);
}

void
cyberpi_port_scl(bool release)
{
	wr(release ? GPIO_OUT_W1TS : GPIO_OUT_W1TC, 1U << PIN_SCL);
}

bool
cyberpi_port_sda_in(void)
{
	return (rd(GPIO_IN) & (1U << PIN_SDA)) != 0U;
}

bool
cyberpi_port_scl_in(void)
{
	return (rd(GPIO_IN) & (1U << PIN_SCL)) != 0U;
}

void
cyberpi_port_i2c_wait(void)
{
	sil_dly_nse(I2C_HALF_NS);
}

void
cyberpi_port_spi_write(const uint8_t *data, int len)
{
	int			n, i;
	uint32_t	w;

	while (len > 0) {
		n = (len > SPI_FIFO_BYTES) ? SPI_FIFO_BYTES : len;
		/*  FIFO は各ワードの下位バイトから送られる */
		for (i = 0; i < n; i += 4) {
			w = data[i];
			if (i + 1 < n) {
				w |= (uint32_t) data[i + 1] << 8;
			}
			if (i + 2 < n) {
				w |= (uint32_t) data[i + 2] << 16;
			}
			if (i + 3 < n) {
				w |= (uint32_t) data[i + 3] << 24;
			}
			wr(SPI_W((uint32_t) i / 4U), w);
		}
		wr(SPI_MOSI_DLEN, (uint32_t) n * 8U - 1U);
		wr(SPI_CMD, SPI_CMD_USR);
		while ((rd(SPI_CMD) & SPI_CMD_USR) != 0U) {
			/* 64 バイトで約 26us */
		}
		data += n;
		len -= n;
	}
}
