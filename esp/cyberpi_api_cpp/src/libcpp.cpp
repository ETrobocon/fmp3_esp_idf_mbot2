/*
 *  C++ API の起動処理，排他，装置の検出。説明は libcpp.h と cyberpi.h。
 */
#include "internal.h"
extern "C" {
#include <t_syslog.h>
#include <sil.h>
#include "kernel_cfg.h"
}
#include "libcpp_cfg.h"

#define PROBE_MS		1000U

namespace cyberpi {

bool				boardOk, lcdOk;
static mbot2_dev_t	shield = { -1, 0U }, ultrasonic = { -1, 0U }, quad = { -1, 0U };
static uint32_t		errorCount;

Lock::Lock(EBus bus)
	: mMutex((bus == EBus::HUB) ? LIBCPP_MTX_HUB : LIBCPP_MTX_MBOT2)
{
	/*  同じタスクが重ねて確保すると E_OBJ になる。そのときは外側に任せる */
	mOwned = loc_mtx(mMutex) == E_OK;
}

Lock::~Lock()
{
	if (mOwned) {
		(void) unl_mtx(mMutex);
	}
}

static const mbot2_dev_t *
find(mbot2_dev_t *dev, bool (*probe)(mbot2_dev_t *, uint32_t))
{
	Lock	lock(EBus::MBOT2);

	if (dev->bus < 0) {
		(void) probe(dev, PROBE_MS);
	}
	return dev;
}

const mbot2_dev_t *
getShield()
{
	return find(&shield, mbot2_shield_probe);
}

const mbot2_dev_t *
getUltrasonic()
{
	return find(&ultrasonic, mbot2_ultrasonic_init);
}

const mbot2_dev_t *
getQuad()
{
	return find(&quad, mbot2_quad_probe);
}

bool
check(bool ok)
{
	if (!ok) {
		__atomic_fetch_add(&errorCount, 1U, __ATOMIC_RELAXED);
	}
	return ok;
}

uint32_t
getErrorCount()
{
	return __atomic_load_n(&errorCount, __ATOMIC_RELAXED);
}

/*
 *  get_tim() は使わない。この移植では 2 つのプロセッサの時刻が 1us ほどずれることがあり，
 *  カーネルがそれを 32 ビットの一周と見なして，システム時刻を 2^32us（約 72 分）進めてしまう。
 *  ここでは差を符号付きで見て，戻った分は無視する。差が 31 ビットに収まるように，
 *  libcpp_clock_handler() が 10 分ごとに呼ぶ。
 */
uint64_t
now()
{
	static HRTCNT	last;
	static uint64_t	total;
	uint64_t		result;
	SIL_PRE_LOC;

	SIL_LOC_SPN();
	int32_t	advance = static_cast<int32_t>(fch_hrt() - last);

	if (advance > 0) {
		last += static_cast<HRTCNT>(advance);
		total += static_cast<uint64_t>(advance);
	}
	result = total;
	SIL_UNL_SPN();
	return result;
}

} /* namespace cyberpi */

using namespace cyberpi;

void
libcpp_clock_handler(EXINF exinf)
{
	(void) exinf;
	(void) now();
}

/*
 *  cyberpi_audio.c は音の始めと終わりに cyberpi_amp() を呼ぶ。I2C をほかのタスクと取り合わない
 *  ように，そこだけ排他する（CMakeLists.txt が cyberpi_audio.c の cyberpi_amp をこれに付け替える）。
 */
extern "C" bool
libcpp_cyberpi_amp(bool on)
{
	Lock	lock(EBus::HUB);

	return cyberpi_amp(on);
}

/*
 *  グローバルなオブジェクトのコンストラクタの表（esp32_xip_m5.ld）。このツールチェーンは .ctors に
 *  出し，.ctors は後ろから呼ぶ決まりである（m5/compat/cxx_runtime.cpp と同じ）。
 */
typedef void (*ctor_t)(void);
extern "C" {
extern ctor_t	__init_array_start[], __init_array_end[], __ctors_start[], __ctors_end[];
}

/*  リンカスクリプトは表の先頭の記号を揃えていないので，表の手前の端数を飛ばす */
static ctor_t *
aligned(ctor_t *p)
{
	return reinterpret_cast<ctor_t *>((reinterpret_cast<uintptr_t>(p) + sizeof(ctor_t) - 1U) & ~(sizeof(ctor_t) - 1U));
}

static volatile bool	ready;

bool
libcpp_is_ready(void)
{
	return __atomic_load_n(&ready, __ATOMIC_ACQUIRE);
}

void
libcpp_init_task(EXINF exinf)
{
	(void) exinf;
	/*  前の指令で回っているかもしれないので，まず止める */
	mbot2_uart_init();
	mbot2_motor_stop(&shield);

	cyberpi_port_init();
	boardOk = cyberpi_board_init();
	lcdOk = boardOk && cyberpi_lcd_init();
	cyberpi_light_init();
	if (!boardOk || !lcdOk) {
		syslog(LOG_ERROR, "libcpp: CyberPi board %d, LCD %d", boardOk, lcdOk);
	}
	if (getShield()->bus < 0) {
		syslog(LOG_ERROR, "libcpp: mBot2 Shield not found");
	}

	for (ctor_t *p = aligned(__init_array_start); p < __init_array_end; p++) {
		(*p)();
	}
	for (ctor_t *p = __ctors_end, *start = aligned(__ctors_start); p > start; ) {
		(*--p)();
	}
	__atomic_store_n(&ready, true, __ATOMIC_RELEASE);
}

/*  起動処理が待っている間も，優先度の低いタスクを動かさない */
void
libcpp_sync_task(EXINF exinf)
{
	(void) exinf;
	while (!libcpp_is_ready()) {
	}
}
