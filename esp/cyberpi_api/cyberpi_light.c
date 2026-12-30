/*
 *  CyberPi 内蔵の光センサー。説明は cyberpi_light.h。
 *
 *  ピンは Makeblock 公式ライブラリ CyberPi-Library-for-Arduino の定義による（コードは
 *  写していない）。ESP32 のレジスタは ESP-IDF v5.5.4 の components/soc/esp32/register/soc/
 *  {sens,rtc_io,gpio}_reg.h，使い方は hal/esp32/include/hal/adc_ll.h で確かめた。
 */
#include <kernel.h>
#include <sil.h>
#include "cyberpi_light.h"

#define ADC_CH				5U				/* GPIO33 */

#define SENS_SAR_READ_CTRL	0x3FF48800U
#define SAR1_DATA_INV		(1U << 28)
#define SAR1_DIG_FORCE		(1U << 27)
#define SAR1_SAMPLE_BIT_12	(3U << 16)
#define SAR1_CLK_DIV_MASK	0xFFU
#define SENS_SAR_MEAS_WAIT1	0x3FF48808U
#define SENS_SAR_MEAS_WAIT2	0x3FF4880CU
#define FORCE_XPD_SAR_ON	(3U << 18)
#define FORCE_XPD_AMP_MASK	(3U << 16)
#define FORCE_XPD_AMP_OFF	(2U << 16)
#define AMP_WAIT3_MASK		0xFFFFU
#define SENS_SAR_MEAS_CTRL	0x3FF48810U
#define AMP_FSM_MASK		0xFFF0U			/* RST_FB・SHORT_REF・SHORT_REF_GND */
#define SENS_SAR_START_FORCE	0x3FF4882CU
#define SAR1_BIT_WIDTH_12	(3U << 0)
#define SENS_SAR_ATTEN1		0x3FF48834U
#define ATTEN_12DB			(3U << (2U * ADC_CH))
#define SENS_SAR_SLAVE_ADDR1	0x3FF4883CU
#define MEAS_STATUS_MASK	(0xFFU << 22)
#define SENS_SAR_MEAS_START1	0x3FF48854U
#define SAR1_EN_PAD_FORCE	(1U << 31)
#define SAR1_EN_PAD			(1U << (19U + ADC_CH))
#define MEAS1_START_FORCE	(1U << 18)
#define MEAS1_START			(1U << 17)
#define MEAS1_DONE			(1U << 16)
#define MEAS1_DATA_MASK		0xFFFFU

#define GPIO_ENABLE1_W1TC	0x3FF44034U		/* GPIO32〜39 */
#define RTC_IO_XTAL_32K_PAD	0x3FF4848CU		/* GPIO33 は 32K_XN */
#define X32N_RDE			(1U << 28)
#define X32N_RUE			(1U << 27)
#define XPD_XTAL_32K		(1U << 19)
#define X32N_MUX_RTC		(1U << 18)
#define X32N_FUN_SEL_MASK	(3U << 15)
#define X32N_FUN_IE			(1U << 11)

#define AVERAGE				16				/* 1 回の読取りで平均する変換の数 */
#define WAIT_LOOPS			1000			/* 1us ずつ。変換は数十 us で終わる */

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

static bool
wait_bits(uint32_t addr, uint32_t mask, uint32_t val)
{
	int		i;

	for (i = 0; i < WAIT_LOOPS; i++) {
		if ((rd(addr) & mask) == val) {
			return true;
		}
		sil_dly_nse(1000U);
	}
	return false;
}

void
cyberpi_light_init(void)
{
	/*  ピンをアナログ入力にする（出力・デジタル入力・プルアップ・プルダウンを切る） */
	wr(GPIO_ENABLE1_W1TC, 1U << (33U - 32U));
	wr(RTC_IO_XTAL_32K_PAD, (rd(RTC_IO_XTAL_32K_PAD)
			& ~(X32N_RDE | X32N_RUE | XPD_XTAL_32K | X32N_FUN_SEL_MASK | X32N_FUN_IE))
			| X32N_MUX_RTC);

	/*  電源を入れたままにし，使わない前置増幅器を切る */
	wr(SENS_SAR_MEAS_WAIT1, (1U << 16) | 1U);
	wr(SENS_SAR_MEAS_WAIT2, (rd(SENS_SAR_MEAS_WAIT2) & ~(FORCE_XPD_AMP_MASK | AMP_WAIT3_MASK))
			| FORCE_XPD_SAR_ON | FORCE_XPD_AMP_OFF | 1U);
	wr(SENS_SAR_MEAS_CTRL, rd(SENS_SAR_MEAS_CTRL) & ~AMP_FSM_MASK);

	/*  12 ビット・入力範囲は最大（減衰 12dB） */
	wr(SENS_SAR_READ_CTRL, (rd(SENS_SAR_READ_CTRL) & ~(SAR1_DIG_FORCE | SAR1_CLK_DIV_MASK))
			| SAR1_DATA_INV | SAR1_SAMPLE_BIT_12 | 1U);
	wr(SENS_SAR_START_FORCE, rd(SENS_SAR_START_FORCE) | SAR1_BIT_WIDTH_12);
	wr(SENS_SAR_ATTEN1, rd(SENS_SAR_ATTEN1) | ATTEN_12DB);
	wr(SENS_SAR_MEAS_START1, SAR1_EN_PAD_FORCE | SAR1_EN_PAD | MEAS1_START_FORCE);
}

bool
cyberpi_light_read(int32_t *val)
{
	const uint32_t	idle = SAR1_EN_PAD_FORCE | SAR1_EN_PAD | MEAS1_START_FORCE;
	uint32_t		sum = 0U;
	int				i;

	for (i = 0; i < AVERAGE; i++) {
		if (!wait_bits(SENS_SAR_SLAVE_ADDR1, MEAS_STATUS_MASK, 0U)) {
			return false;
		}
		wr(SENS_SAR_MEAS_START1, idle);
		wr(SENS_SAR_MEAS_START1, idle | MEAS1_START);
		if (!wait_bits(SENS_SAR_MEAS_START1, MEAS1_DONE, MEAS1_DONE)) {
			return false;
		}
		sum += rd(SENS_SAR_MEAS_START1) & MEAS1_DATA_MASK;
	}
	*val = (int32_t) ((sum + AVERAGE / 2U) / AVERAGE);
	return true;
}
