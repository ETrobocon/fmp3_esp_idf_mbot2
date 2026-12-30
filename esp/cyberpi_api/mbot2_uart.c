/*
 *  CyberPi の拡張ポートの UART（無印 ESP32）。説明は mbot2_uart.h。
 *
 *  ピンは，純正ファームウェアの UART 初期化を逆アセンブルして得られた値（uart_set_pin の
 *  引数）。通信速度は実機で 9600〜1000000bps を試し，921600bps だけで応答があった
 *  （逆アセンブルで見えた 115200bps は既定値で，実際の通信には使われていない）。レジスタの値は ESP-IDF v5.5.4 の components/soc/esp32/
 *  register/soc/{uart,gpio,io_mux,dport}_reg.h と include/soc/gpio_sig_map.h から写した。
 */
#include <kernel.h>
#include <sil.h>
#include "chip_dport.h"
#include "mbot2_uart.h"

#define GPIO_BASE			0x3FF44000U
#define GPIO_OUT_W1TS		(GPIO_BASE + 0x08U)
#define GPIO_ENABLE_W1TS	(GPIO_BASE + 0x24U)
#define GPIO_ENABLE_W1TC	(GPIO_BASE + 0x28U)
#define GPIO_IN				(GPIO_BASE + 0x3CU)
#define GPIO_PIN(n)			(GPIO_BASE + 0x88U + 4U * (n))
#define GPIO_IN_SEL(sig)	(GPIO_BASE + 0x130U + 4U * (sig))
#define GPIO_OUT_SEL(n)		(GPIO_BASE + 0x530U + 4U * (n))
#define IN_SEL_MATRIX		(1U << 7)
#define OUT_SEL_OEN			(1U << 10)

#define IO_MUX_GPIO15		0x3FF4903CU
#define IO_MUX_GPIO21		0x3FF4907CU
#define IO_MUX_GPIO22		0x3FF49080U
#define IO_MUX_GPIO23		0x3FF4908CU
#define IO_MUX_FUNC_GPIO	(2U << 12)
#define IO_MUX_DRV_20MA		(2U << 10)
#define IO_MUX_IE			(1U << 9)
#define IO_MUX_PU			(1U << 8)
#define IO_MUX_PD			(1U << 7)

#define DPORT_PERIP_CLK_EN	0x3FF000C0U
#define DPORT_PERIP_RST_EN	0x3FF000C4U
#define DPORT_UART1			(1U << 5)
#define DPORT_UART2			(1U << 23)
#define DPORT_UART_MEM		(1U << 24)

#define UART1_BASE			0x3FF50000U
#define UART2_BASE			0x3FF6E000U
#define UART1_AHB_FIFO		0x60010000U		/* 書込みは AHB 側の番地を使う（IDF と同じ） */
#define UART2_AHB_FIFO		0x6002E000U
#define UART_FIFO			0x00U
#define UART_INT_ENA		0x0CU
#define UART_CLKDIV			0x14U
#define UART_STATUS			0x1CU
#define UART_CONF0			0x20U
#define UART_CONF1			0x24U
#define UART_MEM_RX_STATUS	0x60U
#define UART_CONF0_8N1_APB	((1U << 27) | (1U << 4) | (3U << 2))
#define UART_FIFO_BYTES		128U
/* 80MHz(APB) / 921600 = 86 + 13/16 */
#define UART_CLKDIV_921600	((13U << 20) | 86U)

typedef struct {
	uint32_t	base, ahb_fifo, signal;		/* TXD と RXD の信号番号は同じ */
	uint_t		tx, rx;
	uint32_t	tx_mux, rx_mux;
} uart_bus_t;

static const uart_bus_t	bus_tab[MBOT2_NUM_BUS] = {
	{ UART1_BASE, UART1_AHB_FIFO, 17U, 23U, 22U, IO_MUX_GPIO23, IO_MUX_GPIO22 },
	{ UART2_BASE, UART2_AHB_FIFO, 198U, 15U, 21U, IO_MUX_GPIO15, IO_MUX_GPIO21 }
};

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

void
mbot2_uart_init(void)
{
	const uint32_t	mask = DPORT_UART1 | DPORT_UART2;
	int				i;

	/*  UART のメモリは UART0 と共用。リセットはせず，クロックだけ入れる */
	wr(DPORT_PERIP_CLK_EN, chip_dport_read(DPORT_PERIP_CLK_EN) | mask | DPORT_UART_MEM);
	wr(DPORT_PERIP_RST_EN, chip_dport_read(DPORT_PERIP_RST_EN) | mask);
	wr(DPORT_PERIP_RST_EN, chip_dport_read(DPORT_PERIP_RST_EN) & ~mask);

	for (i = 0; i < MBOT2_NUM_BUS; i++) {
		const uart_bus_t	*b = &bus_tab[i];

		wr(b->base + UART_INT_ENA, 0U);
		wr(b->base + UART_CLKDIV, UART_CLKDIV_921600);
		wr(b->base + UART_CONF0, UART_CONF0_8N1_APB);
		wr(b->base + UART_CONF1, 0U);

		wr(GPIO_ENABLE_W1TC, 1U << b->rx);
		wr(GPIO_PIN(b->rx), 0U);
		wr(b->rx_mux, IO_MUX_FUNC_GPIO | IO_MUX_IE | IO_MUX_PU);
		wr(GPIO_IN_SEL(b->signal), IN_SEL_MATRIX | b->rx);

		wr(GPIO_OUT_W1TS, 1U << b->tx);
		wr(GPIO_PIN(b->tx), 0U);
		wr(GPIO_OUT_SEL(b->tx), b->signal | OUT_SEL_OEN);
		wr(GPIO_ENABLE_W1TS, 1U << b->tx);
		wr(b->tx_mux, IO_MUX_FUNC_GPIO | IO_MUX_DRV_20MA);
	}
}

void
mbot2_uart_write(int bus, const uint8_t *data, int len)
{
	const uart_bus_t	*b = &bus_tab[bus];

	while (len > 0) {
		if (((rd(b->base + UART_STATUS) >> 16) & 0xFFU) < UART_FIFO_BYTES - 8U) {
			wr(b->ahb_fifo, *data++);
			len--;
		}
	}
}

int
mbot2_uart_read(int bus)
{
	const uart_bus_t	*b = &bus_tab[bus];
	uint32_t			st = rd(b->base + UART_MEM_RX_STATUS);
	uint32_t			rp = (st >> 2) & 0x7FFU, wp = (st >> 13) & 0x7FFU;

	/*  FIFO を DPORT 側の番地で読むとき，RXFIFO_CNT だけでは信用できない（IDF の
	 *  uart_ll_get_rxfifo_len() と同じく読み書きの位置で判断する）。 */
	if (rp == wp && (rd(b->base + UART_STATUS) & 0xFFU) == 0U) {
		return -1;
	}
	return (int) (rd(b->base + UART_FIFO) & 0xFFU);
}

bool
mbot2_uart_rx_driven(int bus)
{
	const uart_bus_t	*b = &bus_tab[bus];
	uint32_t			in;

	wr(b->rx_mux, IO_MUX_FUNC_GPIO | IO_MUX_IE | IO_MUX_PD);
	(void) dly_tsk(1000U);
	in = rd(GPIO_IN);
	wr(b->rx_mux, IO_MUX_FUNC_GPIO | IO_MUX_IE | IO_MUX_PU);
	return (in & (1U << b->rx)) != 0U;
}

void
mbot2_uart_wait_ms(uint32_t ms)
{
	(void) dly_tsk(ms * 1000U);
}
