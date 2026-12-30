/*
 *  CyberPi + mBot2 の C++ API（SPIKE の API に似せたもの）の確認アプリ。自分のアプリを作るときの
 *  ひな形にもなる。
 *
 *  USB シリアル（UART0，115200bps）から「名前 引数 …」を 1 行ずつ受けて，同じ名前の機能を試す。
 *  一覧は help で出る。起動したときに行うのは，停止の送信と値の読出しだけで，何も動かさない。
 *  車輪を回す命令は，指定した時間（最長 3 秒）の後に必ず止める。タスクが固まったら RWDT で
 *  再起動し，C++ API の起動処理が止める。
 */
#include <initializer_list>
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
extern "C" {
#include "syssvc/serial.h"
#include "kernel_cfg.h"
#include "target_syssvc.h"
#include "demo_restart_esp32.h"
}
#include "cpp_check.h"

using namespace cyberpi_api;

#define PORTID			1
#define WDT_MS			10000U
#define RUN_MS_MAX		3000
#define MAX_ARG			5

/*  ETロボコンの公式サンプルと同じポートと向き。グローバルなオブジェクトは起動処理の中で作られる */
static Motor			leftWheel(EPort::PORT_EM1, Motor::EDirection::COUNTERCLOCKWISE, true);
static Motor			rightWheel(EPort::PORT_EM2, Motor::EDirection::CLOCKWISE, true);
static ColorSensor		colorSensor(EPort::PORT_MBUILD2);
static ColorSensor		quadSensor(EPort::PORT_MBUILD2, ColorSensor::EChannel::ALL);
static UltrasonicSensor	ultrasonicSensor(EPort::PORT_MBUILD2);
/*  S3 と S4 の範囲は，確認に使った 1 台のロボットアーム（手先と腕）で測った値。組み方が違えば変えること */
static Servo			servo[] = {
	Servo(EPort::PORT_S1), Servo(EPort::PORT_S2), Servo(EPort::PORT_S3, 20, 149), Servo(EPort::PORT_S4, 80, 150)
};
static IMU				imu;
static Battery			battery;
static Button			button;
static Display			display;
static Light			light;
static Speaker			speaker;
static Clock			stopwatch;

static void
put(const char *s)
{
	uint_t	n = 0U;

	while (s[n] != '\0') {
		n++;
	}
	(void) serial_wri_dat(PORTID, s, n);
}

static void
put(int32_t v)
{
	char		buf[13];
	int			i = 12;
	uint32_t	u = (v < 0) ? 0U - static_cast<uint32_t>(v) : static_cast<uint32_t>(v);

	buf[i] = '\0';
	do {
		buf[--i] = static_cast<char>('0' + u % 10U);
		u /= 10U;
	} while (u != 0U);
	if (v < 0) {
		buf[--i] = '-';
	}
	buf[--i] = ' ';
	put(&buf[i]);
}

/*  1/10 の位まで */
static void
put(float v)
{
	int32_t	t = static_cast<int32_t>(v * 10.0f + ((v >= 0.0f) ? 0.5f : -0.5f));

	put((t < 0) ? " -" : " ");
	t = (t < 0) ? -t : t;
	put(t / 10);
	char	frac[] = { '.', static_cast<char>('0' + t % 10), '\0' };
	put(frac);
}

/*  put(名前, 値, 値, …) で 1 行にする */
template <typename... T>
static void
show(const char *name, T... v)
{
	put(name);
	(put(v), ...);
	put("\n");
}

static void
wait_ms(int32_t ms)
{
	for (; ms > 0; ms -= 100) {
		demo_wdt_feed();
		stopwatch.wait(((ms > 100) ? 100U : static_cast<uint32_t>(ms)) * 1000U);
	}
}

static void
show_motor()
{
	show("motor count", leftWheel.getCount(), rightWheel.getCount());
	show("motor speed[deg/s]", leftWheel.getSpeed(), rightWheel.getSpeed());
	show("motor power[%]", leftWheel.getPower(), rightWheel.getPower());
	show("motor stalled", static_cast<int32_t>(leftWheel.isStalled()), static_cast<int32_t>(rightWheel.isStalled()));
}

static void
show_color(int32_t reflection, const ColorSensor::RGB &rgb, const ColorSensor::HSV &hsv, const ColorSensor::HSV &near)
{
	show(" ", reflection, " /", static_cast<int32_t>(rgb.r), static_cast<int32_t>(rgb.g), static_cast<int32_t>(rgb.b),
		" /", static_cast<int32_t>(hsv.h), static_cast<int32_t>(hsv.s), static_cast<int32_t>(hsv.v),
		" /", static_cast<int32_t>(near.h), static_cast<int32_t>(near.s), static_cast<int32_t>(near.v));
}

static void
show_color()
{
	int32_t				reflection[ColorSensor::NUM_CHANNELS];
	ColorSensor::RGB	rgb[ColorSensor::NUM_CHANNELS], one;
	ColorSensor::HSV	hsv[ColorSensor::NUM_CHANNELS], near[ColorSensor::NUM_CHANNELS], oneHsv, oneNear;

	put("color L2 L1 R1 R2, average, R1 only: reflection / RGB / HSV / nearest HSV\n");
	quadSensor.getReflection(reflection);
	quadSensor.getRGB(rgb);
	quadSensor.getHSV(hsv);
	quadSensor.getColor(near);
	for (int i = ColorSensor::NUM_CHANNELS - 1; i >= 0; i--) {
		show_color(reflection[i], rgb[i], hsv[i], near[i]);
	}
	for (const ColorSensor *s : { &quadSensor, &colorSensor }) {
		s->getRGB(one);
		s->getHSV(oneHsv);
		s->getColor(oneNear);
		show_color(s->getReflection(), one, oneHsv, oneNear);
	}
}

static void
show_values(const char *name, const ColorSensor::Values &v)
{
	put(name);
	for (int i = ColorSensor::NUM_CHANNELS - 1; i >= 0; i--) {
		put(" /");
		put(v.intensity[i]);
		put(v.white[i] ? " W " : " B ");
		put(ColorSensor::getColorName(v.color[i]));
	}
	show(" / offset", v.offset);
}

/*  センサー自身が判定した値。まとめて読んだものと，1 つずつ読んだもの */
static void
show_quad()
{
	ColorSensor::Values	all, one;

	quadSensor.getValues(all);
	show_values("quad L2 L1 R1 R2 at once", all);
	quadSensor.getIntensity(one.intensity);
	quadSensor.isWhite(one.white);
	quadSensor.detectColor(one.color);
	one.offset = quadSensor.getLineOffset();
	show_values("quad L2 L1 R1 R2 each   ", one);
	show("quad all: intensity white", quadSensor.getIntensity(), static_cast<int32_t>(quadSensor.isWhite()),
		" color ", ColorSensor::getColorName(quadSensor.detectColor()),
		" R1:", colorSensor.getIntensity(), static_cast<int32_t>(colorSensor.isWhite()), " ",
		ColorSensor::getColorName(colorSensor.detectColor()));
}

/*  意味の分からない値。読むと，しばらくほかの値が小さくなる */
static void
show_quad_raw()
{
	int32_t	evm[ColorSensor::NUM_CHANNELS], reflect[ColorSensor::NUM_CHANNELS];

	quadSensor.getEvmValue(evm);
	quadSensor.getReflectValue(reflect);
	show("quad evm", evm[3], evm[2], evm[1], evm[0], " reflect", reflect[3], reflect[2], reflect[1], reflect[0]);
}

/*  item を 100ms ごとに ms の間受け取り，止めてから，届かなくなったことを確かめる */
static void
check_report(int32_t item, int32_t ms)
{
	ColorSensor::Values	v;
	int32_t				n = 0, rest = 0;

	if (item < 0 || item > static_cast<int32_t>(ColorSensor::EReport::INTENSITY)) {
		put("item 0=values 1=color 2=offset 3=white 4=intensity\n");
		return;
	}
	quadSensor.setReport(static_cast<ColorSensor::EReport>(item), ColorSensor::EReportMode::PERIOD, 100);
	for (Clock t; t.now() < static_cast<uint64_t>(ms) * 1000U; ) {
		demo_wdt_feed();
		n += quadSensor.receiveReport(v, 300) ? 1 : 0;
	}
	quadSensor.setReport(static_cast<ColorSensor::EReport>(item), ColorSensor::EReportMode::OFF);
	wait_ms(200);
	while (quadSensor.receiveReport(v, 0)) {			/* 止める前に届いた分 */
	}
	for (Clock t; t.now() < 500000U; ) {
		rest += quadSensor.receiveReport(v, 100) ? 1 : 0;
	}
	show("report received", n, " after off", rest);
	show_values("last", v);
}

static void
show_servo()
{
	show("servo hasError", static_cast<int32_t>(servo[0].hasError()), static_cast<int32_t>(servo[1].hasError()),
		static_cast<int32_t>(servo[2].hasError()), static_cast<int32_t>(servo[3].hasError()),
		" angle S1-S4", servo[0].getAngle(), servo[1].getAngle(), servo[2].getAngle(), servo[3].getAngle());
}

/*  n は 1〜4（S1〜S4） */
static const Servo &
servo_of(int32_t n)
{
	static const Servo	none(EPort::PORT_MBUILD2);		/* 何もしない */

	return (n >= 1 && n <= 4) ? servo[n - 1] : none;
}

static void
show_imu()
{
	IMU::Acceleration		a;
	IMU::AngularVelocity	w;

	imu.getAcceleration(a);
	imu.getAngularVelocity(w);
	show("imu ready stationary", static_cast<int32_t>(imu.isReady()), static_cast<int32_t>(imu.isStationary()));
	show("imu acc[mm/s2]", a.x, a.y, a.z);
	show("imu gyro[deg/s]", w.x, w.y, w.z);
	show("imu heading[deg]", imu.getHeading());
}

static void
show_info()
{
	show("hasError motor", static_cast<int32_t>(leftWheel.hasError()), static_cast<int32_t>(rightWheel.hasError()),
		" color", static_cast<int32_t>(colorSensor.hasError()), " ultrasonic", static_cast<int32_t>(ultrasonicSensor.hasError()),
		" imu", static_cast<int32_t>(imu.hasError()), " display", static_cast<int32_t>(display.hasError()),
		" button", static_cast<int32_t>(button.hasError()), " battery", static_cast<int32_t>(battery.hasError()));
	show("battery[mV]", static_cast<int32_t>(battery.getVoltage()));
	show("distance[mm]", ultrasonicSensor.getDistance());
	show_motor();
	show_color();
	show_quad();
	show_servo();
	show_imu();
	show("errors", static_cast<int32_t>(cyberpi::getErrorCount()));
	show("uptime[ms]", static_cast<int32_t>(stopwatch.now() / 1000U));
}

/*  車輪を回し，止める直前と止めた後の値を出す */
static void
run(bool speed, int32_t left, int32_t right, int32_t ms, int32_t how)
{
	ms = (ms < 0) ? 0 : (ms > RUN_MS_MAX) ? RUN_MS_MAX : ms;
	leftWheel.resetCount();
	rightWheel.resetCount();
	if (speed) {
		leftWheel.setSpeed(left);
		rightWheel.setSpeed(right);
	}
	else {
		leftWheel.setPower(left);
		rightWheel.setPower(right);
	}
	wait_ms(ms);
	show_motor();
	for (Motor *m : { &leftWheel, &rightWheel }) {
		if (how == 1) {
			m->brake();
		}
		else if (how == 2) {
			m->hold();
		}
		else {
			m->stop();
		}
	}
	int32_t	l = leftWheel.getCount(), r = rightWheel.getCount();
	wait_ms(500);
	show("after stop: count", l, r, " ->", leftWheel.getCount(), rightWheel.getCount());
	if (how == 2) {
		wait_ms(3000);			/* 手で回して，保っているか確かめる時間 */
		leftWheel.stop();
		rightWheel.stop();
	}
}

/*  押されているボタンを ms の間出す */
static void
show_buttons(int32_t ms)
{
	int32_t	last = -1;

	for (Clock t; t.now() < static_cast<uint64_t>(ms) * 1000U; wait_ms(20)) {
		int32_t	now = (button.isLeftPressed() ? 1 : 0) | (button.isCenterPressed() ? 2 : 0)
						| (button.isRightPressed() ? 4 : 0) | (button.isBluetoothPressed() ? 8 : 0);

		if (now != last) {
			show("button left=1 center=2 right=4 bluetooth=8:", now);
			last = now;
		}
	}
}

static void
show_heading(int32_t ms)
{
	imu.resetHeading();
	for (Clock t; t.now() < static_cast<uint64_t>(ms) * 1000U; ) {
		wait_ms(500);
		show("heading stationary", imu.getHeading(), static_cast<int32_t>(imu.isStationary()));
	}
}

/*
 *  もう一方のプロセッサのタスクからも同時に使い，排他を確かめる
 */
static volatile bool	loading, timing;
static volatile int32_t	loadCount, loadBad;

/*  時刻を続けて読み，1 秒以上飛んだ回数と戻った回数を数える */
struct Watch {
	uint64_t	last;
	int32_t		jump = 0, back = 0;

	explicit Watch(uint64_t t) : last(t) {}
	void see(uint64_t t)
	{
		jump += (t > last && t - last > 1000000U) ? 1 : 0;
		back += (t < last) ? 1 : 0;
		last = t;
	}
};

static uint64_t
system_time()
{
	SYSTIM	t = 0U;

	(void) get_tim(&t);
	return t;
}

void
load_task(EXINF exinf)
{
	(void) exinf;
	libcpp_sync();

	Battery				b;
	Button				k;
	UltrasonicSensor	u(EPort::PORT_MBUILD2);

	for (;;) {
		(void) dly_tsk(10000U);
		while (timing) {
			(void) stopwatch.now();
			(void) system_time();
			loadCount = loadCount + 1;
		}
		if (!loading) {
			continue;
		}
		uint16_t	mv = b.getVoltage();

		(void) k.isLeftPressed();
		(void) u.getDistance();
		loadCount = loadCount + 1;
		if (mv < 2500U || mv > 4500U) {
			loadBad = loadBad + 1;
		}
	}
}

static void
stress(int32_t ms)
{
	uint32_t	err = cyberpi::getErrorCount();
	int32_t		n = 0;

	loadCount = loadBad = 0;
	loading = true;
	speaker.setVolume(10);
	speaker.playTone(1000, SOUND_MANUAL_STOP);
	for (Clock t; t.now() < static_cast<uint64_t>(ms) * 1000U; n++) {
		demo_wdt_feed();
		light.turnOnColor((n % 2 == 0) ? Light::EColor::GREEN : Light::EColor::BLUE);
		display.showNumber(static_cast<int8_t>(n % 100));
		(void) colorSensor.getReflection();
		(void) leftWheel.getCount();
		int	*p = new int[1 + n % 50];		/* 確保と解放も混ぜる */
		delete[] p;
	}
	speaker.stop();
	loading = false;
	light.turnOff();
	wait_ms(100);
	show("stress main other bad errors", n, static_cast<int32_t>(loadCount), static_cast<int32_t>(loadBad),
		static_cast<int32_t>(cyberpi::getErrorCount() - err));
}

/*  両方のプロセッサから時刻を読み続ける。get_tim() は飛ぶことがあるが，Clock は飛ばない */
static void
check_clock(int32_t ms)
{
	uint64_t	start = stopwatch.now();
	HRTCNT		hrt = fch_hrt();
	Watch		clock(start), systim(system_time());
	int32_t		n = 0;

	ms = (ms > 5000) ? 5000 : ms;		/* RWDT より短く */
	loadCount = 0;
	timing = true;
	while (fch_hrt() - hrt < static_cast<uint32_t>(ms) * 1000U) {
		clock.see(stopwatch.now());
		systim.see(system_time());
		n++;
	}
	timing = false;
	show("clock main other", n, static_cast<int32_t>(loadCount), " elapsed[us]", static_cast<int32_t>(clock.last - start),
		" jump back", clock.jump, clock.back, " get_tim jump back", systim.jump, systim.back);
}

static void
draw_corner()
{
	uint8_t	image[25] = {
		100, 100, 100,   0,   0,
		100,   0,   0,   0,   0,
		100,   0,  50,   0,   0,
		  0,   0,   0,  25,   0,
		  0,   0,   0,   0,  10
	};

	display.setImage(image);
}

/*  色の帯，画像，文字を，今の向きで描く */
static void
draw_free()
{
	static uint16_t	px[48 * 48];
	Clock			t;
	bool			ok = display.fillRect(0, 0, Display::WIDTH, Display::HEIGHT, Display::rgb(0, 0, 64));
	int32_t			fill = static_cast<int32_t>(t.now());

	for (int i = 0; i < 48 * 48; i++) {		/* 左上が黒，右へ赤く，下へ緑に */
		px[i] = Display::rgb(static_cast<uint8_t>(i % 48 * 5), static_cast<uint8_t>(i / 48 * 5), 0U);
	}
	ok = display.fillRect(0, 12, 40, 16, Display::rgb(255, 0, 0)) && ok;
	ok = display.fillRect(44, 12, 40, 16, Display::rgb(0, 255, 0)) && ok;
	ok = display.fillRect(88, 12, 40, 16, Display::rgb(0, 0, 255)) && ok;
	t.reset();
	ok = display.drawImage(4, 36, 48, 48, px) && ok;
	int32_t			image = static_cast<int32_t>(t.now());
	ok = display.drawText(0, 0, "red   green  blue") && ok;
	ok = display.drawText(60, 40, "drawText", Display::rgb(255, 255, 0), Display::rgb(255, 0, 255)) && ok;
	ok = display.drawText(60, 56, "ABCDEFGHI", 3, 3, Display::rgb(0, 255, 255), 0U) && ok;
	ok = display.drawText(2, 120, "012345678901234567890") && ok;
	show("lcd ok", static_cast<int32_t>(ok), " outside", static_cast<int32_t>(display.fillRect(100, 0, 29, 1, 0U)),
		" fill 128x128[us]", fill, " image 48x48[us]", image);
}

/*
 *  命令の解釈
 */
static const char	*rest;			/* 命令の後ろの文字列 */

/*  X(名前, 引数の数, 引数の説明, 呼出し) */
#define COMMANDS(X) \
	X("info", 0, "", show_info()) \
	X("motor", 0, "", show_motor()) \
	X("power", 4, "left right ms 0=stop|1=brake|2=hold", run(false, a[0], a[1], a[2], a[3])) \
	X("speed", 4, "left right ms 0=stop|1=brake|2=hold", run(true, a[0], a[1], a[2], a[3])) \
	X("limit", 1, "0..100", show("old limit", leftWheel.setDutyLimit(a[0]), rightWheel.setDutyLimit(a[0]))) \
	X("stop", 0, "", (leftWheel.stop(), rightWheel.stop())) \
	X("color", 0, "", show_color()) \
	X("distance", 0, "", show("distance[mm]", ultrasonicSensor.getDistance())) \
	X("eyes", 4, "0..100 x4", ultrasonicSensor.setLight(a[0], a[1], a[2], a[3])) \
	X("quad", 0, "", show_quad()) \
	X("quad_raw", 0, "", show_quad_raw()) \
	X("quad_report", 2, "0=values|1=color|2=offset|3=white|4=intensity ms", check_report(a[0], a[1])) \
	X("quad_light", 1, "0..127", quadSensor.setLightColor(a[0])) \
	X("quad_rgb_light", 1, "0..127", quadSensor.setRGBLightColor(a[0])) \
	X("quad_calibrate_on_white_paper", 0, "", quadSensor.calibrate()) \
	X("quad_study_changes_setting", 0, "", quadSensor.study()) \
	X("servo", 0, "", show_servo()) \
	X("servo_set", 2, "1..4 deg", servo_of(a[0]).setAngle(a[1])) \
	X("servo_add", 2, "1..4 diff", servo_of(a[0]).addAngle(a[1])) \
	X("servo_off", 1, "1..4", servo_of(a[0]).release()) \
	X("imu", 0, "", show_imu()) \
	X("heading", 1, "ms", show_heading(a[0])) \
	X("tilt", 1, "deg", imu.setTilt(static_cast<float>(a[0]))) \
	X("button", 1, "ms", show_buttons(a[0])) \
	X("light", 1, "0..13", light.turnOnColor(static_cast<Light::EColor>(a[0]))) \
	X("up", 1, "0=top|1=left|2=right|3=bottom", display.setOrientation(static_cast<Display::EOrientation>(a[0]))) \
	X("off", 0, "", display.off()) \
	X("pixel", 3, "row column brightness", display.setOnePixel(static_cast<uint8_t>(a[0]), static_cast<uint8_t>(a[1]), static_cast<uint8_t>(a[2]))) \
	X("image", 0, "", draw_corner()) \
	X("fill", 5, "x y w h rgb565", show("result", static_cast<int32_t>(display.fillRect(a[0], a[1], a[2], a[3], static_cast<uint16_t>(a[4]))))) \
	X("lcd", 0, "", draw_free()) \
	X("number", 1, "-128..127", display.showNumber(static_cast<int8_t>(a[0]))) \
	X("text", -1, "string", display.showText(rest, 400, 100)) \
	X("scroll", -1, "string", display.scrollText(rest, 50)) \
	X("volume", 1, "0..100", speaker.setVolume(static_cast<uint8_t>(a[0]))) \
	X("tone", 2, "hz ms(-1=until stop)", speaker.playTone(static_cast<uint16_t>(a[0]), a[1])) \
	X("quiet", 0, "", speaker.stop()) \
	X("clock", 1, "ms", check_clock(a[0])) \
	X("stress", 1, "ms", stress(a[0]))

/*  先頭の語が name なら，その次の位置を返す */
static const char *
match(const char *line, const char *name)
{
	while (*name != '\0' && *line == *name) {
		line++;
		name++;
	}
	return (*name == '\0' && (*line == '\0' || *line == ' ')) ? line : nullptr;
}

/*  空白で区切られた 10 進数を読む。戻り値は個数（負: 数でないものがある，多すぎる） */
static int
parse(const char *p, int32_t a[MAX_ARG])
{
	for (int n = 0; ; n++) {
		while (*p == ' ') {
			p++;
		}
		if (*p == '\0') {
			return n;
		}
		bool	neg = *p == '-';
		int		digits = 0;

		if (n == MAX_ARG) {
			return -1;
		}
		p += neg ? 1 : 0;
		for (a[n] = 0; *p >= '0' && *p <= '9' && digits < 8; digits++) {
			a[n] = a[n] * 10 + (*p++ - '0');
		}
		if (digits == 0 || (*p != ' ' && *p != '\0')) {
			return -1;
		}
		a[n] = neg ? -a[n] : a[n];
	}
}

static void
execute(const char *line)
{
	const char	*p;
	int32_t		a[MAX_ARG] = { 0 };

	if (match(line, "help") != nullptr) {
#define X(name, num, args, call)	put(name " " args "\n");
		COMMANDS(X)
#undef X
		return;
	}
#define X(name, num, args, call) \
	if ((p = match(line, name)) != nullptr) { \
		rest = (*p == ' ') ? p + 1 : p; \
		if ((num) >= 0 && parse(p, a) != (num)) { \
			put("usage: " name " " args "\n"); \
			return; \
		} \
		call; \
		put("ok\n"); \
		return; \
	}
	COMMANDS(X)
#undef X
	put("unknown command. type help\n");
}

void
main_task(EXINF exinf)
{
	static char		line[64];
	T_SERIAL_RPOR	rpor;
	uint_t			n = 0U;
	char			c;

	(void) exinf;
	libcpp_sync();
	demo_wdt_start(WDT_MS);
	(void) serial_opn_por(PORTID);		/* ログタスクが先に開いていれば E_OBJ でよい */
	(void) serial_ctl_por(PORTID, IOCTL_CRLF | IOCTL_FCSND);
	put("CyberPi C++ API check: ");
	put(demo_reset_reason_str());
	put("\n");
	display.showChar('C');
	wait_ms(1500);						/* IMU が静止時のずれを測るまで */
	show_info();
	put("ready\n");

	for (;;) {
		demo_wdt_feed();
		while (serial_ref_por(PORTID, &rpor) == E_OK && rpor.reacnt > 0U
				&& serial_rea_dat(PORTID, &c, 1U) == 1) {
			if (c == '\r' || c == '\n') {
				line[n] = '\0';
				if (n > 0U) {
					execute(line);
				}
				n = 0U;
			}
			else if (n < sizeof(line) - 1U) {
				line[n++] = c;
			}
		}
		(void) dly_tsk(5000U);
	}
}
