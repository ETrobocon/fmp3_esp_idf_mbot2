/*
 *  IMU。説明は IMU.h。
 *
 *  専用のタスクが 10ms ごとに読み，方位角を足し合わせる。静止している 0.5 秒ごとに角速度の平均を
 *  取り，静止時のずれとして引く。状態は HUB の Lock で守る。
 */
#include "IMU.h"
#include "internal.h"
extern "C" {
#include "kernel_cfg.h"
}
#include "libcpp_cfg.h"

using namespace cyberpi_api;
using namespace cyberpi;

#define PERIOD_US		10000U
#define WINDOW			50				/* 静止を判断する標本の数 */
#define GYRO_SPREAD		300				/* 静止と見なすばらつき（1/100 度/秒） */
#define ACC_SPREAD		100				/* 同（1/1000 g） */
#define GYRO_OFFSET_MAX	1000			/* 静止時のずれとしてあり得る大きさ（1/100 度/秒） */
#define GYRO_OFFSET_DIFF	100			/* 測り直したときの差の上限。ゆっくり回っているのを静止と見誤らない */
#define ONE				16384			/* setTilt() の sin と cos の 1.0 */

typedef struct {
	int32_t	x, y, z;
} vec_t;

static bool		started, failed, ready, stationary;
static vec_t	acc, gyro;					/* SPIKE の軸での最新値（1/1000 g，1/100 度/秒。ずれは引いた） */
static int32_t	offset[3];					/* 静止時の角速度（cyberpi_imu_t の軸） */
static int32_t	tiltSin = 0, tiltCos = ONE;
static int64_t	heading;					/* 1/100 度 × 10^6 */
static int32_t	lastRate;

/*  静止の判断に使う，標本の範囲と合計 */
static struct {
	int		n;
	int32_t	lo[6], hi[6], sum[3];
} win;

static void
update_stationary(const cyberpi_imu_t &v)
{
	bool	still = true;

	for (int i = 0; i < 6; i++) {
		int32_t	x = (i < 3) ? v.gyro[i] : v.acc[i - 3];

		win.lo[i] = (win.n == 0 || x < win.lo[i]) ? x : win.lo[i];
		win.hi[i] = (win.n == 0 || x > win.hi[i]) ? x : win.hi[i];
		if (i < 3) {
			win.sum[i] = (win.n == 0) ? x : win.sum[i] + x;
		}
		still = still && win.hi[i] - win.lo[i] < ((i < 3) ? GYRO_SPREAD : ACC_SPREAD);
	}
	if (!still) {
		stationary = false;
		win.n = 0;
		return;
	}
	if (++win.n < WINDOW) {
		return;
	}
	win.n = 0;
	for (int i = 0; i < 3; i++) {
		int32_t	mean = win.sum[i] / WINDOW;
		int32_t	d = mean - offset[i];

		still = still && mean < GYRO_OFFSET_MAX && mean > -GYRO_OFFSET_MAX
				&& (!ready || (d < GYRO_OFFSET_DIFF && d > -GYRO_OFFSET_DIFF));
	}
	stationary = still;
	for (int i = 0; still && i < 3; i++) {
		offset[i] = win.sum[i] / WINDOW;
	}
	ready = ready || still;
}

static vec_t
tilt(const vec_t &v)
{
	return {
		(v.x * tiltCos + v.z * tiltSin) / ONE,
		v.y,
		(-v.x * tiltSin + v.z * tiltCos) / ONE
	};
}

static void
update(const cyberpi_imu_t &v, uint32_t dt_us)
{
	int32_t	g[3];

	update_stationary(v);
	for (int i = 0; i < 3; i++) {
		g[i] = v.gyro[i] - offset[i];
	}
	/*  cyberpi_imu_t は x=右，y=前で，加速度は重力の向き。SPIKE は x=前，y=左で，加速度は上向き */
	gyro = tilt({ g[1], -g[0], g[2] });
	acc = tilt({ -v.acc[1], v.acc[0], -v.acc[2] });
	/*  方位角は時計回りが正 */
	heading -= static_cast<int64_t>(lastRate + gyro.z) * dt_us / 2;
	lastRate = gyro.z;
}

void
libcpp_imu_task(EXINF exinf)
{
	cyberpi_imu_t	v;
	uint64_t		last, time;
	uint8_t			id;

	(void) exinf;
	{
		Lock	lock(EBus::HUB);

		failed = !cyberpi_imu_init(&id);
	}
	last = now();
	while (!failed) {
		(void) dly_tsk(PERIOD_US);

		Lock	lock(EBus::HUB);

		if (check(cyberpi_imu_read(&v))) {
			time = now();
			update(v, static_cast<uint32_t>(time - last));
			last = time;
		}
	}
}

IMU::IMU(void)
{
	Lock	lock(EBus::HUB);

	if (!started) {
		started = true;
		failed = !boardOk || act_tsk(LIBCPP_IMU_TASK) < 0;
	}
}

void
IMU::getAcceleration(Acceleration &accel)
{
	vec_t	v;
	{
		Lock	lock(EBus::HUB);
		v = acc;
	}
	accel.x = static_cast<float>(v.x) * 9.80665f;
	accel.y = static_cast<float>(v.y) * 9.80665f;
	accel.z = static_cast<float>(v.z) * 9.80665f;
}

void
IMU::getAngularVelocity(AngularVelocity &ang)
{
	vec_t	v;
	{
		Lock	lock(EBus::HUB);
		v = gyro;
	}
	ang.x = static_cast<float>(v.x) * 0.01f;
	ang.y = static_cast<float>(v.y) * 0.01f;
	ang.z = static_cast<float>(v.z) * 0.01f;
}

bool
IMU::isReady() const
{
	Lock	lock(EBus::HUB);

	return ready;
}

bool
IMU::isStationary() const
{
	Lock	lock(EBus::HUB);

	return stationary;
}

void
IMU::setTilt(float angle)
{
	/*  1 周を 65536 とする位相に直す */
	int32_t	phase = static_cast<int32_t>(angle * (65536.0f / 360.0f));
	int32_t	s = audio_sin(static_cast<uint16_t>(phase)), c = audio_sin(static_cast<uint16_t>(phase + 16384));
	Lock	lock(EBus::HUB);

	tiltSin = s * ONE / 32767;
	tiltCos = c * ONE / 32767;
	heading = 0;
	lastRate = 0;
}

float
IMU::getHeading() const
{
	int32_t	mdeg;
	{
		Lock	lock(EBus::HUB);
		mdeg = static_cast<int32_t>(heading / 100000);
	}
	return static_cast<float>(mdeg) * 0.001f;
}

void
IMU::resetHeading()
{
	Lock	lock(EBus::HUB);

	heading = 0;
}

bool
IMU::hasError() const
{
	Lock	lock(EBus::HUB);

	return failed;
}
