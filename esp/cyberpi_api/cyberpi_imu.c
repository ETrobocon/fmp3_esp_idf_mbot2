/*
 *  CyberPi 内蔵のモーションセンサー。説明は cyberpi_imu.h。
 *  レジスタの番地とビットは MPU-6886（同じ系列）と同じである。
 */
#include "cyberpi_i2c.h"
#include "cyberpi_imu.h"
#include "cyberpi_port.h"

#define IMU_ADDR		0x69U

#define REG_SMPLRT_DIV	0x19U
#define REG_CONFIG		0x1AU
#define REG_GYRO_CONFIG	0x1BU
#define REG_ACCEL_CONFIG	0x1CU
#define REG_ACCEL_XOUT_H	0x3BU	/* 加速度 6・温度 2・角速度 6 バイト（上位が先） */
#define REG_PWR_MGMT_1	0x6BU
#define REG_WHO_AM_I	0x75U
#define DATA_BYTES		14

/* 純正ファームウェアが受け付ける 2 種類 */
#define ID_A			0x0FU
#define ID_B			0x2EU

#define ZERO_SAMPLES	50			/* 静止時の角速度を平均する回数 */
#define ZERO_INTERVAL_MS	10U
#define ZERO_SPREAD		300			/* これ以上ばらつけば動いていると見なす（1/100 度/秒） */

bool
cyberpi_imu_init(uint8_t *id)
{
	static const uint8_t	setting[][2] = {
		{ REG_PWR_MGMT_1, 0x00U },		/* スリープを解く */
		{ REG_CONFIG, 0x01U },			/* ローパスフィルタ */
		{ REG_GYRO_CONFIG, 0x18U },		/* ±2000 度/秒 */
		{ REG_ACCEL_CONFIG, 0x08U },	/* ±4g */
		{ REG_SMPLRT_DIV, 0x09U },		/* 100 回/秒 */
	};
	uint8_t	v = 0U;
	int		i;

	*id = 0U;
	if (!cyberpi_i2c_read(IMU_ADDR, REG_WHO_AM_I, id) || (*id != ID_A && *id != ID_B)) {
		return false;
	}
	for (i = 0; i < (int) (sizeof(setting) / sizeof(setting[0])); i++) {
		if (!cyberpi_i2c_write(IMU_ADDR, setting[i][0], setting[i][1])) {
			return false;
		}
		if (i == 0) {
			cyberpi_port_delay_ms(100U);	/* 角速度が落ち着くまで */
		}
	}
	for (i = 0; i < (int) (sizeof(setting) / sizeof(setting[0])); i++) {
		if (!cyberpi_i2c_read(IMU_ADDR, setting[i][0], &v) || v != setting[i][1]) {
			return false;
		}
	}
	return true;
}

static int32_t
be16(const uint8_t *p)
{
	return (int16_t) (((uint16_t) p[0] << 8) | p[1]);
}

bool
cyberpi_imu_read(cyberpi_imu_t *v)
{
	uint8_t	b[DATA_BYTES];
	int32_t	a[3], g[3];
	int		i;

	/*  1 回で読むので，6 軸とも同じ時刻の値になる */
	if (!cyberpi_i2c_read_n(IMU_ADDR, REG_ACCEL_XOUT_H, b, DATA_BYTES)) {
		return false;
	}
	for (i = 0; i < 3; i++) {
		a[i] = be16(&b[2 * i]) * 1000 / 8192;
		g[i] = be16(&b[8 + 2 * i]) * 6250 / 1024;	/* 1 度/秒 = 16.384 */
	}
	v->acc[0] = a[1];
	v->acc[1] = -a[0];
	v->acc[2] = -a[2];
	/*  チップの加速度は上向きが正なので，重力の向きにするために符号を変える */
	v->gyro[0] = -g[1];
	v->gyro[1] = g[0];
	v->gyro[2] = g[2];
	return true;
}

static int32_t
isqrt(uint32_t v)
{
	uint32_t	r = 0U, bit = 1U << 30;

	while (bit > v) {
		bit >>= 2;
	}
	for (; bit != 0U; bit >>= 2) {
		if (v >= r + bit) {
			v -= r + bit;
			r = (r >> 1) + bit;
		}
		else {
			r >>= 1;
		}
	}
	return (int32_t) r;
}

/* atan2(y, x) を 1/10 度で返す（CORDIC）。|x|, |y| は 40000 以下 */
static int32_t
atan2_ddeg(int32_t y, int32_t x)
{
	/*  atan(2^-i) を 1/1000 度で */
	static const int32_t	step[] = {
		45000, 26565, 14036, 7125, 3576, 1790, 895, 448, 224, 112, 56, 28
	};
	int32_t	angle = 0, t;
	int		i;

	if (x == 0 && y == 0) {
		return 0;
	}
	if (x < 0) {
		angle = (y >= 0) ? 180000 : -180000;
		x = -x;
		y = -y;
	}
	x *= 4096;
	y *= 4096;
	for (i = 0; i < (int) (sizeof(step) / sizeof(step[0])); i++) {
		t = x;
		if (y > 0) {
			x += y / (1 << i);
			y -= t / (1 << i);
			angle += step[i];
		}
		else {
			x -= y / (1 << i);
			y += t / (1 << i);
			angle -= step[i];
		}
	}
	return (angle + ((angle >= 0) ? 50 : -50)) / 100;
}

static int32_t
hypot2(int32_t a, int32_t b)
{
	return isqrt((uint32_t) (a * a) + (uint32_t) (b * b));
}

void
cyberpi_imu_tilt(const cyberpi_imu_t *v, int32_t *roll, int32_t *pitch)
{
	int32_t	x = v->acc[0], y = v->acc[1], z = v->acc[2];

	/*  裏返す（z が正）と，roll だけが ±90 度を超える */
	*roll = atan2_ddeg(x, (z > 0) ? -hypot2(y, z) : hypot2(y, z));
	*pitch = atan2_ddeg(-y, hypot2(x, z));
}

void
cyberpi_yaw_init(cyberpi_yaw_t *y)
{
	int		i;

	for (i = 0; i < 3; i++) {
		y->zero[i] = 0;
	}
	y->zero_ok = false;
	y->last = 0;
	y->sum = 0;
}

bool
cyberpi_yaw_zero(cyberpi_yaw_t *y)
{
	cyberpi_imu_t	v;
	int32_t			sum[3] = { 0, 0, 0 }, lo[3], hi[3];
	int				n, i;
	bool			still = true;

	for (n = 0; n < ZERO_SAMPLES; n++) {
		if (!cyberpi_imu_read(&v)) {
			return false;
		}
		for (i = 0; i < 3; i++) {
			lo[i] = (n == 0 || v.gyro[i] < lo[i]) ? v.gyro[i] : lo[i];
			hi[i] = (n == 0 || v.gyro[i] > hi[i]) ? v.gyro[i] : hi[i];
			sum[i] += v.gyro[i];
		}
		cyberpi_port_delay_ms(ZERO_INTERVAL_MS);
	}
	for (i = 0; i < 3; i++) {
		still = still && hi[i] - lo[i] < ZERO_SPREAD;
	}
	for (i = 0; still && i < 3; i++) {
		y->zero[i] = (sum[i] + ((sum[i] >= 0) ? ZERO_SAMPLES / 2 : -ZERO_SAMPLES / 2)) / ZERO_SAMPLES;
	}
	y->zero_ok = y->zero_ok || still;
	y->last = 0;
	y->sum = 0;
	return still;
}

void
cyberpi_yaw_update(cyberpi_yaw_t *y, cyberpi_imu_t *v, uint32_t dt_us)
{
	int		i;

	for (i = 0; i < 3; i++) {
		v->gyro[i] -= y->zero[i];
	}
	y->sum += (int64_t) (y->last + v->gyro[2]) * (int64_t) dt_us / 2;
	y->last = v->gyro[2];
}

int32_t
cyberpi_yaw_ddeg(const cyberpi_yaw_t *y)
{
	return (int32_t) (y->sum / 10000000);
}
