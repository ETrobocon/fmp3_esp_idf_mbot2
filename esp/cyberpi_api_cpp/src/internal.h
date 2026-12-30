/*
 *  C++ API の実装だけで使う宣言
 */
#ifndef LIBCPP_INTERNAL_H
#define LIBCPP_INTERNAL_H

#include "cyberpi.h"

namespace cyberpi {

/*  起動処理で初期化できたか */
extern bool	boardOk;		/* I/O エキスパンダ（ボタン・LED・アンプ） */
extern bool	lcdOk;

/*  読めたか・送れたか（ok）をそのまま返し，失敗なら数える */
bool	check(bool ok);

/*  起動してからの時間（us）。逆行も桁あふれもしない */
uint64_t	now();

template <typename T>
inline T
clamp(T v, T lo, T hi)
{
	return (v < lo) ? lo : (v > hi) ? hi : v;
}

} /* namespace cyberpi */

#endif /* LIBCPP_INTERNAL_H */
