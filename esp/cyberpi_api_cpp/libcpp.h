/**
 * @file
 * \~english
 * @brief Start-up of the C++ API.
 * \~japanese
 * @brief C++ API の起動処理
 */
#ifndef LIBCPP_LIBCPP_H
#define LIBCPP_LIBCPP_H

#ifdef __cplusplus
#include <cstddef>
extern "C" {
#endif

#include <stdbool.h>
#include <kernel.h>

/**
 * \~english  @defgroup cpp_start Start-up
 * \~japanese @defgroup cpp_start 起動処理
 * \~
 * @{
 */

/**
 * \~english
 * @brief Check that the start-up has finished.
 *
 * The start-up initializes CyberPi, stops the motors, finds the Shield and runs the constructors of the global objects.
 *
 * @retval true  Finished. The API can be used.
 * @retval false Not finished yet.
 * \~japanese
 * @brief 起動処理が終わったか調べる
 *
 * 起動処理では，CyberPi の初期化，モータの停止，Shield の検出，グローバルなオブジェクトのコンストラクタの実行を行う。
 *
 * @retval true  終わった。API を使ってよい。
 * @retval false まだ終わっていない。
 * \~
 * @hwtested
 */
extern bool	libcpp_is_ready(void);

/**
 * \~english
 * @brief Wait until the start-up has finished.
 *
 * Tasks on processor 1 with a priority value of 6 or more start after the start-up, so they do not need this. Call it first in any other task.
 * \~japanese
 * @brief 起動処理が終わるまで待つ
 *
 * プロセッサ 1 の，優先度の値が 6 以上のタスクは，起動処理の後に動き出すので要らない。それ以外のタスクでは最初に呼ぶ。
 */
#define libcpp_sync()	while (!libcpp_is_ready()) dly_tsk(100U * 1000U)

/** @} */

#ifdef __cplusplus
}
/*  t_stddef.h のマクロは C++ の標準ヘッダ（<type_traits> など）を壊すので戻す */
#undef alignof
#undef offsetof
#define offsetof(type, member)	__builtin_offsetof(type, member)
#endif

#endif /* LIBCPP_LIBCPP_H */
