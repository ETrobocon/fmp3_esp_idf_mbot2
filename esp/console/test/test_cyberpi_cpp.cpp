/*
 *  C++ API（esp/cyberpi_api_cpp）のホスト単体テスト
 *
 *  C 言語 API とカーネルは偽物にして，C++ の層だけを試す。C 言語 API が送るバイト列は
 *  test_mbot2_shield.c，本体の装置の扱いは test_cyberpi_board.c で確かめている。
 */
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <new>
#include "cyberpi.h"
#include "Battery.h"
#include "Button.h"
#include "Clock.h"
#include "ColorSensor.h"
#include "Display.h"
#include "IMU.h"
#include "Light.h"
#include "Motor.h"
#include "Servo.h"
#include "Speaker.h"
#include "UltrasonicSensor.h"
#include "app.h"
#include "LineTracer.h"
#define PROGMEM
#include "lgfx/Fonts/glcdfont.h"
#include "kernel_cfg.h"
#include "libcpp_cfg.h"

using namespace cyberpi_api;

#define CHECK(c) do { if (!(c)) { printf("  %s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #c); return 1; } } while (0)

/*
 *  カーネルの偽物
 */
struct Done {};						/* 終わらないタスクを試験から抜けさせる */
static int			mtx[LIBCPP_MTX_HEAP + 1], mtxErrors, wakeups, activated;
static uint32_t		hrt = 1000U;
static bool			clockJitter;	/* 読むたびに 1us 進む・戻るを繰り返す */
static int			sleeps;			/* slp_tsk() がこの回数だけ戻る */
int					sil_locked;

extern "C" {
ER loc_mtx(ID id) { if (mtx[id] != 0) { return E_OBJ; } mtx[id] = 1; return E_OK; }
ER unl_mtx(ID id) { mtxErrors += (mtx[id] == 0); mtx[id] = 0; return E_OK; }
ER tslp_tsk(TMO t) { hrt += t; return E_OK; }
ER slp_tsk(void) { if (sleeps-- <= 0) { throw Done(); } return E_OK; }
ER wup_tsk(ID) { wakeups++; return E_OK; }
ER act_tsk(ID) { activated++; return E_OK; }
ER ext_ker(void) { throw Done(); }
HRTCNT
fch_hrt(void)
{
	static bool	back;

	back = !back;
	return (clockJitter && back) ? hrt - 1U : hrt;
}
}

/*
 *  C 言語 API の偽物。最後の呼出しと，返す値
 */
static bool		fail;				/* 読む・送る関数が失敗する */
static int		calls, reads;
static struct {
	char	name[16];
	int		motor;
	double	value;
} sent;
static int32_t	servo[5], angle[3], mrpm[3], mpower[3], distance = 158;
static int		initOrder, stopOrder, probes;
static uint16_t	quad[MBOT2_QUAD_CH][3], keys;
static mbot2_quad_t	quadNow;
static int		messages;
static double	speeds[3];
static uint32_t	arrive;
static uint8_t	eyes[MBOT2_ULTRASONIC_LEDS], led[CYBERPI_NUM_LED][3];
static uint16_t	lcd[CYBERPI_LCD_H][CYBERPI_LCD_W];
static int		lcdErrors, spkStarts, spkStops, spkBlocks, spkPeak;
static void		(*onBlock)(int);

static bool
record(const char *name, int motor, double value)
{
	calls++;
	snprintf(sent.name, sizeof(sent.name), "%s", name);
	sent.motor = motor;
	sent.value = value;
	if (strcmp(name, "speed") == 0) {
		speeds[motor] = value;
	}
	return !fail;
}

static bool
found(mbot2_dev_t *d)
{
	probes++;
	d->bus = 1;
	return true;
}

extern "C" {
void mbot2_uart_init(void) { initOrder = ++calls; }
void mbot2_motor_stop(const mbot2_dev_t *) { stopOrder = ++calls; }
bool mbot2_shield_probe(mbot2_dev_t *d, uint32_t) { return found(d); }
bool mbot2_ultrasonic_init(mbot2_dev_t *d, uint32_t) { return found(d); }
bool mbot2_quad_probe(mbot2_dev_t *d, uint32_t) { return found(d); }
bool mbot2_battery_mv(const mbot2_dev_t *, int32_t *v) { *v = 4052; return !fail; }
bool mbot2_motor_power(const mbot2_dev_t *, int m, int v) { return record("power", m, v); }
bool mbot2_motor_release(const mbot2_dev_t *, int m) { return record("release", m, 0); }
bool mbot2_motor_reset_angle(const mbot2_dev_t *, int m) { return record("reset", m, 0); }
bool mbot2_motor_get_angle(const mbot2_dev_t *, int m, int32_t *v) { if (!fail) { *v = angle[m]; } return !fail; }
bool mbot2_motor_get_speed(const mbot2_dev_t *, int m, int32_t *v) { *v = mrpm[m]; return !fail; }
bool mbot2_motor_get_power(const mbot2_dev_t *, int m, int32_t *v) { *v = mpower[m]; return !fail; }
bool mbot2_servo_set(const mbot2_dev_t *, int n, int v) { if (!fail) { servo[n] = v; } return record("servo", n, v); }
bool mbot2_servo_get(const mbot2_dev_t *, int n, int32_t *v) { if (!fail) { *v = servo[n]; } return !fail; }
bool mbot2_servo_release(const mbot2_dev_t *, int n) { return record("free", n, 0); }
bool mbot2_ultrasonic_mm(const mbot2_dev_t *, int32_t *v) { *v = distance; return !fail; }
bool mbot2_ultrasonic_led_set(const mbot2_dev_t *, const uint8_t v[MBOT2_ULTRASONIC_LEDS]) { memcpy(eyes, v, sizeof(eyes)); return !fail; }
bool mbot2_quad_rgb(const mbot2_dev_t *, uint16_t v[MBOT2_QUAD_CH][3]) { reads++; memcpy(v, quad, sizeof(quad)); return !fail; }
ER ext_tsk(void) { return E_OK; }
bool mbot2_quad_read(const mbot2_dev_t *, mbot2_quad_t *v) { reads++; if (!fail) { *v = quadNow; } return !fail; }
bool mbot2_quad_intensity(const mbot2_dev_t *, uint16_t v[MBOT2_QUAD_CH]) { if (!fail) { memcpy(v, quadNow.intensity, 8); } return !fail; }
bool mbot2_quad_white(const mbot2_dev_t *, uint8_t v[MBOT2_QUAD_CH]) { if (!fail) { memcpy(v, quadNow.white, 4); } return !fail; }
bool mbot2_quad_color(const mbot2_dev_t *, uint8_t v[MBOT2_QUAD_CH]) { if (!fail) { memcpy(v, quadNow.color, 4); } return !fail; }
bool mbot2_quad_offset(const mbot2_dev_t *, int32_t *v) { if (!fail) { *v = quadNow.offset; } return !fail; }
bool mbot2_quad_evm(const mbot2_dev_t *, uint16_t v[MBOT2_QUAD_CH]) { if (!fail) { v[0] = 11U; v[3] = 14U; } return !fail; }
bool mbot2_quad_reflect(const mbot2_dev_t *, uint16_t v[MBOT2_QUAD_CH]) { if (!fail) { v[0] = 21U; v[3] = 24U; } return !fail; }
const char *mbot2_quad_color_name(uint8_t c) { return (c == 2U) ? "red" : (c < 10U) ? "col" : "???"; }
bool mbot2_quad_calibrate(const mbot2_dev_t *) { return record("calibrate", 0, 0); }
bool mbot2_quad_study(const mbot2_dev_t *) { return record("study", 0, 0); }
bool mbot2_quad_light_color(const mbot2_dev_t *, int v) { return record("light", 0, v); }
bool mbot2_quad_rgb_color(const mbot2_dev_t *, int v) { return record("rgblight", 0, v); }
bool
mbot2_quad_report(const mbot2_dev_t *, mbot2_quad_report_t item, int mode, uint32_t ms)
{
	return record("report", static_cast<int>(item) * 10 + mode, ms);
}
/*  messages の数だけ届く。最後の 1 つだけが Quad RGB のもので，arrive の時刻より後に届く */
bool
mbot2_dev_receive(mbot2_msg_t *m)
{
	if (messages == 0 || (messages == 1 && static_cast<int32_t>(hrt - arrive) < 0)) {
		return false;
	}
	m->kind = (--messages == 0) ? MBOT2_KIND_QUAD : MBOT2_KIND_SHIELD;
	return true;
}
bool
mbot2_quad_decode(const mbot2_msg_t *m, mbot2_quad_t *v)
{
	if (m->kind != MBOT2_KIND_QUAD) {
		return false;
	}
	v->offset = quadNow.offset;					/* 届いた項目だけを書き換える */
	return true;
}
bool
mbot2_dev_send(const mbot2_dev_t *, uint16_t kind, uint8_t cmd, const char *fmt, ...)
{
	va_list	ap;
	float	f;

	va_start(ap, fmt);
	int		motor = va_arg(ap, int), bits = va_arg(ap, int);
	va_end(ap);
	memcpy(&f, &bits, sizeof(f));
	return record((kind == MBOT2_KIND_SHIELD && cmd == 0x13U && strcmp(fmt, "Bl") == 0) ? "speed" : "?", motor, f);
}
void cyberpi_port_init(void) {}
bool cyberpi_board_init(void) { return true; }
bool cyberpi_lcd_init(void) { return true; }
void cyberpi_light_init(void) {}
bool cyberpi_buttons(uint16_t *k) { *k = keys; return !fail; }
bool cyberpi_amp(bool) { return mtx[LIBCPP_MTX_HUB] != 0; }		/* 排他されていれば true */
bool cyberpi_led(int i, uint8_t r, uint8_t g, uint8_t b) { led[i][0] = r; led[i][1] = g; led[i][2] = b; return !fail; }
bool
cyberpi_lcd_fill(int x, int y, int w, int h, uint16_t color)
{
	if (x < 0 || y < 0 || w < 1 || h < 1 || x + w > CYBERPI_LCD_W || y + h > CYBERPI_LCD_H) {
		lcdErrors++;
		return false;
	}
	for (int i = 0; i < w * h; i++) {
		lcd[y + i / w][x + i % w] = color;
	}
	return !fail;
}
bool
cyberpi_lcd_image(int x, int y, int w, int h, const uint16_t *px)
{
	for (int i = 0; i < w * h; i++) {
		if (!cyberpi_lcd_fill(x + i % w, y + i / w, 1, 1, px[i])) {
			return false;
		}
	}
	return !fail;
}
bool
cyberpi_lcd_text(int x, int y, const char *s, int cols, int rows, uint16_t fg, uint16_t bg)
{
	for (int l = 0; l < rows * 8; l++) {
		for (int c = 0; c < cols * 6; c++) {
			int		bits = (c % 6 < 5) ? font[static_cast<unsigned char>(s[l / 8 * cols + c / 6]) * 5 + c % 6] : 0;

			if (!cyberpi_lcd_fill(x + c, y + l, 1, 1, ((bits >> (l % 8)) & 1) != 0 ? fg : bg)) {
				return false;
			}
		}
	}
	return !fail;
}
bool cyberpi_spk_start(void) { spkStarts++; return true; }
void cyberpi_spk_stop(void) { spkStops++; }
bool
cyberpi_spk_write(const int8_t s[CYBERPI_AUDIO_BLOCK])
{
	for (int i = 0; i < CYBERPI_AUDIO_BLOCK; i++) {
		spkPeak = (s[i] > spkPeak) ? s[i] : spkPeak;
	}
	onBlock(++spkBlocks);
	return true;
}
}

/*  IMU の標本。cyberpi_imu_t の軸（x=右，y=前，加速度は重力の向き） */
static cyberpi_imu_t	sample;
static int				steps;
static uint32_t			delayed;
extern "C" {
bool cyberpi_imu_init(uint8_t *) { return true; }
bool cyberpi_imu_read(cyberpi_imu_t *v) { *v = sample; return !fail; }
ER
dly_tsk(RELTIM t)
{
	hrt += t;
	delayed += t;
	if (steps > 0 && --steps == 0) {
		throw Done();
	}
	return E_OK;
}
}

static bool
near(double a, double b, double tolerance)
{
	return std::fabs(a - b) <= tolerance;
}

static bool
last(const char *name, int motor, double value)
{
	return strcmp(sent.name, name) == 0 && sent.motor == motor && near(sent.value, value, 1e-4);
}

/*
 *  起動処理。コンストラクタの表の手前に端数を置く（esp32_xip_m5.ld でも起きる）
 */
#ifdef __APPLE__
#define SYM(name)	"_" name
#else
#define SYM(name)	name
#endif
#define TABLE(name, a, b) \
	".globl " SYM("__" name "_start") "\n .byte 1\n" SYM("__" name "_start") ":\n .byte 1, 2, 3, 4, 5, 6, 7\n" \
	".quad " SYM(a) "\n .quad " SYM(b) "\n .globl " SYM("__" name "_end") "\n" SYM("__" name "_end") ":\n"
__asm__(".data\n .p2align 3\n" TABLE("init_array", "ctor1", "ctor2") TABLE("ctors", "ctor4", "ctor3") ".text\n");

static int	order;
extern "C" {
__attribute__((used)) void ctor1(void) { order = order * 10 + 1; }
__attribute__((used)) void ctor2(void) { order = order * 10 + 2; }
__attribute__((used)) void ctor3(void) { order = order * 10 + 3; }
__attribute__((used)) void ctor4(void) { order = order * 10 + (libcpp_is_ready() ? 9 : 4); }
extern bool	libcpp_cyberpi_amp(bool on);
}

static int
test_start(void)
{
	CHECK(!libcpp_is_ready());
	libcpp_init_task(0);
	CHECK(libcpp_is_ready());
	CHECK(initOrder == 1 && stopOrder == 2);		/* 何より先にモータを止める */
	CHECK(order == 1234);							/* .ctors は後ろから。終わるまで ready にしない */
	CHECK(probes == 1);
	CHECK(cyberpi::getShield()->bus == 1 && probes == 1);	/* 2 度目は探さない */
	{
		cyberpi::Lock	outer(cyberpi::EBus::MBOT2);
		{
			cyberpi::Lock	inner(cyberpi::EBus::MBOT2);
		}
		CHECK(mtx[LIBCPP_MTX_MBOT2] == 1);			/* 内側では手放さない */
		CHECK(mtx[LIBCPP_MTX_HUB] == 0);
	}
	CHECK(mtx[LIBCPP_MTX_MBOT2] == 0);
	CHECK(libcpp_cyberpi_amp(true) && mtx[LIBCPP_MTX_HUB] == 0);
	return 0;
}

static int
test_clock(void)
{
	Clock		c;
	uint64_t	prev = 0U;

	CHECK(c.now() == 0U);
	hrt += 1500U;
	CHECK(c.now() == 1500U);
	c.wait(500U);
	c.sleep(250U);
	CHECK(c.now() == 2250U);
	/*  1us の逆行で飛ばない・戻らない */
	clockJitter = true;
	for (int i = 0; i < 1000; i++) {
		hrt += (i % 3 == 0) ? 1U : 0U;
		uint64_t	t = c.now();
		CHECK(t >= prev && t < 3000U);
		prev = t;
	}
	clockJitter = false;
	/*  10 分ごとの呼出しがあれば，32 ビットの桁あふれを越えて数える */
	c.reset();
	for (int i = 0; i < 20; i++) {
		hrt += LIBCPP_CLOCK_US;
		libcpp_clock_handler(0);
	}
	CHECK(c.now() == 20ULL * LIBCPP_CLOCK_US && c.now() > (1ULL << 32));
	CHECK(sil_locked == 0 && !c.hasError());
	return 0;
}

static int
test_motor(void)
{
	Motor	left(EPort::PORT_EM1, Motor::EDirection::COUNTERCLOCKWISE, true);
	CHECK(last("reset", 1, 0));
	Motor	right(EPort::PORT_EM2, Motor::EDirection::CLOCKWISE, true);
	CHECK(last("reset", 2, 0));

	int		n = calls;
	Motor	bad(EPort::PORT_MBUILD2);
	CHECK(bad.hasError() && !left.hasError() && !right.hasError());
	bad.setPower(50);
	bad.setSpeed(50);
	bad.stop();
	CHECK(calls == n && bad.getCount() == 0 && !bad.isStalled() && bad.setDutyLimit(10) == 100);

	/*  Shield の正は両方とも反時計回り */
	left.setPower(30);
	CHECK(last("power", 1, 30));
	right.setPower(30);
	CHECK(last("power", 2, -30));
	left.setSpeed(360);
	CHECK(last("speed", 1, 60));
	right.setSpeed(100);
	CHECK(last("speed", 2, -100.0 / 6));
	left.setSpeed(1);
	CHECK(last("speed", 1, 1.0 / 6));
	left.setSpeed(-5000);
	CHECK(last("speed", 1, -MBOT2_SPEED_MAX));
	left.brake();
	CHECK(last("power", 1, 0));
	left.hold();
	CHECK(last("speed", 1, 0));
	left.stop();
	CHECK(last("release", 1, 0));

	/*  制限 */
	CHECK(left.setDutyLimit(40) == 100);
	left.setPower(90);
	CHECK(last("power", 1, 40));
	left.setPower(-90);
	CHECK(last("power", 1, -40));
	right.setPower(90);
	CHECK(last("power", 2, -90));					/* もう一方には効かない */
	left.restoreDutyLimit(100);
	left.setPower(200);
	CHECK(last("power", 1, 100));

	/*  読む値の符号と，読めないときに前の値を返すこと */
	angle[1] = 90;
	angle[2] = -90;
	mrpm[1] = 10000;
	mrpm[2] = -10000;
	mpower[1] = 29600;
	mpower[2] = -29600;
	CHECK(left.getCount() == 90 && right.getCount() == 90);
	CHECK(left.getSpeed() == 60 && right.getSpeed() == 60);
	CHECK(left.getPower() == 30 && right.getPower() == 30);
	uint32_t	errors = cyberpi::getErrorCount();
	fail = true;
	angle[2] = 7;
	CHECK(right.getCount() == 90 && right.getSpeed() == 60 && right.getPower() == 30);
	CHECK(cyberpi::getErrorCount() == errors + 3U);
	fail = false;

	/*  停止の判断。向きごとに，回し始めて 0.2 秒は判断しない */
	mrpm[2] = 0;
	right.stop();
	hrt += 1000000U;
	CHECK(!right.isStalled());						/* 止めているとき */
	right.setPower(30);
	CHECK(!right.isStalled());
	hrt += 199000U;
	CHECK(!right.isStalled());
	hrt += 1000U;
	CHECK(right.isStalled());
	right.setPower(40);
	CHECK(right.isStalled());						/* 同じ向きなら測り直さない */
	mrpm[2] = -5000;								/* 前へ 30 度/秒 */
	CHECK(!right.isStalled());
	mrpm[2] = 5000;									/* 押されて逆に回っている */
	CHECK(right.isStalled());
	right.setPower(-40);
	mrpm[2] = 0;
	CHECK(!right.isStalled());
	fail = true;
	hrt += 300000U;
	CHECK(!right.isStalled());						/* 読めないときは判断しない */
	fail = false;
	return 0;
}

static int
test_servo(void)
{
	int		n = calls;
	Servo	s1(EPort::PORT_S1), s2(EPort::PORT_S2, 170, 10), s3(EPort::PORT_S3, -5, 500), s4(EPort::PORT_S4, 80, 150);
	Servo	bad(EPort::PORT_EM1);

	CHECK(bad.hasError() && !s1.hasError() && !s2.hasError() && !s3.hasError() && !s4.hasError());
	CHECK(Motor(EPort::PORT_S1).hasError() && UltrasonicSensor(EPort::PORT_S1).hasError());
	bad.setAngle(90);
	bad.addAngle(1);
	bad.release();
	CHECK(bad.getAngle() == 0 && calls == n);				/* 作っただけでも動かさない */

	s1.setAngle(0);
	CHECK(last("servo", 1, 0));
	s1.setAngle(1000);
	CHECK(last("servo", 1, 180));
	s2.setAngle(90);
	CHECK(last("servo", 2, 170));							/* 逆の範囲は min_angle だけになる */
	s3.setAngle(-1);
	CHECK(last("servo", 3, 0));
	s3.setAngle(181);
	CHECK(last("servo", 3, 180));
	s4.setAngle(79);
	CHECK(last("servo", 4, 80));
	s4.setAngle(100);
	CHECK(last("servo", 4, 100) && s4.getAngle() == 100);
	s4.addAngle(-7);
	CHECK(last("servo", 4, 93) && s4.getAngle() == 93);
	s4.addAngle(0x7FFFFFFF);
	CHECK(last("servo", 4, 150));
	s4.addAngle(-60);
	CHECK(last("servo", 4, 90));
	s4.release();
	CHECK(last("free", 4, 0) && s4.getAngle() == 90);

	uint32_t	errors = cyberpi::getErrorCount();
	n = calls;
	fail = true;
	s4.addAngle(5);
	CHECK(calls == n);										/* 読めなければ動かさない */
	servo[4] = 7;
	CHECK(s4.getAngle() == 90 && cyberpi::getErrorCount() == errors + 2U);
	fail = false;
	return 0;
}

static int
test_color(void)
{
	ColorSensor			c(EPort::PORT_MBUILD2), l2(EPort::PORT_MBUILD2, ColorSensor::EChannel::L2);
	ColorSensor::RGB	rgb;
	ColorSensor::HSV	hsv;
	static const struct { uint16_t rgb[3], h; uint8_t s, v; uint16_t near_h; uint8_t near_s, near_v; } t[] = {
		{ { 200, 20, 20 }, 0, 90, 78, 0, 100, 100 },		/* 赤 */
		{ { 200, 190, 20 }, 56, 90, 78, 60, 100, 100 },		/* 黄 */
		{ { 20, 180, 30 }, 123, 88, 70, 120, 100, 100 },	/* 緑 */
		{ { 20, 30, 180 }, 237, 88, 70, 240, 100, 100 },	/* 青 */
		{ { 240, 240, 240 }, 0, 0, 94, 0, 0, 100 },			/* 白 */
		{ { 10, 10, 10 }, 0, 0, 3, 0, 0, 0 },				/* 無し */
		{ { 200, 20, 60 }, 347, 90, 78, 0, 100, 100 }		/* 色相 0 度の手前 */
	};

	CHECK(!c.hasError() && ColorSensor(EPort::PORT_EM1).hasError());
	for (const auto &e : t) {
		memcpy(quad[1], e.rgb, sizeof(e.rgb));				/* 既定は R1 */
		c.getRGB(rgb);
		CHECK(rgb.r == e.rgb[0] && rgb.g == e.rgb[1] && rgb.b == e.rgb[2]);
		c.getHSV(hsv);
		CHECK(near(hsv.h, e.h, 1) && near(hsv.s, e.s, 1) && near(hsv.v, e.v, 1));
		c.getColor(hsv);
		CHECK(hsv.h == e.near_h && hsv.s == e.near_s && hsv.v == e.near_v);
	}
	quad[3][0] = quad[3][1] = quad[3][2] = 255;
	CHECK(l2.getReflection() == 100);
	fail = true;
	quad[3][0] = 0;
	CHECK(l2.getReflection() == 100);						/* 読めないときは前の値 */
	fail = false;
	CHECK(l2.getReflection() == 66 && c.getAmbient() == 0);

	/*  4 個すべて。配列は EChannel の順，1 つの値は RGB の平均（四捨五入） */
	ColorSensor			all(EPort::PORT_MBUILD2, ColorSensor::EChannel::ALL);
	ColorSensor::RGB	rgb4[ColorSensor::NUM_CHANNELS];
	ColorSensor::HSV	hsv4[ColorSensor::NUM_CHANNELS];
	int32_t				ref4[ColorSensor::NUM_CHANNELS];
	static const uint16_t	four[4][3] = { { 200, 20, 20 }, { 20, 180, 30 }, { 20, 30, 180 }, { 241, 241, 240 } };

	memcpy(quad, four, sizeof(four));
	reads = 0;
	all.getRGB(rgb4);
	CHECK(reads == 1);										/* 1 回の通信で 4 個 */
	for (int i = 0; i < 4; i++) {
		CHECK(rgb4[i].r == four[i][0] && rgb4[i].g == four[i][1] && rgb4[i].b == four[i][2]);
	}
	all.getHSV(hsv4);
	CHECK(hsv4[0].h == 0 && near(hsv4[1].h, 123, 1) && near(hsv4[2].h, 237, 1) && hsv4[3].s == 0);
	all.getColor(hsv4);
	CHECK(hsv4[0].h == 0 && hsv4[0].s == 100 && hsv4[1].h == 120 && hsv4[2].h == 240 && hsv4[3].s == 0 && hsv4[3].v == 100);
	all.getReflection(ref4);
	CHECK(ref4[0] == 31 && ref4[1] == 30 && ref4[2] == 30 && ref4[3] == 94);
	all.getRGB(rgb);
	CHECK(rgb.r == 120 && rgb.g == 118 && rgb.b == 118);	/* 481/4，471/4，470/4 */
	CHECK(all.getReflection() == 46);
	l2.getRGB(rgb4);										/* 配列は，どのチャンネルのオブジェクトでも使える */
	CHECK(rgb4[0].r == 200 && rgb4[3].r == 241);
	l2.getRGB(rgb);
	CHECK(rgb.r == 241);
	fail = true;
	quad[0][0] = 0;
	all.getRGB(rgb4);
	CHECK(rgb4[0].r == 200);								/* 読めないときは前の値 */
	fail = false;

	pup_color_hsv_t	two[2] = { { 0U, 0U, 0U }, { 300U, 100U, 100U } };
	c.setDetectableColors(2, two);
	c.setDetectableColors(0, two);							/* 範囲外は無視する */
	c.setDetectableColors(31, two);
	c.getColor(hsv);
	CHECK(hsv.h == 300);
	return 0;
}

/*  デモ sample_cpp5。計算は line_follow.c（test_line_follow.c で試す）なので，車輪への渡し方と止まる条件を見る。
 *  Shield の正は両方とも反時計回りで，右車輪は符号が逆になる */
static int
test_line_tracer(void)
{
	int32_t	percent;
	int		n;
	auto	set = [](uint8_t r2, uint8_t r1, uint8_t l1, uint8_t l2, int32_t offset) {
		quadNow = { { 0U, 0U, 0U, 0U }, { r2, r1, l1, l2 }, { 0U, 0U, 0U, 0U }, offset };
	};
	auto	is = [](double left, double right) { return near(speeds[1], left, 1e-4) && near(speeds[2], -right, 1e-4); };

	CHECK(!LineTracer_Configure(EPort::PORT_EM1, EPort::PORT_EM2, EPort::PORT_S1));
	CHECK(!LineTracer_IsOnLine(&percent));
	CHECK(LineTracer_Configure(EPort::PORT_EM1, EPort::PORT_EM2, EPort::PORT_MBUILD2));
	set(1U, 0U, 0U, 1U, 0);
	CHECK(LineTracer_IsOnLine(&percent) && percent == 0);
	tracer_task(0);
	CHECK(is(30, 30));
	set(1U, 1U, 0U, 0U, 128);								/* 車体が右 → 左へ曲がる */
	CHECK(LineTracer_IsOnLine(&percent) && percent == 25);
	tracer_task(0);
	CHECK(is(15, 45));
	set(0U, 0U, 1U, 1U, -128);
	tracer_task(0);
	CHECK(is(45, 15));

	set(1U, 1U, 1U, 1U, 0);									/* 見失っても 0.5 秒は最後の向きに探す */
	CHECK(!LineTracer_IsOnLine(&percent));
	for (int i = 0; i < 25; i++) {
		tracer_task(0);
		CHECK(is(45, 15) && !LineTracer_IsStopped());
	}
	tracer_task(0);
	CHECK(LineTracer_IsStopped() && last("release", 2, 0));
	n = calls;
	set(1U, 0U, 0U, 1U, 0);
	tracer_task(0);												/* 止まった後は，線が見えても動かない */
	CHECK(calls == n);

	LineTracer_Reset();												/* やり直せる */
	CHECK(!LineTracer_IsStopped());
	tracer_task(0);
	CHECK(is(30, 30));
	set(0U, 0U, 0U, 0U, 0);
	CHECK(!LineTracer_IsOnLine(&percent));
	for (int i = 0; i < 26; i++) {
		CHECK(!LineTracer_IsStopped());
		tracer_task(0);
	}
	CHECK(LineTracer_IsStopped() && last("release", 2, 0));

	LineTracer_Reset();												/* 続けて 3 回読めなければ止まる */
	set(1U, 0U, 0U, 1U, 0);
	for (int i = 0; i < 3; i++) {
		fail = true;
		tracer_task(0);
		tracer_task(0);
		CHECK(!LineTracer_IsStopped() && !LineTracer_IsOnLine(&percent));
		fail = false;
		tracer_task(0);
	}
	fail = true;
	for (int i = 0; i < 3; i++) {
		CHECK(!LineTracer_IsStopped());
		tracer_task(0);
	}
	fail = false;
	CHECK(LineTracer_IsStopped() && last("release", 2, 0));
	LineTracer_Stop();
	CHECK(last("release", 2, 0));
	return 0;
}

/*  センサー自身が判定した値と，設定・自動送信 */
static int
test_quad(void)
{
	ColorSensor			all(EPort::PORT_MBUILD2, ColorSensor::EChannel::ALL), r2(EPort::PORT_MBUILD2, ColorSensor::EChannel::R2);
	ColorSensor			bad(EPort::PORT_EM1);
	ColorSensor::Values	v;
	ColorSensor::EColor	c[ColorSensor::NUM_CHANNELS];
	int32_t				n[ColorSensor::NUM_CHANNELS];
	bool				w[ColorSensor::NUM_CHANNELS];
	using				EColor = ColorSensor::EColor;

	/*  まだ読んでいない */
	bad.getValues(v);
	CHECK(v.color[0] == EColor::UNKNOWN && v.color[3] == EColor::UNKNOWN && v.offset == 0 && !v.white[0]);
	CHECK(strcmp(ColorSensor::getColorName(EColor::UNKNOWN), "???") == 0 && strcmp(ColorSensor::getColorName(EColor::RED), "red") == 0);

	quadNow = { { 10U, 20U, 30U, 41U }, { 1U, 0U, 1U, 1U }, { 2U, 0U, 9U, 77U }, -300 };
	reads = 0;
	all.getValues(v);
	CHECK(reads == 1 && v.intensity[0] == 10 && v.intensity[3] == 41 && v.offset == -300);
	CHECK(v.white[0] && !v.white[1] && v.white[2] && v.white[3]);
	CHECK(v.color[0] == EColor::RED && v.color[1] == EColor::WHITE && v.color[2] == EColor::BLACK && v.color[3] == EColor::UNKNOWN);

	quadNow = { { 50U, 60U, 70U, 82U }, { 1U, 1U, 1U, 0U }, { 7U, 7U, 7U, 8U }, 123 };
	all.getIntensity(n);
	CHECK(n[0] == 50 && n[1] == 60 && n[2] == 70 && n[3] == 82);
	CHECK(all.getIntensity() == 66 && r2.getIntensity() == 50);	/* 262/4 = 65.5 */
	all.isWhite(w);
	CHECK(w[0] && w[1] && w[2] && !w[3] && !all.isWhite() && r2.isWhite());
	all.detectColor(c);
	CHECK(c[0] == EColor::BLUE && c[3] == EColor::PINK && all.detectColor() == EColor::UNKNOWN && r2.detectColor() == EColor::BLUE);
	CHECK(all.getLineOffset() == 123 && r2.getLineOffset() == 123);
	quadNow.white[3] = 1U;
	quadNow.color[3] = 7U;
	CHECK(all.isWhite() && all.detectColor() == EColor::BLUE);
	all.getEvmValue(n);
	CHECK(n[0] == 11 && n[1] == 0 && n[3] == 14);
	all.getReflectValue(n);
	CHECK(n[0] == 21 && n[3] == 24);

	/*  読めないときは前の値 */
	uint32_t	errors = cyberpi::getErrorCount();
	fail = true;
	quadNow = mbot2_quad_t();
	all.getValues(v);
	CHECK(v.intensity[3] == 82 && v.white[3] && v.color[0] == EColor::BLUE && v.offset == 123);
	CHECK(all.getIntensity() == 66 && all.isWhite() && all.detectColor() == EColor::BLUE && all.getLineOffset() == 123);
	all.getEvmValue(n);
	CHECK(n[0] == 0 && cyberpi::getErrorCount() == errors + 6U);
	fail = false;

	/*  設定 */
	int		before = calls;
	bad.calibrate();
	bad.study();
	bad.setLightColor(1);
	bad.setRGBLightColor(1);
	bad.setReport(ColorSensor::EReport::COLOR, ColorSensor::EReportMode::PERIOD);
	CHECK(calls == before && !bad.receiveReport(v, 1000));
	all.calibrate();
	CHECK(last("calibrate", 0, 0));
	all.study();
	CHECK(last("study", 0, 0));
	all.setLightColor(200);
	CHECK(last("light", 0, 127));
	all.setRGBLightColor(-1);
	CHECK(last("rgblight", 0, 0));

	/*  自動送信 */
	static const int	item[] = { 0x7B, 0x7C, 0x7D, 0x7E, 0x7F };
	for (int i = 0; i < 5; i++) {
		all.setReport(static_cast<ColorSensor::EReport>(i), ColorSensor::EReportMode::PERIOD);
		CHECK(last("report", item[i] * 10 + 2, 100));
	}
	all.setReport(ColorSensor::EReport::VALUES, ColorSensor::EReportMode::CHANGE, 1);
	CHECK(last("report", 0x7B * 10 + 1, 10));
	all.setReport(ColorSensor::EReport::VALUES, ColorSensor::EReportMode::OFF, 0);
	CHECK(last("report", 0x7B * 10, 10));
	quadNow.offset = -5;
	messages = 3;											/* ほかの装置の分は読み飛ばす */
	arrive = hrt + 30000U;
	uint32_t	start = hrt;
	CHECK(all.receiveReport(v, 100) && v.offset == -5 && v.intensity[3] == 82);
	CHECK(hrt - start >= 30000U && hrt - start < 32000U);
	start = hrt;
	CHECK(!all.receiveReport(v, 50) && v.offset == -5);
	CHECK(hrt - start >= 50000U && hrt - start < 52000U);
	CHECK(!all.receiveReport(v, 0) && hrt - start < 52000U);	/* 0 なら待たない */
	messages = 3;											/* たまっている分は待たずに読み切る */
	arrive = hrt;
	CHECK(all.receiveReport(v, 0) && messages == 0);
	return 0;
}

static int
test_ultrasonic(void)
{
	UltrasonicSensor	u(EPort::PORT_MBUILD2);
	const uint8_t		want[MBOT2_ULTRASONIC_LEDS] = { 100, 100, 0, 0, 50, 50, 100, 100 };

	CHECK(u.getDistance() == 158);
	UltrasonicSensor	bad(EPort::PORT_EM2);
	CHECK(bad.hasError() && bad.getDistance() == -1);
	distance = MBOT2_ULTRASONIC_MAX_MM;
	CHECK(u.getDistance() == -1);							/* 反射なし */
	distance = 0;
	CHECK(u.getDistance() == 0);
	fail = true;
	CHECK(u.getDistance() == -1);
	fail = false;
	u.setLight(200, -5, 50, 100);
	CHECK(memcmp(eyes, want, sizeof(want)) == 0);
	CHECK(!u.isPresence() && !u.hasError());
	return 0;
}

static int
test_hub(void)
{
	Battery		b;
	Button		k;
	Light		l;

	CHECK(b.getVoltage() == 4052);
	fail = true;
	CHECK(b.getVoltage() == 0);
	keys = CYBERPI_KEY_CENTER;
	CHECK(!k.isCenterPressed());							/* 読めなければ押していない */
	fail = false;
	CHECK(k.isCenterPressed() && !k.isLeftPressed() && !k.isRightPressed() && !k.isBluetoothPressed());
	keys = CYBERPI_KEY_LEFT | CYBERPI_KEY_RIGHT | CYBERPI_KEY_MENU;
	CHECK(!k.isCenterPressed() && k.isLeftPressed() && k.isRightPressed() && k.isBluetoothPressed());

	static const struct { Light::EColor c; uint8_t rgb[3]; } t[] = {
		{ Light::EColor::RED, { 255, 0, 0 } }, { Light::EColor::YELLOW, { 255, 255, 0 } },
		{ Light::EColor::GREEN, { 0, 255, 0 } }, { Light::EColor::CYAN, { 0, 255, 255 } },
		{ Light::EColor::BLUE, { 0, 0, 255 } }, { Light::EColor::MAGENTA, { 255, 0, 255 } },
		{ Light::EColor::ORANGE, { 255, 127, 0 } }, { Light::EColor::GRAY, { 127, 127, 127 } }
	};
	for (const auto &e : t) {
		l.turnOnColor(e.c);
		for (const auto &one : led) {
			CHECK(memcmp(one, e.rgb, 3) == 0);
		}
	}
	Light::HSV	hsv = { 390U, 100U, 200U };					/* 1 周を超えた色相，範囲外の明るさ */
	l.turnOnHSV(hsv);
	CHECK(led[0][0] == 255 && led[0][1] == 127 && led[0][2] == 0);
	l.turnOff();
	CHECK(led[4][0] == 0 && led[4][1] == 0 && led[4][2] == 0);
	return 0;
}

/*  5x5 の画素の中央の色 */
static uint16_t
pixel(int row, int col)
{
	int		size = CYBERPI_LCD_W / 5, margin = (CYBERPI_LCD_W - size * 5) / 2;

	return lcd[margin + row * size + size / 2][margin + col * size + size / 2];
}

/*  点いている点の範囲。戻り値は点の数 */
static int
extent(int &left, int &right)
{
	int		n = 0;

	left = CYBERPI_LCD_W;
	right = -1;
	for (int y = 0; y < CYBERPI_LCD_H; y++) {
		for (int x = 0; x < CYBERPI_LCD_W; x++) {
			if (lcd[y][x] != 0U) {
				n++;
				left = (x < left) ? x : left;
				right = (x > right) ? x : right;
			}
		}
	}
	return n;
}

static int
test_display(void)
{
	Display		d;
	int			l, r;
	uint8_t		image[25] = { 0 };
	static const struct { Display::EOrientation up; int row, col; } t[] = {
		/*  上にする辺から見た左上の画素が，液晶のどこになるか */
		{ Display::EOrientation::TOP, 0, 0 }, { Display::EOrientation::RIGHT, 0, 4 },
		{ Display::EOrientation::BOTTOM, 4, 4 }, { Display::EOrientation::LEFT, 4, 0 }
	};

	for (const auto &e : t) {
		d.off();
		d.setOrientation(e.up);
		d.setOnePixel(0, 0, 100);
		CHECK(pixel(e.row, e.col) == 0xFFFFU);
		d.setOnePixel(0, 0, 0);
		CHECK(extent(l, r) == 0);
	}
	d.setOrientation(Display::EOrientation::TOP);
	d.setOnePixel(5, 0, 100);
	d.setOnePixel(0, 5, 100);
	CHECK(extent(l, r) == 0);
	image[1] = 100;
	image[5] = 50;
	d.setImage(image);
	CHECK(pixel(0, 1) == 0xFFFFU && pixel(1, 0) != 0U && pixel(1, 0) != 0xFFFFU && pixel(0, 0) == 0U);

	/*  文字は左右の中央に，字数が少ないほど大きく。範囲外の数は > と < */
	int			one, two;
	d.showNumber(8);
	one = extent(l, r);
	CHECK(near(l, CYBERPI_LCD_W - 1 - r, CYBERPI_LCD_W / 8));
	d.showNumber(-88);
	two = extent(l, r);
	CHECK(one > two / 2 && near(l, CYBERPI_LCD_W - 1 - r, CYBERPI_LCD_W / 18));
	static uint16_t	keep[CYBERPI_LCD_H][CYBERPI_LCD_W];
	d.showChar('>');
	memcpy(keep, lcd, sizeof(lcd));
	d.showNumber(127);
	CHECK(memcmp(keep, lcd, sizeof(lcd)) == 0);
	d.showNumber(-128);
	CHECK(memcmp(keep, lcd, sizeof(lcd)) != 0);

	delayed = 0U;
	d.showText("AB", 400, 100);
	CHECK(delayed == 1000000U && extent(l, r) == 0);		/* 最後は消える */
	delayed = 0U;
	d.scrollText("AB", 50);
	CHECK(delayed == 20U * 50000U && extent(l, r) == 0);	/* 右端の外から左端の外まで */
	CHECK(lcdErrors == 0 && !d.hasError());
	return 0;
}

/*  好きな位置に描く。どの向きでも，上にする辺から見れば TOP と同じ絵になる */
static int
test_draw(void)
{
	static uint16_t	want[CYBERPI_LCD_H][CYBERPI_LCD_W], px[37 * 50];
	Display			d;
	int				l, r;
	static const Display::EOrientation	up[] = {
		Display::EOrientation::TOP, Display::EOrientation::RIGHT, Display::EOrientation::BOTTOM, Display::EOrientation::LEFT
	};

	CHECK(Display::rgb(255, 0, 0) == 0xF800U && Display::rgb(0, 255, 0) == 0x07E0U && Display::rgb(0, 0, 255) == 0x001FU);
	for (int i = 0; i < 37 * 50; i++) {
		px[i] = static_cast<uint16_t>(i + 1);
	}
	/*  up[k] は，液晶を反時計回りに 90 度 × k 回した向き */
	for (int k = 0; k < 4; k++) {
		d.setOrientation(up[k]);
		CHECK(d.fillRect(0, 0, 128, 128, 0x1234U));
		CHECK(d.fillRect(3, 100, 20, 7, 0xF800U));
		CHECK(d.drawImage(90, 5, 37, 50, px));
		CHECK(d.drawText(1, 60, "Hello"));
		CHECK(d.drawText(20, 70, "abcdef", 3, 2, 0xFFE0U, 0x001FU));
		if (k == 0) {
			memcpy(want, lcd, sizeof(lcd));
			CHECK(want[100][3] == 0xF800U && want[106][22] == 0xF800U && want[107][22] == 0x1234U);
			CHECK(want[5][90] == 1U && want[5][91] == 2U && want[54][126] == 37U * 50U);
			CHECK(want[60][1] == 0xFFFFU && want[63][3] == 0xFFFFU && want[60][3] == 0U);	/* H の左上と横棒 */
		}
		for (int y = 0; y < 128; y++) {
			for (int x = 0; x < 128; x++) {
				int		lx = x, ly = y;

				for (int i = 0; i < k; i++) {		/* 1 回ごとに，右上の角が左上に来る */
					int		t = lx;
					lx = 127 - ly;
					ly = t;
				}
				CHECK(lcd[ly][lx] == want[y][x]);
			}
		}
	}
	d.setOrientation(Display::EOrientation::TOP);

	/*  はみ出すものは描かない */
	memcpy(want, lcd, sizeof(lcd));
	uint32_t	errors = cyberpi::getErrorCount();
	CHECK(!d.fillRect(100, 0, 29, 1, 0U) && !d.fillRect(-1, 0, 5, 5, 0U) && !d.fillRect(0, 0, 0, 5, 0U));
	CHECK(!d.fillRect(1, 1, 0x7FFFFFFF, 1, 0U) && !d.drawImage(0, 100, 37, 50, px));
	CHECK(!d.drawText(0, 0, "0123456789012345678901") && !d.drawText(0, 121, "a") && !d.drawText(0, 0, "a", 1, 0x20000000, 1U, 0U));
	CHECK(d.drawText(0, 0, ""));
	CHECK(memcmp(want, lcd, sizeof(lcd)) == 0 && lcdErrors == 0 && cyberpi::getErrorCount() == errors);
	fail = true;
	CHECK(!d.fillRect(0, 0, 5, 5, 1U) && cyberpi::getErrorCount() == errors + 1U);
	fail = false;

	/*  マスの表示と置き換わる */
	uint8_t		image[25] = { 100 };
	CHECK(d.fillRect(0, 0, 128, 128, 0xFFFFU));
	d.setImage(image);
	CHECK(pixel(0, 0) == 0xFFFFU && pixel(4, 4) == 0U && lcd[127][127] == 0U);
	CHECK(d.fillRect(120, 120, 8, 8, 0xFFFFU));
	d.off();
	CHECK(extent(l, r) == 0);
	return 0;
}

/*  IMU のタスクを n 標本分動かす */
static void
run_imu(int n)
{
	steps = n + 1;				/* 最後の dly_tsk() で抜ける */
	try {
		libcpp_imu_task(0);
	}
	catch (const Done &) {
	}
}

static int
test_imu(void)
{
	IMU						imu, again;
	IMU::Acceleration		a;
	IMU::AngularVelocity	w;

	CHECK(activated == 1 && !imu.isReady());
	/*  水平に置く。角速度には静止時のずれがある */
	sample = cyberpi_imu_t();
	sample.acc[2] = -1000;
	sample.gyro[0] = 20;
	sample.gyro[1] = -30;
	sample.gyro[2] = 50;
	run_imu(49);
	CHECK(!imu.isReady());
	run_imu(1);
	CHECK(imu.isReady() && imu.isStationary());
	run_imu(1);
	imu.getAngularVelocity(w);
	CHECK(near(w.x, 0, 1e-3) && near(w.y, 0, 1e-3) && near(w.z, 0, 1e-3));
	imu.getAcceleration(a);
	CHECK(near(a.x, 0, 1) && near(a.y, 0, 1) && near(a.z, 9806.65, 1));

	/*  上から見て時計回りに 90 度/秒で 1 秒。方位角は時計回りが正，角速度は反時計回りが正 */
	imu.resetHeading();
	sample.gyro[2] = 50 - 9000;
	run_imu(100);
	CHECK(near(imu.getHeading(), 90, 1));
	CHECK(!imu.isStationary());								/* ゆっくりでない回転を静止と見なさない */
	imu.getAngularVelocity(w);
	CHECK(near(w.z, -90, 0.1));
	run_imu(300);
	CHECK(near(imu.getHeading(), 360, 2));					/* 1 周しても戻らない */
	sample.gyro[2] = 50;
	run_imu(200);
	CHECK(imu.isStationary() && near(imu.getHeading(), 360, 2));

	/*  軸：前が下がると重力は前向き。SPIKE の加速度は上向きなので x は負 */
	sample.acc[1] = 500;
	sample.acc[2] = -866;
	run_imu(1);
	imu.getAcceleration(a);
	CHECK(near(a.x, -4903, 2) && near(a.z, 8493, 2));
	sample.acc[1] = 0;
	sample.acc[0] = 1000;									/* 右が下 */
	sample.acc[2] = 0;
	run_imu(1);
	imu.getAcceleration(a);
	CHECK(near(a.y, 9806, 2) && near(a.z, 0, 2));

	/*  取付けの傾きを打ち消す */
	sample.acc[0] = 0;
	sample.acc[1] = 500;
	sample.acc[2] = -866;
	imu.setTilt(30.0f);
	run_imu(1);
	imu.getAcceleration(a);
	CHECK(near(a.x, 0, 15) && near(a.z, 9806, 15) && near(imu.getHeading(), 0, 0.1));
	imu.setTilt(0.0f);
	CHECK(!imu.hasError());
	return 0;
}

static int
test_speaker(void)
{
	Speaker		s;
	auto		run = [] {
		sleeps = 1;
		spkStarts = spkStops = spkBlocks = spkPeak = 0;
		try {
			libcpp_sound_task(0);
		}
		catch (const Done &) {
		}
	};

	onBlock = [](int n) { if (n == 10) { Speaker().stop(); } };
	s.setVolume(100);
	s.playTone(1000, SOUND_MANUAL_STOP);
	CHECK(wakeups == 1);
	run();
	CHECK(spkStarts == 1 && spkStops == 1 && spkBlocks == 10 + 25 && near(spkPeak, 127, 1));
	s.setVolume(50);
	s.playTone(1000, SOUND_MANUAL_STOP);
	run();
	CHECK(near(spkPeak, 31, 1));
	/*  時間を指定すると，その間待ってから止める。鳴り終えた後に残った起床では鳴らさない */
	delayed = 0U;
	s.playTone(1000, 300);
	CHECK(delayed == 300000U);
	run();
	CHECK(spkStarts == 0);
	return 0;
}

static int
test_heap(void)
{
	void	*p[64];
	char	*all;

	for (int round = 0; round < 50; round++) {
		for (int i = 0; i < 64; i++) {
			size_t	n = static_cast<size_t>((i * 37 + round * 11) % 200 + 1);

			p[i] = ::operator new(n);
			memset(p[i], i, n);
		}
		for (int i = 0; i < 64; i++) {
			int		k = (i * 29 + round) % 64;			/* 確保と違う順に返す */
			size_t	n = static_cast<size_t>((k * 37 + round * 11) % 200 + 1);

			for (size_t j = 0; j < n; j++) {
				CHECK(static_cast<char *>(p[k])[j] == k);
			}
			::operator delete(p[k]);
		}
	}
	/*  全部返せば，また大きな 1 つが取れる */
	all = static_cast<char *>(::operator new(30000, std::nothrow));
	CHECK(all != nullptr);
	CHECK(::operator new(30000, std::nothrow) == nullptr);
	CHECK(::operator new(static_cast<size_t>(-1), std::nothrow) == nullptr);
	::operator delete(all);
	/*  足りないときは，モータを止めてからカーネルを終わらせる */
	int		before = stopOrder;
	bool	ended = false;
	try {
		(void) ::operator new(40000);
	}
	catch (const Done &) {
		ended = true;
	}
	CHECK(ended && stopOrder > before);
	return 0;
}

int
main(void)
{
	static const struct { const char *name; int (*fn)(void); } t[] = {
		{ "start", test_start }, { "clock", test_clock }, { "motor", test_motor }, { "servo", test_servo }, { "color", test_color }, { "quad", test_quad },
		{ "line_tracer", test_line_tracer },
		{ "ultrasonic", test_ultrasonic }, { "hub", test_hub }, { "display", test_display }, { "draw", test_draw },
		{ "imu", test_imu }, { "speaker", test_speaker }, { "heap", test_heap }
	};
	int		bad = 0;

	for (const auto &e : t) {
		if (e.fn() != 0) {
			printf("  NG: %s\n", e.name);
			bad++;
		}
	}
	if (mtxErrors != 0 || mtx[LIBCPP_MTX_HUB] != 0 || mtx[LIBCPP_MTX_MBOT2] != 0 || mtx[LIBCPP_MTX_HEAP] != 0) {
		printf("  NG: 排他の確保と解放が対になっていない\n");
		bad++;
	}
	return (bad == 0) ? 0 : 1;
}
