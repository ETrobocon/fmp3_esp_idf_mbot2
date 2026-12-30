/*
 *  音の生成と分析。説明は audio_dsp.h。
 */
#include "audio_dsp.h"

/* sin の 1/4 周を 64 等分した値 */
static const int16_t	quarter[65] = {
	0, 804, 1608, 2410, 3212, 4011, 4808, 5602,
	6393, 7179, 7962, 8739, 9512, 10278, 11039, 11793,
	12539, 13279, 14010, 14732, 15446, 16151, 16846, 17530,
	18204, 18868, 19519, 20159, 20787, 21403, 22005, 22594,
	23170, 23731, 24279, 24811, 25329, 25832, 26319, 26790,
	27245, 27683, 28105, 28510, 28898, 29268, 29621, 29956,
	30273, 30571, 30852, 31113, 31356, 31580, 31785, 31971,
	32137, 32285, 32412, 32521, 32609, 32678, 32728, 32757,
	32767,
};

int32_t
audio_sin(uint16_t phase)
{
	uint32_t	p = phase & 0x3FFFU;
	int32_t		a, b, v;

	if ((phase & 0x4000U) != 0U) {
		p = 0x4000U - p;
	}
	a = quarter[p >> 8];
	b = (p >> 8 < 64U) ? quarter[(p >> 8) + 1U] : a;
	v = a + (b - a) * (int32_t) (p & 0xFFU) / 256;
	return ((phase & 0x8000U) != 0U) ? -v : v;
}

uint32_t
audio_step(uint32_t hz, uint32_t rate)
{
	return (uint32_t) (((uint64_t) hz << 32) / rate);
}

static uint32_t
isqrt64(uint64_t v)
{
	uint64_t	r = 0U, bit = (uint64_t) 1U << 62;

	while (bit > v) {
		bit >>= 2;
	}
	for (; bit != 0U; bit >>= 2) {
		if (v >= r + bit) {
			v -= r + bit;
			r = (r >> 1) + bit;
		}
		else {
			r >>= 1;
		}
	}
	return (uint32_t) r;
}

static int32_t
mean(const int16_t *s, int n)
{
	int64_t	sum = 0;
	int		i;

	for (i = 0; i < n; i++) {
		sum += s[i];
	}
	return (int32_t) (sum / n);
}

int32_t
audio_rms(const int16_t *s, int n)
{
	int32_t		m = mean(s, n), d;
	uint64_t	sum = 0U;
	int			i;

	for (i = 0; i < n; i++) {
		d = s[i] - m;
		sum += (uint64_t) ((int64_t) d * d);
	}
	return (int32_t) isqrt64(sum / (uint64_t) n);
}

int32_t
audio_peak(const int16_t *s, int n)
{
	int32_t	m = mean(s, n), d, max = 0;
	int		i;

	for (i = 0; i < n; i++) {
		d = s[i] - m;
		d = (d < 0) ? -d : d;
		max = (d > max) ? d : max;
	}
	return max;
}

int32_t
audio_tone_level(const int16_t *s, int n, uint32_t hz, uint32_t rate)
{
	uint32_t	step = audio_step(hz, rate), phase = 0U;
	int64_t		re = 0, im = 0;
	int			i;

	for (i = 0; i < n; i++) {
		re += (int64_t) s[i] * audio_sin((uint16_t) ((phase >> 16) + 0x4000U));
		im += (int64_t) s[i] * audio_sin((uint16_t) (phase >> 16));
		phase += step;
	}
	re = re / n / 16384;		/* 正弦の振幅 32767 と，平均の 1/2 を戻す */
	im = im / n / 16384;
	return (int32_t) isqrt64((uint64_t) (re * re) + (uint64_t) (im * im));
}
