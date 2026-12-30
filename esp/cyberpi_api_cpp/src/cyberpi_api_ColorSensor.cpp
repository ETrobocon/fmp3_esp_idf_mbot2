/*
 *  カラーセンサ。説明は ColorSensor.h。
 *
 *  いちばん近い色の選び方（cost()）は，SPIKE の C API（spike-rt の pup_colorsensor.c）と同じ式である。
 *  元は Pybricks の pb_color_map.c（Copyright (c) 2018-2020 The Pybricks Authors，MIT ライセンス）。
 */
#include "ColorSensor.h"
#include "internal.h"

using namespace cyberpi_api;
using namespace cyberpi;

#define MAX_COLORS		30

/*  赤，黄，緑，青，白，無し（SPIKE と同じ） */
static pup_color_hsv_t	colors[MAX_COLORS] = {
	{ 0U, 100U, 100U }, { 60U, 100U, 100U }, { 120U, 100U, 100U }, { 240U, 100U, 100U },
	{ 0U, 0U, 100U }, { 0U, 0U, 0U }
};
static int32_t	numColors = 6;
static ColorSensor::RGB	last[ColorSensor::NUM_CHANNELS];	/* 最後に読めた値 */
static_assert(ColorSensor::NUM_CHANNELS == MBOT2_QUAD_CH, "Quad RGB");

/*  センサー自身が判定した値で，最後に読めたもの */
static mbot2_quad_t	judged = { { 0U, 0U, 0U, 0U }, { 0U, 0U, 0U, 0U }, { 255U, 255U, 255U, 255U }, 0 };

static int
diff(int a, int b)
{
	return (a > b) ? a - b : b - a;
}

static int32_t
cost(const pup_color_hsv_t &x, const pup_color_hsv_t &c)
{
	int		hue = 0;

	/*  彩度がごく低い色では，色相を比べても意味がない */
	if (c.s > 5U && x.s > 5U) {
		hue = diff(c.h, x.h);
		hue = (hue > 180) ? 360 - hue : hue;
	}
	int		value = diff(x.v, c.v);
	int		saturation = diff(x.s, c.s) + (100 - c.s) / 2;

	return hue * hue + 5 * saturation * saturation + 2 * value * value;
}

ColorSensor::ColorSensor(EPort port, EChannel channel)
	: mChannel(static_cast<uint8_t>(channel)), mHasError(port != EPort::PORT_MBUILD2 || getQuad()->bus < 0)
{
}

/*  4 個を 1 回の通信で読む。配列の順は EChannel と同じ */
void
ColorSensor::read(RGB (&rgb)[NUM_CHANNELS]) const
{
	uint16_t	v[MBOT2_QUAD_CH][3];
	Lock		lock(EBus::MBOT2);
	bool		ok = !mHasError && check(mbot2_quad_rgb(getQuad(), v));

	for (int i = 0; i < NUM_CHANNELS; i++) {
		if (ok) {
			last[i] = { v[i][0], v[i][1], v[i][2] };
		}
		rgb[i] = last[i];
	}
}

static void
to_hsv(const ColorSensor::RGB &c, ColorSensor::HSV &hsv)
{
	int		max = (c.r > c.g) ? c.r : c.g;
	int		min = (c.r < c.g) ? c.r : c.g;
	max = (c.b > max) ? c.b : max;
	min = (c.b < min) ? c.b : min;
	int		chroma = max - min, h = 0;

	if (chroma > 0) {
		if (max == c.r) {
			h = 60 * (c.g - c.b) / chroma;
		}
		else if (max == c.g) {
			h = 60 * (c.b - c.r) / chroma + 120;
		}
		else {
			h = 60 * (c.r - c.g) / chroma + 240;
		}
		h = (h < 0) ? h + 360 : h;
	}
	hsv.h = static_cast<uint16_t>(h);
	hsv.s = static_cast<uint8_t>((max > 0) ? 100 * chroma / max : 0);
	hsv.v = static_cast<uint8_t>(clamp(100 * max / 255, 0, 100));
}

/*  hsv を，検出する色のうち，いちばん近いものに置き換える */
static void
to_nearest(ColorSensor::HSV &hsv)
{
	const pup_color_hsv_t	x = { hsv.h, hsv.s, hsv.v };
	Lock					lock(EBus::MBOT2);
	const pup_color_hsv_t	*best = &colors[0];

	for (int32_t i = 1; i < numColors; i++) {
		if (cost(x, colors[i]) < cost(x, *best)) {
			best = &colors[i];
		}
	}
	hsv.h = best->h;
	hsv.s = best->s;
	hsv.v = best->v;
}

static int32_t
to_reflection(const ColorSensor::RGB &c)
{
	return (c.r + c.g + c.b) * 100 / (3 * 255);
}

void
ColorSensor::getRGB(RGB &rgb) const
{
	RGB		c[NUM_CHANNELS];

	read(c);
	if (mChannel < NUM_CHANNELS) {
		rgb = c[mChannel];
		return;
	}

	int		sum[3] = { NUM_CHANNELS / 2, NUM_CHANNELS / 2, NUM_CHANNELS / 2 };		/* 四捨五入 */

	for (const RGB &e : c) {
		sum[0] += e.r;
		sum[1] += e.g;
		sum[2] += e.b;
	}
	rgb.r = static_cast<uint16_t>(sum[0] / NUM_CHANNELS);
	rgb.g = static_cast<uint16_t>(sum[1] / NUM_CHANNELS);
	rgb.b = static_cast<uint16_t>(sum[2] / NUM_CHANNELS);
}

void
ColorSensor::getRGB(RGB (&rgb)[NUM_CHANNELS]) const
{
	read(rgb);
}

void
ColorSensor::getHSV(HSV &hsv, bool surface) const
{
	RGB		c;

	(void) surface;
	getRGB(c);
	to_hsv(c, hsv);
}

void
ColorSensor::getHSV(HSV (&hsv)[NUM_CHANNELS]) const
{
	RGB		c[NUM_CHANNELS];

	read(c);
	for (int i = 0; i < NUM_CHANNELS; i++) {
		to_hsv(c[i], hsv[i]);
	}
}

void
ColorSensor::getColor(HSV &hsv, bool surface) const
{
	getHSV(hsv, surface);
	to_nearest(hsv);
}

void
ColorSensor::getColor(HSV (&hsv)[NUM_CHANNELS]) const
{
	getHSV(hsv);
	for (HSV &e : hsv) {
		to_nearest(e);
	}
}

int32_t
ColorSensor::getReflection() const
{
	RGB		c;

	getRGB(c);
	return to_reflection(c);
}

void
ColorSensor::getReflection(int32_t (&reflection)[NUM_CHANNELS]) const
{
	RGB		c[NUM_CHANNELS];

	read(c);
	for (int i = 0; i < NUM_CHANNELS; i++) {
		reflection[i] = to_reflection(c[i]);
	}
}

void
ColorSensor::setDetectableColors(int32_t size, pup_color_hsv_t *list) const
{
	Lock	lock(EBus::MBOT2);

	if (size < 1 || size > MAX_COLORS) {
		return;
	}
	for (int32_t i = 0; i < size; i++) {
		colors[i] = list[i];
	}
	numColors = size;
}

/*
 *  センサー自身が判定した値。読めなければ，前回の値が judged に残っている
 */
static ColorSensor::EColor
to_color(uint8_t number)
{
	return (number <= static_cast<uint8_t>(ColorSensor::EColor::BLACK)) ? static_cast<ColorSensor::EColor>(number)
																		: ColorSensor::EColor::UNKNOWN;
}

/*  MBOT2 を排他して呼ぶ */
static void
to_values(ColorSensor::Values &values)
{
	for (int i = 0; i < ColorSensor::NUM_CHANNELS; i++) {
		values.intensity[i] = judged.intensity[i];
		values.white[i] = judged.white[i] != 0U;
		values.color[i] = to_color(judged.color[i]);
	}
	values.offset = judged.offset;
}

void
ColorSensor::getValues(Values &values) const
{
	Lock	lock(EBus::MBOT2);

	if (!mHasError) {
		(void) check(mbot2_quad_read(getQuad(), &judged));
	}
	to_values(values);
}

void
ColorSensor::getIntensity(int32_t (&intensity)[NUM_CHANNELS]) const
{
	Lock	lock(EBus::MBOT2);

	if (!mHasError) {
		(void) check(mbot2_quad_intensity(getQuad(), judged.intensity));
	}
	for (int i = 0; i < NUM_CHANNELS; i++) {
		intensity[i] = judged.intensity[i];
	}
}

int32_t
ColorSensor::getIntensity() const
{
	int32_t	v[NUM_CHANNELS];

	getIntensity(v);
	return (mChannel < NUM_CHANNELS) ? v[mChannel] : (v[0] + v[1] + v[2] + v[3] + NUM_CHANNELS / 2) / NUM_CHANNELS;
}

void
ColorSensor::isWhite(bool (&white)[NUM_CHANNELS]) const
{
	Lock	lock(EBus::MBOT2);

	if (!mHasError) {
		(void) check(mbot2_quad_white(getQuad(), judged.white));
	}
	for (int i = 0; i < NUM_CHANNELS; i++) {
		white[i] = judged.white[i] != 0U;
	}
}

bool
ColorSensor::isWhite() const
{
	bool	v[NUM_CHANNELS];

	isWhite(v);
	return (mChannel < NUM_CHANNELS) ? v[mChannel] : v[0] && v[1] && v[2] && v[3];
}

void
ColorSensor::detectColor(EColor (&color)[NUM_CHANNELS]) const
{
	Lock	lock(EBus::MBOT2);

	if (!mHasError) {
		(void) check(mbot2_quad_color(getQuad(), judged.color));
	}
	for (int i = 0; i < NUM_CHANNELS; i++) {
		color[i] = to_color(judged.color[i]);
	}
}

ColorSensor::EColor
ColorSensor::detectColor() const
{
	EColor	v[NUM_CHANNELS];

	detectColor(v);
	if (mChannel < NUM_CHANNELS) {
		return v[mChannel];
	}
	return (v[0] == v[1] && v[1] == v[2] && v[2] == v[3]) ? v[0] : EColor::UNKNOWN;
}

const char *
ColorSensor::getColorName(EColor color)
{
	return mbot2_quad_color_name(static_cast<uint8_t>(color));
}

int32_t
ColorSensor::getLineOffset() const
{
	Lock	lock(EBus::MBOT2);

	if (!mHasError) {
		(void) check(mbot2_quad_offset(getQuad(), &judged.offset));
	}
	return judged.offset;
}

static void
get_raw(bool usable, bool (*read)(const mbot2_dev_t *, uint16_t *), int32_t *value)
{
	Lock		lock(EBus::MBOT2);
	uint16_t	v[MBOT2_QUAD_CH] = { 0U, 0U, 0U, 0U };

	if (usable) {
		(void) check(read(getQuad(), v));
	}
	for (int i = 0; i < MBOT2_QUAD_CH; i++) {
		value[i] = v[i];
	}
}

void
ColorSensor::getEvmValue(int32_t (&value)[NUM_CHANNELS]) const
{
	get_raw(!mHasError, mbot2_quad_evm, value);
}

void
ColorSensor::getReflectValue(int32_t (&value)[NUM_CHANNELS]) const
{
	get_raw(!mHasError, mbot2_quad_reflect, value);
}

/*
 *  センサーの設定
 */
void
ColorSensor::calibrate() const
{
	Lock	lock(EBus::MBOT2);

	if (!mHasError) {
		(void) check(mbot2_quad_calibrate(getQuad()));
	}
}

void
ColorSensor::study() const
{
	Lock	lock(EBus::MBOT2);

	if (!mHasError) {
		(void) check(mbot2_quad_study(getQuad()));
	}
}

void
ColorSensor::setLightColor(int value) const
{
	Lock	lock(EBus::MBOT2);

	if (!mHasError) {
		(void) check(mbot2_quad_light_color(getQuad(), clamp(value, 0, 127)));
	}
}

void
ColorSensor::setRGBLightColor(int value) const
{
	Lock	lock(EBus::MBOT2);

	if (!mHasError) {
		(void) check(mbot2_quad_rgb_color(getQuad(), clamp(value, 0, 127)));
	}
}

/*
 *  自動送信
 */
void
ColorSensor::setReport(EReport item, EReportMode mode, uint32_t period_ms) const
{
	static const mbot2_quad_report_t	items[] = {			/* EReport の順 */
		MBOT2_QUAD_REPORT_ALL, MBOT2_QUAD_REPORT_COLOR, MBOT2_QUAD_REPORT_OFFSET, MBOT2_QUAD_REPORT_WHITE,
		MBOT2_QUAD_REPORT_INTENSITY
	};
	int		m = (mode == EReportMode::PERIOD) ? MBOT2_REPORT_PERIOD
				: (mode == EReportMode::CHANGE) ? MBOT2_REPORT_CHANGE : MBOT2_REPORT_OFF;
	Lock	lock(EBus::MBOT2);

	if (!mHasError) {
		(void) check(mbot2_quad_report(getQuad(), items[static_cast<int>(item)], m,
							clamp<uint32_t>(period_ms, MBOT2_REPORT_MS_MIN, MBOT2_REPORT_MS_MAX)));
	}
}

/*  待つ間は排他を解き，ほかのタスクを止めない */
bool
ColorSensor::receiveReport(Values &values, uint32_t timeout_ms) const
{
	uint64_t	start = now();

	while (!mHasError) {
		{
			Lock		lock(EBus::MBOT2);
			mbot2_msg_t	msg;

			while (mbot2_dev_receive(&msg)) {
				if (mbot2_quad_decode(&msg, &judged)) {
					to_values(values);
					return true;
				}
			}
		}
		if (now() - start >= static_cast<uint64_t>(timeout_ms) * 1000U) {
			break;
		}
		(void) dly_tsk(1000U);
	}
	return false;
}
