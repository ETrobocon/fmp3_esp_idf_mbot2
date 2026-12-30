/*
 *  esp/cyberpi_api の I2C・エキスパンダ・LCD のホスト単体テスト
 *  （相手は fake_cyberpi.c。引数にファイル名を渡すと最後の画面を PPM で書く）
 */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "cyberpi_board.h"
#include "cyberpi_i2c.h"
#include "cyberpi_imu.h"
#include "cyberpi_lcd.h"
#include "cmd_picker.h"
#include "fake_cyberpi.h"

static int	failures;

#define CHECK(cond) do { \
	if (!(cond)) { \
		printf("  %s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
		failures++; \
	} \
} while (0)

static void
test_i2c(void)
{
	uint8_t	v = 0U;

	fake_reset();
	cyberpi_i2c_init();
	CHECK(cyberpi_i2c_write(0x58U, 0x03U, 0xA5U) && fake.aw[0][0x03] == 0xA5U);
	CHECK(cyberpi_i2c_read(0x58U, 0x03U, &v) && v == 0xA5U);
	CHECK(cyberpi_i2c_read(0x5BU, 0x10U, &v) && v == 0x23U);
	CHECK(!cyberpi_i2c_write(0x22U, 0x00U, 0x00U));			/* 居ない番地 */
	CHECK(fake.i2c_errors == 0);

	fake.nack_next = CYBERPI_I2C_TRIES - 1;					/* 一時的な失敗は送り直す */
	CHECK(cyberpi_i2c_write(0x58U, 0x03U, 0x11U) && fake.aw[0][0x03] == 0x11U);
	fake.nack_next = CYBERPI_I2C_TRIES;
	CHECK(!cyberpi_i2c_write(0x58U, 0x03U, 0x22U) && fake.aw[0][0x03] == 0x11U);

	fake.stretch = 5;
	CHECK(cyberpi_i2c_read(0x58U, 0x03U, &v) && v == 0x11U);
	fake.stretch = 1000000;									/* SCL が L のまま: 戻ってくること */
	CHECK(!cyberpi_i2c_read(0x58U, 0x03U, &v));
}

static void
test_i2c_bus_recovery(void)
{
	uint8_t	v = 0U;

	fake_reset();
	fake.sda_stuck_clocks = 7;
	cyberpi_i2c_init();
	CHECK(fake.sda_stuck_clocks == 0);
	CHECK(cyberpi_i2c_read(0x58U, 0x10U, &v) && v == 0x23U);
}

static void
test_board(void)
{
	uint16_t	k = 0xFFFFU;

	fake_reset();
	CHECK(cyberpi_board_init());
	CHECK(fake.aw[0][0x04] == 0xFFU && fake.aw[0][0x05] == 0x01U);	/* 入出力の向き */
	CHECK((fake.aw[0][0x03] & 0x08U) == 0U);						/* アンプは止めておく */
	CHECK(cyberpi_board_check());
	CHECK(cyberpi_buttons(&k) && k == 0U);

	fake.in0 = (uint8_t) ~(1U << 6);		/* A */
	CHECK(cyberpi_buttons(&k) && k == CYBERPI_KEY_A);
	fake.in0 = (uint8_t) ~(1U << 0);
	CHECK(cyberpi_buttons(&k) && k == CYBERPI_KEY_LEFT);
	fake.in0 = 0xFFU;
	fake.in1 = 0xFEU;						/* Menu */
	CHECK(cyberpi_buttons(&k) && k == CYBERPI_KEY_MENU);

	CHECK(cyberpi_led(4, 1U, 2U, 3U));
	CHECK(fake.aw[1][0x2C] == 1U && fake.aw[1][0x2D] == 2U && fake.aw[1][0x2E] == 3U);

	fake.aw[0][0x04] = 0U;					/* エキスパンダだけがリセットされた */
	CHECK(!cyberpi_board_check());

	fake_reset();
	fake.absent = true;
	CHECK(!cyberpi_board_init());
}

static void
imu_raw(const int16_t v[7])
{
	int		i;

	for (i = 0; i < 7; i++) {
		fake.aw[2][0x3B + 2 * i] = (uint8_t) ((uint16_t) v[i] >> 8);
		fake.aw[2][0x3C + 2 * i] = (uint8_t) v[i];
	}
}

static void
test_imu(void)
{
	static const int16_t	flat[7] = { 0, 0, 8192, 0, 0, 0, 0 };
	static const int16_t	mix[7] = { 8192, -4096, 2048, 999, 16384, -16384, 1638 };
	cyberpi_imu_t			v;
	uint8_t					id = 0xFFU;
	int32_t					roll, pitch;
	double					deg = 3.14159265358979 / 180.0, r, p, x, y, z;
	int						i, j;

	fake_reset();
	CHECK(!cyberpi_imu_init(&id) && id == 0U);				/* 知らない ID には書かない */
	CHECK(fake.writes == 0);
	fake.aw[2][0x75] = 0x2EU;
	fake.aw[2][0x6B] = 0x40U;
	CHECK(cyberpi_imu_init(&id) && id == 0x2EU);
	CHECK(fake.aw[2][0x6B] == 0U && fake.aw[2][0x1A] == 1U && fake.aw[2][0x1B] == 0x18U
			&& fake.aw[2][0x1C] == 8U && fake.aw[2][0x19] == 9U);

	imu_raw(flat);
	CHECK(cyberpi_imu_read(&v) && v.acc[0] == 0 && v.acc[1] == 0 && v.acc[2] == -1000);
	cyberpi_imu_tilt(&v, &roll, &pitch);
	CHECK(roll == 0 && pitch == 0);
	imu_raw(mix);
	CHECK(cyberpi_imu_read(&v));
	CHECK(v.acc[0] == -500 && v.acc[1] == -1000 && v.acc[2] == -250);
	CHECK(v.gyro[0] == 100000 && v.gyro[1] == 100000 && v.gyro[2] == 9997);
	CHECK(fake.i2c_errors == 0);
	/*  連続読出しの後も，番地の進まない相手を普通に読める */
	CHECK(cyberpi_i2c_read(0x58U, 0x10U, &id) && id == 0x23U);

	/*  mBot2 で記録した値: 前を上げると pitch，左側を上げると roll が正 */
	v.acc[0] = -26; v.acc[1] = -690; v.acc[2] = -705;
	cyberpi_imu_tilt(&v, &roll, &pitch);
	CHECK(pitch > 430 && pitch < 460 && roll > -30 && roll < 0);
	v.acc[0] = 616; v.acc[1] = -37; v.acc[2] = -758;
	cyberpi_imu_tilt(&v, &roll, &pitch);
	CHECK(roll > 380 && roll < 400 && pitch > 0 && pitch < 30);

	/*  傾きは倍精度の atan2 と 0.2 度以内で合う（値の丸めを含む） */
	for (i = -89; i <= 89; i += 2) for (j = -179; j <= 179; j += 2) {
		y = -sin(i * deg);
		x = cos(i * deg) * sin(j * deg);
		z = -cos(i * deg) * cos(j * deg);
		v.acc[0] = (int32_t) lrint(x * 1000);
		v.acc[1] = (int32_t) lrint(y * 1000);
		v.acc[2] = (int32_t) lrint(z * 1000);
		cyberpi_imu_tilt(&v, &roll, &pitch);
		p = atan2(-v.acc[1], hypot(v.acc[0], v.acc[2])) / deg;
		r = atan2(v.acc[0], copysign(hypot(v.acc[1], v.acc[2]), -v.acc[2])) / deg;
		if (fabs(pitch / 10.0 - p) > 0.2 || fabs(remainder(roll / 10.0 - r, 360.0)) > 0.2) {
			printf("  tilt %d %d: %d %d / %.2f %.2f\n", i, j, (int) roll, (int) pitch, r, p);
			failures++;
			return;
		}
	}
	fake.absent = true;
	CHECK(!cyberpi_imu_read(&v));
}

static void
test_yaw(void)
{
	static const int16_t	still[7] = { 0, 0, 8192, 0, 164, -82, 33 };		/* 静止時のずれ */
	static const int16_t	turn[7] = { 0, 0, 8192, 0, 164, -82, 33 + 1475 };	/* +90 度/秒 */
	cyberpi_yaw_t			y;
	cyberpi_imu_t			v;
	int						i;

	fake_reset();
	cyberpi_yaw_init(&y);
	imu_raw(still);
	CHECK(cyberpi_yaw_zero(&y) && y.zero_ok && fake.ms == 500U && cyberpi_yaw_ddeg(&y) == 0);
	for (i = 0; i < 100; i++) {
		CHECK(cyberpi_imu_read(&v));
		cyberpi_yaw_update(&y, &v, 10000U);
	}
	CHECK(v.gyro[0] == 0 && v.gyro[1] == 0 && v.gyro[2] == 0 && cyberpi_yaw_ddeg(&y) == 0);
	imu_raw(turn);
	for (i = 0; i < 100; i++) {
		CHECK(cyberpi_imu_read(&v));
		cyberpi_yaw_update(&y, &v, 10000U);
	}
	CHECK(cyberpi_yaw_ddeg(&y) > 890 && cyberpi_yaw_ddeg(&y) < 901);
	fake.shake = 0x04U;							/* 動いている: yaw は 0 に戻すが，ずれは前の値を残す */
	i = y.zero[2];
	CHECK(!cyberpi_yaw_zero(&y) && y.zero_ok && y.zero[2] == i && cyberpi_yaw_ddeg(&y) == 0);
	fake.absent = true;							/* 読めない: 何も変えない */
	y.sum = 10000000;
	CHECK(!cyberpi_yaw_zero(&y) && cyberpi_yaw_ddeg(&y) == 1);
}

static int
count_px(int x, int y, int w, int h, uint16_t c)
{
	int		i, j, n = 0;

	for (j = 0; j < h; j++) for (i = 0; i < w; i++) n += fake_px(x + i, y + j) == c;
	return n;
}

static void
test_lcd(void)
{
	static const uint16_t	img[4] = { 0x1234U, 0xF800U, 0x07E0U, 0x001FU };
	int						writes;

	fake_reset();
	CHECK(cyberpi_board_init() && cyberpi_lcd_init());
	CHECK(fake.awake && fake.display_on && fake.colmod == 0x05U && fake.madctl == 0xA8U);
	CHECK((fake.aw[0][0x03] & 0x80U) != 0U);					/* バックライト */
	CHECK(count_px(0, 0, 128, 128, 0x0000U) == 128 * 128);

	CHECK(cyberpi_lcd_fill(10, 20, 30, 40, 0x1234U));
	CHECK(count_px(10, 20, 30, 40, 0x1234U) == 1200);
	CHECK(count_px(0, 0, 128, 128, 0x1234U) == 1200);			/* 外を汚さない */

	CHECK(cyberpi_lcd_image(126, 126, 2, 2, img));
	CHECK(fake_px(126, 126) == img[0] && fake_px(127, 126) == img[1]);
	CHECK(fake_px(126, 127) == img[2] && fake_px(127, 127) == img[3]);

	/*  '1' の字形: 縦棒（3 列目）が 7 画素，最下行は背景 */
	CHECK(cyberpi_lcd_text(0, 0, "1", 1, 1, 0xFFFFU, 0x0010U));
	CHECK(count_px(2, 0, 1, 7, 0xFFFFU) == 7 && count_px(0, 7, 6, 1, 0x0010U) == 6);

	CHECK(!cyberpi_lcd_fill(100, 0, 29, 1, 0U));				/* はみ出しは断る */
	CHECK(!cyberpi_lcd_fill(0, 0, 0, 1, 0U));

	/*  1 つの矩形の I2C 書込みは D/C の切替え 6 回まで */
	writes = fake.writes;
	CHECK(cyberpi_lcd_fill(0, 0, 128, 128, 0U));
	CHECK(fake.writes - writes <= 6);
	CHECK(fake.spi_errors == 0 && fake.i2c_errors == 0);
}

static void
dump_screen(const char *path)
{
	static const char	term[] =
		"task1_1 is running (0" "01).   |             "
		"0123456789ABCDEFGHIJK" "abcdefghijklmnopqrstu";
	char				cells[42];
	FILE				*f = fopen(path, "wb");
	int					i, x, y;

	if (f == NULL) return;
	(void) cyberpi_lcd_text(0, 0, term, 21, 4, 0xC618U, 0U);
	memset(cells, ' ', sizeof(cells));
	for (i = 0; i < 21; i++) cells[i] = picker_char(12 - 10 + i);
	memcpy(cells + 21, picker_desc(12), strlen(picker_desc(12)));
	(void) cyberpi_lcd_text(0, 112, cells, 21, 2, 0xFFFFU, 0x0010U);
	cells[0] = picker_char(12);
	(void) cyberpi_lcd_text(60, 112, cells, 1, 1, 0U, 0xFFE0U);
	fprintf(f, "P6 128 128 255\n");
	for (y = 0; y < 128; y++) for (x = 0; x < 128; x++) {
		uint16_t	c = fake_px(x, y);
		fputc((c >> 11) << 3, f); fputc(((c >> 5) & 63) << 2, f); fputc((c & 31) << 3, f);
	}
	fclose(f);
}

int
main(int argc, char **argv)
{
	test_i2c();
	test_i2c_bus_recovery();
	test_board();
	test_imu();
	test_yaw();
	test_lcd();
	if (argc > 1) dump_screen(argv[1]);
	if (failures != 0) {
		printf("  %d check(s) failed\n", failures);
		return 1;
	}
	return 0;
}
