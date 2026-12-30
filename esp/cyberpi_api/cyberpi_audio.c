/*
 *  CyberPi のスピーカーとマイク。説明は cyberpi_audio.h。
 *
 *  配線と ES8218E の設定値は Makeblock 公式ライブラリ CyberPi-Library-for-Arduino の
 *  定義による（コードは写していない）。ESP32 のレジスタは ESP-IDF v5.5.4 の
 *  components/soc/esp32/register/soc/{i2s,sens,rtc_io,io_mux,gpio,dport}_reg.h，
 *  使い方は hal/esp32 と esp_driver_dac/esp32 で確かめた。
 */
#include <kernel.h>
#include <sil.h>
#include "chip_dport.h"
#include "cyberpi_audio.h"
#include "cyberpi_board.h"
#include "cyberpi_i2c.h"

/* I2S（n = 0: DAC，1: マイク） */
#define I2S(n, off)			(0x3FF4F000U + 0x1E000U * (n) + (off))
#define I2S_CONF			0x08U
#define CONF_TX_RESET		(1U << 0)
#define CONF_RX_RESET		(1U << 1)
#define CONF_TX_FIFO_RESET	(1U << 2)
#define CONF_RX_FIFO_RESET	(1U << 3)
#define CONF_TX_START		(1U << 4)
#define CONF_RX_START		(1U << 5)
#define CONF_TX_RIGHT_FIRST	(1U << 8)
#define CONF_RX_MSB_SHIFT	(1U << 11)		/* WS の 1 クロック後から（Philips 形式） */
#define I2S_FIFO_CONF		0x20U
#define FIFO_RX_FORCE		(1U << 20)
#define FIFO_TX_FORCE		(1U << 19)
#define FIFO_DSCR_EN		(1U << 12)
#define FIFO_THRESHOLDS		((32U << 6) | 32U)
#define I2S_RXEOF_NUM		0x24U
#define I2S_CONF_CHAN		0x2CU
#define I2S_OUT_LINK		0x30U
#define I2S_IN_LINK			0x34U
#define LINK_START			(1U << 29)
#define LINK_STOP			(1U << 28)
#define LINK_ADDR			0xFFFFFU
#define I2S_LC_CONF			0x60U
#define LC_IN_RST			(1U << 0)
#define LC_OUT_RST			(1U << 1)
#define LC_AHBM_RST			(3U << 2)
#define LC_OUT_AUTO_WRBACK	(1U << 6)
#define LC_OUT_EOF_MODE		(1U << 8)
#define I2S_CONF1			0xA0U
#define CONF1_PCM_BYPASS	((1U << 7) | (1U << 3))
#define I2S_CONF2			0xA8U
#define CONF2_LCD_EN		(1U << 5)		/* 内蔵 DAC につなぐ */
#define I2S_CLKM_CONF		0xACU
#define CLKM_EN				(1U << 20)
#define CLKM(n, b, a)		(CLKM_EN | ((a) << 14) | ((b) << 8) | (n))	/* 160MHz / (n + b/a) */
#define I2S_SAMPLE_RATE		0xB0U
#define RATE_BITS16			((16U << 18) | (16U << 12))
#define RATE_BCK_DIV(d)		(((d) << 6) | (d))
#define I2S_PDM_CONF		0xB4U

/* DPORT */
#define DPORT_PERIP_CLK_EN	0x3FF000C0U
#define DPORT_PERIP_RST_EN	0x3FF000C4U
#define DPORT_I2S0			(1U << 4)
#define DPORT_I2S1			(1U << 21)

/* 内蔵 DAC（GPIO25 = DAC1） */
#define RTC_PAD_DAC1		0x3FF48484U
#define PDAC1_DRV			(3U << 30)
#define PDAC1_DAC(v)		((v) << 19)
#define PDAC1_XPD			(1U << 18)
#define PDAC1_MUX_RTC		(1U << 17)
#define PDAC1_XPD_FORCE		(1U << 10)
#define SENS_DAC_CTRL1		0x3FF48898U
#define DAC_CLK_INV			(1U << 25)
#define DAC_DIG_FORCE		(1U << 22)		/* I2S0 の値を出す */
#define DAC_TONE_EN			(1U << 16)
#define SENS_DAC_CTRL2		0x3FF4889CU
#define DAC_CW_EN1			(1U << 24)

/* マイクのピン */
#define PIN_BCK				13U
#define PIN_WS				14U
#define PIN_DATA			35U
#define IO_MUX_PIN_CTRL		0x3FF49000U
#define CLK_OUT1_MASK		0xFU
#define CLK_OUT1_I2S1		0xFU
#define IO_MUX_GPIO0		0x3FF49044U
#define IO_MUX_GPIO13		0x3FF49038U
#define IO_MUX_GPIO14		0x3FF49030U
#define IO_MUX_GPIO35		0x3FF49018U
#define IO_MUX_CLK_OUT1		(1U << 12)
#define IO_MUX_GPIO			(2U << 12)
#define IO_MUX_DRV_20MA		(2U << 10)
#define IO_MUX_IE			(1U << 9)
#define IO_MUX_PU			(1U << 8)
#define GPIO_ENABLE_W1TS	0x3FF44024U
#define GPIO_PIN(n)			(0x3FF44088U + 4U * (n))
#define GPIO_IN_SEL(sig)	(0x3FF44130U + 4U * (sig))
#define GPIO_IN_SEL_MATRIX	(1U << 7)
#define GPIO_OUT_SEL(n)		(0x3FF44530U + 4U * (n))
#define SIG_I2S1I_BCK_OUT	164U
#define SIG_I2S1I_WS_OUT	165U
#define SIG_I2S1I_DATA_IN15	181U

/* ES8218E */
#define ES_ADDR				0x10U
#define ES_RESET			0x00U
#define ES_CLOCK1			0x01U
#define ES_ADC4				0x12U

#define BLOCKS				8				/* 64ms 分 */
#define WAIT_MS				100U
#define DAC_CENTER			128

/* DMA の記述子（ESP32 の lldesc_t と同じ並び） */
typedef struct desc {
	volatile uint32_t	ctrl;
	volatile uint32_t	*buf;
	struct desc			*next;
} desc_t;
#define DESC_BYTES			(CYBERPI_AUDIO_BLOCK * 4U)		/* 1 標本 = 左右 16 ビットずつ */
#define DESC_OWNER_DMA		(1U << 31)
#define DESC_EOF			(1U << 30)
#define DESC_READY			(DESC_OWNER_DMA | (DESC_BYTES << 12) | DESC_BYTES)

typedef struct {
	desc_t				desc[BLOCKS];
	volatile uint32_t	data[BLOCKS][CYBERPI_AUDIO_BLOCK];
	int					pos;			/* 次に CPU が触るブロック */
} ring_t;

static ring_t	tx, rx;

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

/* バッファへの書込みを，DMA やレジスタの操作より先に済ませる */
static inline void
barrier(void)
{
	__asm__ volatile ("memw" : : : "memory");
}

static inline void
mod(uint32_t addr, uint32_t clr, uint32_t set)
{
	wr(addr, (rd(addr) & ~clr) | set);
}

static void
ring_init(ring_t *r, uint32_t fill, uint32_t eof)
{
	int	i, k;

	for (i = 0; i < BLOCKS; i++) {
		for (k = 0; k < CYBERPI_AUDIO_BLOCK; k++) {
			r->data[i][k] = fill;
		}
		r->desc[i].ctrl = DESC_READY | eof;
		r->desc[i].buf = r->data[i];
		r->desc[i].next = &r->desc[(i + 1) % BLOCKS];
	}
	r->pos = 0;
}

/* DMA が次のブロックを使い終えるまで待つ（終えると所有権のビットを 0 に書き戻す） */
static bool
ring_wait(const ring_t *r)
{
	uint32_t	ms;

	for (ms = 0U; (r->desc[r->pos].ctrl & DESC_OWNER_DMA) != 0U; ms++) {
		if (ms >= WAIT_MS) {
			return false;
		}
		(void) dly_tsk(1000U);
	}
	barrier();
	return true;
}

static void
ring_next(ring_t *r, uint32_t eof)
{
	barrier();
	r->desc[r->pos].ctrl = DESC_READY | eof;
	r->pos = (r->pos + 1) % BLOCKS;
}

static void
i2s_setup(uint32_t n, uint32_t clkm, uint32_t bck_div)
{
	uint32_t	bit = (n == 0U) ? DPORT_I2S0 : DPORT_I2S1;
	uint32_t	reset = CONF_TX_RESET | CONF_RX_RESET | CONF_TX_FIFO_RESET | CONF_RX_FIFO_RESET;

	/*  2 コアで動いているので DPORT の読出しは chip_dport_read を通す */
	wr(DPORT_PERIP_CLK_EN, chip_dport_read(DPORT_PERIP_CLK_EN) | bit);
	wr(DPORT_PERIP_RST_EN, chip_dport_read(DPORT_PERIP_RST_EN) | bit);
	wr(DPORT_PERIP_RST_EN, chip_dport_read(DPORT_PERIP_RST_EN) & ~bit);

	wr(I2S(n, I2S_CLKM_CONF), clkm);
	wr(I2S(n, I2S_CONF2), 0U);
	wr(I2S(n, I2S_PDM_CONF), 0U);
	wr(I2S(n, I2S_CONF1), CONF1_PCM_BYPASS);
	wr(I2S(n, I2S_SAMPLE_RATE), RATE_BITS16 | RATE_BCK_DIV(bck_div));
	wr(I2S(n, I2S_CONF_CHAN), 0U);			/* 左右とも */
	wr(I2S(n, I2S_CONF), reset);
	wr(I2S(n, I2S_CONF), 0U);
	wr(I2S(n, I2S_LC_CONF), LC_IN_RST | LC_OUT_RST | LC_AHBM_RST);
	wr(I2S(n, I2S_LC_CONF), 0U);
}

static uint32_t
dac_word(int v)
{
	uint32_t	half = (uint32_t) (DAC_CENTER + v) << 8;	/* 上位 8 ビットが出る */

	return (half << 16) | half;
}

bool
cyberpi_spk_start(void)
{
	/*  先に DAC を中央の電圧にしてからアンプを入れる（ポップ音を減らす） */
	mod(SENS_DAC_CTRL1, DAC_DIG_FORCE | DAC_CLK_INV | DAC_TONE_EN, 0U);
	mod(SENS_DAC_CTRL2, DAC_CW_EN1, 0U);
	mod(RTC_PAD_DAC1, ~PDAC1_DRV,
		PDAC1_DAC((uint32_t) DAC_CENTER) | PDAC1_XPD | PDAC1_MUX_RTC | PDAC1_XPD_FORCE);

	ring_init(&tx, dac_word(0), DESC_EOF);
	i2s_setup(0U, CLKM(156U, 1U, 4U), 32U);		/* 160MHz / 156.25 / 32 / 2 = 16kHz */
	wr(I2S(0U, I2S_CONF2), CONF2_LCD_EN);
	wr(I2S(0U, I2S_CONF), CONF_TX_RIGHT_FIRST);
	wr(I2S(0U, I2S_FIFO_CONF), FIFO_TX_FORCE | FIFO_DSCR_EN | FIFO_THRESHOLDS);
	wr(I2S(0U, I2S_LC_CONF), LC_OUT_AUTO_WRBACK | LC_OUT_EOF_MODE);
	barrier();
	wr(I2S(0U, I2S_OUT_LINK), ((uint32_t) (uintptr_t) &tx.desc[0] & LINK_ADDR) | LINK_START);
	mod(I2S(0U, I2S_CONF), 0U, CONF_TX_START);
	mod(SENS_DAC_CTRL1, 0U, DAC_DIG_FORCE | DAC_CLK_INV);
	(void) dly_tsk(20000U);
	return cyberpi_amp(true);
}

bool
cyberpi_spk_write(const int8_t s[CYBERPI_AUDIO_BLOCK])
{
	int	i;

	if (!ring_wait(&tx)) {
		return false;
	}
	for (i = 0; i < CYBERPI_AUDIO_BLOCK; i++) {
		tx.data[tx.pos][i] = dac_word(s[i]);
	}
	ring_next(&tx, DESC_EOF);
	return true;
}

void
cyberpi_spk_stop(void)
{
	static const int8_t	silence[CYBERPI_AUDIO_BLOCK];
	int					i;

	/*  送った音が全部出るまで待つ */
	for (i = 0; i < 2 * BLOCKS && cyberpi_spk_write(silence); i++) {
	}
	(void) cyberpi_amp(false);
	mod(SENS_DAC_CTRL1, DAC_DIG_FORCE | DAC_CLK_INV, 0U);
	mod(I2S(0U, I2S_CONF), CONF_TX_START, 0U);
	wr(I2S(0U, I2S_OUT_LINK), LINK_STOP);
}

static bool
es_start(bool alc)
{
	static const uint8_t	setting[][2] = {
		{ ES_CLOCK1, 0x0FU },		/* クロックを受ける側（スレーブ） */
		{ 0x02U, 0x01U },
		{ 0x03U, 0x20U },			/* MCLK / WS = 32 * 8 = 256 */
		{ 0x07U, 0x0CU },			/* I2S 形式・16 ビット */
		{ 0x10U, 0x18U },			/* ハイパスフィルタ */
		{ 0x14U, 0xA0U },
		{ 0x0DU, 0x30U },
		{ 0x0EU, 0x20U },
		{ 0x18U, 0x04U },
		{ 0x19U, 0x04U },
		{ 0x0FU, 0x32U },			/* 入力 2，PGA */
		{ 0x08U, 0x00U },			/* 電源を入れる */
		{ ES_RESET, 0x80U },		/* 動かし始める */
	};
	int	i;

	if (!cyberpi_i2c_write(ES_ADDR, ES_RESET, 0x3FU)
			|| !cyberpi_i2c_write(ES_ADDR, ES_RESET, 0x00U)
			|| !cyberpi_i2c_write(ES_ADDR, ES_CLOCK1, 0x10U)) {
		return false;
	}
	(void) dly_tsk(1000U);
	if (!cyberpi_i2c_write(ES_ADDR, ES_CLOCK1, 0x00U)) {
		return false;
	}
	for (i = 0; i < (int) (sizeof(setting) / sizeof(setting[0])); i++) {
		if (!cyberpi_i2c_write(ES_ADDR, setting[i][0], setting[i][1])) {
			return false;
		}
	}
	return cyberpi_i2c_write(ES_ADDR, ES_ADC4, alc ? 0xD2U : 0x1CU)
		&& cyberpi_i2c_write(ES_ADDR, 0x11U, 0x00U);		/* 0dB */
}

bool
cyberpi_mic_start(bool alc)
{
	wr(GPIO_PIN(PIN_BCK), 0U);
	wr(GPIO_PIN(PIN_WS), 0U);
	wr(GPIO_OUT_SEL(PIN_BCK), SIG_I2S1I_BCK_OUT);
	wr(GPIO_OUT_SEL(PIN_WS), SIG_I2S1I_WS_OUT);
	wr(GPIO_ENABLE_W1TS, (1U << PIN_BCK) | (1U << PIN_WS));
	wr(IO_MUX_GPIO13, IO_MUX_GPIO | IO_MUX_DRV_20MA);
	wr(IO_MUX_GPIO14, IO_MUX_GPIO | IO_MUX_DRV_20MA);
	wr(IO_MUX_GPIO35, IO_MUX_GPIO | IO_MUX_IE);
	wr(GPIO_IN_SEL(SIG_I2S1I_DATA_IN15), PIN_DATA | GPIO_IN_SEL_MATRIX);

	ring_init(&rx, 0U, 0U);
	i2s_setup(1U, CLKM(39U, 1U, 16U), 8U);		/* MCLK 4.096MHz，BCK 512kHz，WS 16kHz */
	mod(IO_MUX_PIN_CTRL, CLK_OUT1_MASK, CLK_OUT1_I2S1);
	wr(IO_MUX_GPIO0, IO_MUX_CLK_OUT1 | IO_MUX_DRV_20MA);
	wr(I2S(1U, I2S_CONF), CONF_RX_MSB_SHIFT);
	wr(I2S(1U, I2S_FIFO_CONF), FIFO_RX_FORCE | FIFO_DSCR_EN | FIFO_THRESHOLDS);
	wr(I2S(1U, I2S_RXEOF_NUM), CYBERPI_AUDIO_BLOCK);
	barrier();
	wr(I2S(1U, I2S_IN_LINK), ((uint32_t) (uintptr_t) &rx.desc[0] & LINK_ADDR) | LINK_START);
	mod(I2S(1U, I2S_CONF), 0U, CONF_RX_START);
	/*  ES8218E は MCLK が来ている状態で設定する */
	return es_start(alc);
}

void
cyberpi_mic_stop(void)
{
	mod(I2S(1U, I2S_CONF), CONF_RX_START, 0U);
	wr(I2S(1U, I2S_IN_LINK), LINK_STOP);
	wr(IO_MUX_GPIO0, IO_MUX_GPIO | IO_MUX_IE | IO_MUX_PU);		/* MCLK を止める */
}

bool
cyberpi_mic_read(int16_t *left, int16_t *right)
{
	uint32_t	w;
	int			i;

	if (!ring_wait(&rx)) {
		return false;
	}
	for (i = 0; i < CYBERPI_AUDIO_BLOCK; i++) {
		w = rx.data[rx.pos][i];
		if (left != NULL) {
			left[i] = (int16_t) (w >> 16);
		}
		if (right != NULL) {
			right[i] = (int16_t) w;
		}
	}
	ring_next(&rx, 0U);
	return true;
}

void
cyberpi_mic_flush(void)
{
	int	i;

	for (i = 0; i < BLOCKS && (rx.desc[rx.pos].ctrl & DESC_OWNER_DMA) == 0U; i++) {
		ring_next(&rx, 0U);
	}
}
