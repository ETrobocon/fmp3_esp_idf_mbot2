/*
 *  audio_dsp.c のホスト単体テスト（倍精度の計算と比べる）
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "audio_dsp.h"

#define RATE	16000
#define N		1600
#define PI		3.14159265358979323846

static int	failures;

#define CHECK(cond) do { \
	if (!(cond)) { \
		printf("  %s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
		failures++; \
	} \
} while (0)

int
main(void)
{
	static const int	hz[] = { 440, 1000, 2000, 3000 };
	static int16_t		s[N];
	int					i, k, p, bad = 0;
	uint32_t			phase, step;

	for (p = 0; p < 65536; p++) {
		bad += fabs(audio_sin((uint16_t) p) - 32767 * sin(2 * PI * p / 65536)) > 12;
	}
	CHECK(bad == 0);

	/*  位相を足していけば，その周波数の波になる */
	step = audio_step(440, RATE);
	for (phase = 0, i = 0, bad = 0; i < RATE; i++, phase += step) {
		bad += fabs(audio_sin((uint16_t) (phase >> 16)) - 32767 * sin(2 * PI * 440 * i / RATE)) > 20;
	}
	CHECK(bad == 0);

	/*  直流分 + 振幅 k*1000 の 4 音: 混ざっていても，それぞれの振幅が出る */
	for (i = 0; i < N; i++) {
		double	v = 500;
		for (k = 0; k < 4; k++) v += (k + 1) * 1000 * sin(2 * PI * hz[k] * i / RATE + k);
		s[i] = (int16_t) lrint(v);
	}
	for (k = 0; k < 4; k++) {
		CHECK(abs(audio_tone_level(s, N, hz[k], RATE) - (k + 1) * 1000) <= 5);
	}
	CHECK(audio_tone_level(s, N, 1500, RATE) <= 5);
	CHECK(abs(audio_rms(s, N) - (int) (1000 * sqrt((1 + 4 + 9 + 16) / 2.0))) <= 2);

	for (i = 0; i < N; i++) s[i] = (i % 2) ? 32767 : -32768;	/* 最大の入力 */
	CHECK(audio_rms(s, N) >= 32767 && audio_peak(s, N) >= 32767);
	CHECK(audio_tone_level(s, N, 1000, RATE) <= 5);
	for (i = 0; i < N; i++) s[i] = -7;
	CHECK(audio_rms(s, N) == 0 && audio_peak(s, N) == 0);

	return failures != 0;
}
