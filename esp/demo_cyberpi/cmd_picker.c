/*
 *  コマンド選択。説明は cmd_picker.h。
 */
#include <stddef.h>
#include "cmd_picker.h"
#include "cyberpi_board.h"

/*
 *  sample1 の対話コマンドのうち 2 コアで意味のあるもの（fmp3_core/sample/sample1.c
 *  冒頭の一覧）。よく使う順に並べ，カーネルを止める 'Z' と 'Q' は最後に置く。
 */
static const struct {
	char		c;
	const char	*desc;
} commands[] = {
	{ '1', "target: TASKn_1" },
	{ '2', "target: TASKn_2" },
	{ '3', "target: TASKn_3" },
	{ '4', "tasks of class 1" },
	{ '5', "tasks of class 2" },
	{ '8', "processor PRC1" },
	{ '9', "processor PRC2" },
	{ 'a', "act_tsk" },
	{ 'A', "can_act" },
	{ 'e', "ext_tsk" },
	{ 't', "ter_tsk" },
	{ '>', "chg_pri HIGH" },
	{ '=', "chg_pri MID" },
	{ '<', "chg_pri LOW" },
	{ 'G', "get_pri" },
	{ 's', "slp_tsk" },
	{ 'S', "tslp_tsk 10s" },
	{ 'w', "wup_tsk" },
	{ 'W', "can_wup" },
	{ 'l', "rel_wai" },
	{ 'u', "sus_tsk" },
	{ 'm', "rsm_tsk" },
	{ 'd', "dly_tsk 10s" },
	{ 'x', "ras_ter" },
	{ 'y', "dis_ter" },
	{ 'Y', "ena_ter" },
	{ 'r', "rotate ready queue" },
	{ 'c', "start cyclic" },
	{ 'C', "stop cyclic" },
	{ 'b', "start alarm 5s" },
	{ 'B', "stop alarm" },
	{ 'V', "read fch_hrt twice" },
	{ 'v', "show service calls" },
	{ 'q', "hide service calls" },
	{ 'z', "raise CPU exception" },
	{ 'Z', "exception, CPU locked" },
	{ 'Q', "exit kernel (reboot)" },
};

#define NUM_COMMANDS	((int) (sizeof(commands) / sizeof(commands[0])))
#define KEY_MOVE		(CYBERPI_KEY_LEFT | CYBERPI_KEY_RIGHT \
							| CYBERPI_KEY_UP | CYBERPI_KEY_DOWN)
#define KEY_SEND		(CYBERPI_KEY_A | CYBERPI_KEY_CENTER)

void
picker_init(picker_t *p)
{
	p->index = 0;
	p->prev = CYBERPI_KEY_ALL;	/* 起動時に押されていたボタンは離すまで無視する */
	p->hold_ms = PICKER_REPEAT_FIRST;
}

static void
move(picker_t *p, uint16_t dir)
{
	int		d = 0;

	if ((dir & CYBERPI_KEY_RIGHT) != 0U) {
		d += 1;
	}
	if ((dir & CYBERPI_KEY_LEFT) != 0U) {
		d -= 1;
	}
	if ((dir & CYBERPI_KEY_DOWN) != 0U) {
		d += PICKER_JUMP;
	}
	if ((dir & CYBERPI_KEY_UP) != 0U) {
		d -= PICKER_JUMP;
	}
	p->index = (p->index + d + NUM_COMMANDS) % NUM_COMMANDS;
}

int
picker_step(picker_t *p, uint16_t keys, uint32_t elapsed_ms)
{
	uint16_t	pressed = (uint16_t) (keys & ~p->prev);
	uint16_t	dir = keys & KEY_MOVE;
	int			c = 0;

	if ((pressed & KEY_MOVE) != 0U) {
		move(p, pressed & KEY_MOVE);
		p->hold_ms = PICKER_REPEAT_FIRST;
	}
	else if (dir != 0U && dir == (p->prev & KEY_MOVE) && p->prev != CYBERPI_KEY_ALL) {
		if (p->hold_ms <= elapsed_ms) {
			move(p, dir);
			p->hold_ms = PICKER_REPEAT_NEXT;
		}
		else {
			p->hold_ms -= elapsed_ms;
		}
	}
	if ((pressed & CYBERPI_KEY_B) != 0U) {
		p->index = 0;
	}
	if ((pressed & KEY_SEND) != 0U) {
		c = (unsigned char) commands[p->index].c;
	}
	p->prev = (p->prev == CYBERPI_KEY_ALL && keys != 0U) ? CYBERPI_KEY_ALL : keys;
	return c;
}

int
picker_count(void)
{
	return NUM_COMMANDS;
}

char
picker_char(int index)
{
	return (index >= 0 && index < NUM_COMMANDS) ? commands[index].c : ' ';
}

const char *
picker_desc(int index)
{
	return (index >= 0 && index < NUM_COMMANDS) ? commands[index].desc : "";
}
