/*
 *  C++ の実行時に要るもの：new と delete，純粋仮想関数の呼出し
 *
 *  -fno-exceptions なので，メモリが足りないときは例外を投げられない。モータを止め，ログを出して
 *  カーネルを終わらせる。new と delete はタスクからだけ使える。
 */
#include <cstdint>
#include <new>
#include "internal.h"
extern "C" {
#include <t_syslog.h>
#include "kernel_cfg.h"
}

#ifndef LIBCPP_HEAP_SIZE
#define LIBCPP_HEAP_SIZE	32768U
#endif

/*  空きの一覧は番地の順に並べ，解放したときに前後とつなぐ */
typedef struct block {
	size_t			size;		/* このヘッダを含むバイト数 */
	struct block	*next;
} block_t;

#define UNIT	sizeof(block_t)		/* 8 バイト。返す番地もこの倍数になる */

static uint64_t	heap[LIBCPP_HEAP_SIZE / sizeof(uint64_t)];
static block_t	head;				/* 大きさ 0 の番兵 */
static bool		initialized;

static void *
allocate(size_t size)
{
	void	*p = nullptr;

	if (size > sizeof(heap) - UNIT) {
		return nullptr;
	}
	size = ((size + UNIT - 1U) / UNIT + 1U) * UNIT;
	(void) loc_mtx(LIBCPP_MTX_HEAP);
	if (!initialized) {
		head.next = reinterpret_cast<block_t *>(heap);
		head.next->size = sizeof(heap) & ~(UNIT - 1U);
		head.next->next = nullptr;
		initialized = true;
	}
	for (block_t *prev = &head, *b = head.next; b != nullptr; prev = b, b = b->next) {
		if (b->size < size) {
			continue;
		}
		if (b->size == size) {
			prev->next = b->next;
		}
		else {
			b->size -= size;
			b = reinterpret_cast<block_t *>(reinterpret_cast<char *>(b) + b->size);
			b->size = size;
		}
		p = b + 1;
		break;
	}
	(void) unl_mtx(LIBCPP_MTX_HEAP);
	return p;
}

static void
release(void *p)
{
	if (p == nullptr) {
		return;
	}
	block_t	*b = static_cast<block_t *>(p) - 1, *prev = &head;

	(void) loc_mtx(LIBCPP_MTX_HEAP);
	while (prev->next != nullptr && prev->next < b) {
		prev = prev->next;
	}
	b->next = prev->next;
	prev->next = b;
	if (b->next != nullptr && reinterpret_cast<char *>(b) + b->size == reinterpret_cast<char *>(b->next)) {
		b->size += b->next->size;
		b->next = b->next->next;
	}
	if (prev != &head && reinterpret_cast<char *>(prev) + prev->size == reinterpret_cast<char *>(b)) {
		prev->size += b->size;
		prev->next = b->next;
	}
	(void) unl_mtx(LIBCPP_MTX_HEAP);
}

[[noreturn]] static void
fatal(const char *msg, uint_t val)
{
	mbot2_motor_stop(cyberpi::getShield());
	syslog(LOG_EMERG, "libcpp: %s (%u)", msg, val);
	(void) ext_ker();
	for (;;) {
	}
}

static void *
allocate_or_die(size_t size)
{
	void	*p = allocate(size);

	if (p == nullptr) {
		fatal("operator new: out of memory", (uint_t) size);
	}
	return p;
}

void *operator new(size_t size) { return allocate_or_die(size); }
void *operator new[](size_t size) { return allocate_or_die(size); }
void *operator new(size_t size, const std::nothrow_t &) noexcept { return allocate(size); }
void *operator new[](size_t size, const std::nothrow_t &) noexcept { return allocate(size); }
void operator delete(void *p) noexcept { release(p); }
void operator delete[](void *p) noexcept { release(p); }
void operator delete(void *p, size_t) noexcept { release(p); }
void operator delete[](void *p, size_t) noexcept { release(p); }
void operator delete(void *p, const std::nothrow_t &) noexcept { release(p); }
void operator delete[](void *p, const std::nothrow_t &) noexcept { release(p); }

extern "C" void
__cxa_pure_virtual(void)
{
	fatal("pure virtual function called", 0U);
}
