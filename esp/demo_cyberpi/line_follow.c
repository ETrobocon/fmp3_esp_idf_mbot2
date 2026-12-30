/*
 *  白地の黒線を追う制御。説明は line_follow.h。
 */
#include "line_follow.h"

static int
clamp(int32_t v)
{
	return (v > LINE_MAX_RPM) ? LINE_MAX_RPM : (v < -LINE_MAX_RPM) ? -LINE_MAX_RPM : (int) v;
}

void
line_follow_init(line_follow_t *lf)
{
	lf->offset = 0;
	lf->white_ms = lf->black_ms = 0U;
}

line_result_t
line_follow_step(line_follow_t *lf, uint32_t white, int32_t offset, uint32_t dt_ms,
				 int *left_rpm, int *right_rpm)
{
	int32_t	steer;

	*left_rpm = *right_rpm = 0;
	lf->white_ms = (white == LINE_ALL_WHITE) ? lf->white_ms + dt_ms : 0U;
	lf->black_ms = (white == LINE_ALL_BLACK) ? lf->black_ms + dt_ms : 0U;
	if (lf->white_ms > LINE_LOST_MS) {
		return LINE_LOST;
	}
	if (lf->black_ms > LINE_LOST_MS) {
		return LINE_BLACK;
	}
	if (white == LINE_ALL_BLACK) {
		steer = 0;						/* 交差は真っすぐ抜ける */
	}
	else {
		if (white != LINE_ALL_WHITE) {
			lf->offset = offset;
		}
		/*  全部白なら，最後に見えていた側へ曲がり続けて探す */
		steer = lf->offset * (2 * LINE_BASE_RPM) / LINE_OFFSET_FULL;
	}
	/*  offset が正 = 車体が線の右にある → 左へ曲がる */
	*left_rpm = clamp(LINE_BASE_RPM - steer);
	*right_rpm = clamp(LINE_BASE_RPM + steer);
	return LINE_RUN;
}
