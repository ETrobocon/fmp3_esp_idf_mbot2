/*
 *  サーボを少しずつ動かすときの判断。説明は arm_jog.h。
 */
#include "arm_jog.h"

void
arm_jog_init(arm_jog_t *j)
{
	j->deg = -1;
	j->wait = true;
}

bool
arm_jog_step(arm_jog_t *j, bool inc, bool dec)
{
	int		next;

	if (inc == dec) {
		j->wait = j->wait && inc;
		return false;
	}
	if (j->wait) {
		return false;
	}
	if (j->deg < 0) {
		j->deg = j->first;
		j->wait = true;
		return true;
	}
	next = j->deg + (inc ? 1 : -1);
	if (next < j->min || next > j->max) {
		return false;
	}
	j->deg = next;
	return true;
}
