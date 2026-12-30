/*
 *  line_follow.c のホスト単体テスト
 *
 *  後半は 2 輪車の簡単な模型で線を追えるかを見る。寸法（輪距・センサーの位置と間隔）は
 *  おおよその値で，実機の走りを保証するものではない。
 */
#include <math.h>
#include <stdio.h>
#include "line_follow.h"

#define CHECK(c) do { if (!(c)) { printf("  %s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #c); return 1; } } while (0)

static int
test_step(void)
{
	line_follow_t	lf;
	int				l, r, i;

	line_follow_init(&lf);
	CHECK(line_follow_step(&lf, 0x9U, 0, 20U, &l, &r) == LINE_RUN && l == 30 && r == 30);
	/*  車体が右にずれた（正）→ 左へ曲がる = 右が速い */
	CHECK(line_follow_step(&lf, 0x9U, 128, 20U, &l, &r) == LINE_RUN && l == 15 && r == 45);
	CHECK(line_follow_step(&lf, 0x9U, -128, 20U, &l, &r) == LINE_RUN && l == 45 && r == 15);
	CHECK(line_follow_step(&lf, 0x9U, 512, 20U, &l, &r) == LINE_RUN && l == -30 && r == 60);
	CHECK(line_follow_step(&lf, 0x9U, -32768, 20U, &l, &r) == LINE_RUN && l == 60 && r == -60);
	/*  見失うと最後の向きへ曲がり続け，LINE_LOST_MS を超えたら止まる */
	CHECK(line_follow_step(&lf, 0x7U, 128, 20U, &l, &r) == LINE_RUN);
	for (i = 0; i < 25; i++) {
		CHECK(line_follow_step(&lf, 0xFU, 0, 20U, &l, &r) == LINE_RUN && l == 15 && r == 45);
	}
	CHECK(line_follow_step(&lf, 0xFU, 0, 20U, &l, &r) == LINE_LOST && l == 0 && r == 0);
	/*  途中で見えれば数え直す */
	line_follow_init(&lf);
	for (i = 0; i < 100; i++) {
		CHECK(line_follow_step(&lf, (i % 20 == 0) ? 0x9U : 0xFU, 0, 20U, &l, &r) == LINE_RUN);
	}
	/*  黒が続く: 真っすぐ進み，同じ時間で止まる */
	line_follow_init(&lf);
	CHECK(line_follow_step(&lf, 0x3U, 200, 20U, &l, &r) == LINE_RUN);
	for (i = 0; i < 25; i++) {
		CHECK(line_follow_step(&lf, 0U, 200, 20U, &l, &r) == LINE_RUN && l == 30 && r == 30);
	}
	CHECK(line_follow_step(&lf, 0U, 0, 20U, &l, &r) == LINE_BLACK && l == 0 && r == 0);
	return 0;
}

/* 半径 radius(mm) の円（0 なら直線）を左回りに seconds 秒追う。最大のずれ(mm)を返す。負: 止まった */
static double
simulate(double radius, double start_mm, double seconds)
{
	const double	pi = 3.14159265358979, track = 115.0, ahead = 60.0, mm_per_deg = 200.0 / 360.0;
	double			x = 0.0, y = -start_mm, th = 0.0, e, t, v, w, worst = 0.0;
	line_follow_t	lf;
	int				l = 0, r = 0, i;

	line_follow_init(&lf);
	for (t = 0.0; t < seconds; t += 0.02) {
		double		sx = x + ahead * cos(th), sy = y + ahead * sin(th);
		uint32_t	white = 0U;
		int32_t		offset;

		/*  e: 線から右へのずれ。円の中心は (0, radius) */
		e = (radius == 0.0) ? -sy : hypot(sx, sy - radius) - radius;
		for (i = 0; i < 4; i++) {
			/*  R2 R1 L1 L2 の順に，右から 22.5, 7.5, -7.5, -22.5mm。線の幅は 20mm */
			if (fabs(e + 22.5 - 15.0 * i) > 10.0) {
				white |= 1U << i;
			}
		}
		offset = (int32_t) fmax(-512.0, fmin(512.0, e / 30.0 * 512.0));
		if (line_follow_step(&lf, white, offset, 20U, &l, &r) != LINE_RUN) {
			return -1.0;
		}
		if (t > 2.0) {
			worst = fmax(worst, fabs(e));
		}
		v = (l + r) / 2.0 * 6.0 * mm_per_deg;
		w = (r - l) * 6.0 * mm_per_deg / track;
		x += v * cos(th) * 0.02;
		y += v * sin(th) * 0.02;
		th = fmod(th + w * 0.02, 2.0 * pi);
	}
	return worst;
}

static int
test_simulation(void)
{
	double	e;

	e = simulate(0.0, 15.0, 10.0);
	CHECK(e >= 0.0 && e < 5.0);
	e = simulate(0.0, -15.0, 10.0);
	CHECK(e >= 0.0 && e < 5.0);
	e = simulate(300.0, 0.0, 30.0);
	CHECK(e >= 0.0 && e < 20.0);
	e = simulate(150.0, 0.0, 30.0);
	CHECK(e >= 0.0 && e < 20.0);
	CHECK(simulate(0.0, 200.0, 10.0) < 0.0);		/* 線の無い所では止まる */
	return 0;
}

int
main(void)
{
	return test_step() | test_simulation();
}
