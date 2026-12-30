/*
 *  スピーカー。説明は Speaker.h。
 *
 *  音は専用のタスクが 8ms 分ずつ作って送る。鳴らし終えても 0.2 秒は無音を送り続け，続けて鳴らす
 *  ときにアンプを切り直さないようにする。
 */
#include "Speaker.h"
#include "internal.h"
extern "C" {
#include "kernel_cfg.h"
}
#include "libcpp_cfg.h"

using namespace cyberpi_api;
using namespace cyberpi;

#define HZ_MIN			64
#define HZ_MAX			7000			/* 標本化周波数 16kHz の半分より少し下 */
#define IDLE_BLOCKS		25				/* 0.2 秒 */

static uint8_t	level = 127U * 50U * 50U / 10000U;		/* 振幅（0〜127） */
static uint32_t	step;									/* 1 標本で進む位相（0: 鳴らさない） */

void
Speaker::setVolume(uint8_t volume) const
{
	uint32_t	v = clamp<uint32_t>(volume, 0U, 100U);

	/*  聞こえ方が volume に比例するように，振幅は 2 乗にする（SPIKE の指数の式に近い） */
	__atomic_store_n(&level, static_cast<uint8_t>(127U * v * v / 10000U), __ATOMIC_RELAXED);
}

void
Speaker::playTone(uint16_t frequency, int32_t duration) const
{
	if (!boardOk) {
		return;
	}
	__atomic_store_n(&step, audio_step(static_cast<uint32_t>(clamp<int>(frequency, HZ_MIN, HZ_MAX)), CYBERPI_AUDIO_RATE),
						__ATOMIC_RELEASE);
	(void) wup_tsk(LIBCPP_SOUND_TASK);
	if (duration >= 0) {
		(void) dly_tsk(static_cast<RELTIM>(duration) * 1000U);
		stop();
	}
}

void
Speaker::stop() const
{
	__atomic_store_n(&step, 0U, __ATOMIC_RELEASE);
}

bool
Speaker::hasError() const
{
	return !boardOk;
}

void
libcpp_sound_task(EXINF exinf)
{
	int8_t		b[CYBERPI_AUDIO_BLOCK];
	uint32_t	phase = 0U, s;
	int			idle;
	bool		ok;

	(void) exinf;
	for (;;) {
		(void) slp_tsk();
		if (__atomic_load_n(&step, __ATOMIC_ACQUIRE) == 0U) {
			continue;			/* 鳴らしている間に来た起床要求の残り */
		}
		ok = cyberpi_spk_start();
		for (idle = 0; ok && idle < IDLE_BLOCKS; ) {
			int32_t	amp = __atomic_load_n(&level, __ATOMIC_RELAXED);

			s = __atomic_load_n(&step, __ATOMIC_ACQUIRE);
			idle = (s == 0U) ? idle + 1 : 0;
			for (int i = 0; i < CYBERPI_AUDIO_BLOCK; i++) {
				b[i] = (s == 0U) ? 0 : static_cast<int8_t>(audio_sin(static_cast<uint16_t>(phase >> 16)) * amp / 32767);
				phase += s;
			}
			ok = cyberpi_spk_write(b);
		}
		(void) check(ok);
		cyberpi_spk_stop();
	}
}
