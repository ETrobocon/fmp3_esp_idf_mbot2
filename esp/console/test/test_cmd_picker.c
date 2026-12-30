/*
 *  esp/demo_cyberpi のコマンド選択（ジョイスティック）のホスト単体テスト
 */
#include <stdio.h>
#include <string.h>
#include "cmd_picker.h"
#include "cyberpi_board.h"

static int	failures;

#define CHECK(cond) do { \
	if (!(cond)) { \
		printf("  %s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
		failures++; \
	} \
} while (0)

#define DT	30U

static picker_t	p;

static int
tap(uint16_t key)
{
	int		c = picker_step(&p, key, DT);

	CHECK(picker_step(&p, 0U, DT) == 0);
	return c;
}

static void
start(void)
{
	picker_init(&p);
	CHECK(picker_step(&p, 0U, DT) == 0);
}

int
main(void)
{
	int		i, n = picker_count(), moved;

	/*  表: 文字は重複せず，説明は 1 行（21 文字）に収まる */
	for (i = 0; i < n; i++) {
		int		j;
		CHECK(strlen(picker_desc(i)) > 0U && strlen(picker_desc(i)) <= 21U);
		for (j = 0; j < i; j++) CHECK(picker_char(i) != picker_char(j));
	}
	CHECK(picker_char(-1) == ' ' && picker_char(n) == ' ');

	start();
	CHECK(tap(CYBERPI_KEY_A) == '1' && tap(CYBERPI_KEY_CENTER) == '1');
	CHECK(tap(CYBERPI_KEY_RIGHT) == 0 && tap(CYBERPI_KEY_A) == '2');
	(void) tap(CYBERPI_KEY_DOWN);
	CHECK(p.index == 1 + PICKER_JUMP);
	(void) tap(CYBERPI_KEY_UP);
	(void) tap(CYBERPI_KEY_LEFT);
	(void) tap(CYBERPI_KEY_LEFT);
	CHECK(p.index == n - 1 && tap(CYBERPI_KEY_A) == 'Q');		/* 端で回る */
	(void) tap(CYBERPI_KEY_B);
	CHECK(p.index == 0);

	/*  A の押しっぱなしで繰り返し送らない */
	CHECK(picker_step(&p, CYBERPI_KEY_A, DT) == '1');
	for (i = 0; i < 100; i++) CHECK(picker_step(&p, CYBERPI_KEY_A, DT) == 0);
	(void) picker_step(&p, 0U, DT);

	/*  右の押しっぱなし 1 秒: 最初の 1 + 0.4 秒後から 0.12 秒ごと */
	for (i = 0; i < 33; i++) (void) picker_step(&p, CYBERPI_KEY_RIGHT, DT);
	moved = p.index;
	CHECK(moved >= 5 && moved <= 7);

	/*  起動時から押されていたボタンは，離すまで効かない */
	picker_init(&p);
	for (i = 0; i < 50; i++) CHECK(picker_step(&p, CYBERPI_KEY_A | CYBERPI_KEY_RIGHT, DT) == 0);
	CHECK(p.index == 0);
	(void) picker_step(&p, 0U, DT);
	CHECK(tap(CYBERPI_KEY_A) == '1');

	if (failures != 0) {
		printf("  %d check(s) failed\n", failures);
		return 1;
	}
	return 0;
}
