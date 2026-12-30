/**
 * @file
 * \~english
 * @brief Frames and value encoding of the Neurons (mBuild) protocol.
 *
 * No floating point is used, because a task that uses the FPU needs a special attribute. A float is handled as an integer holding its IEEE 754 bit pattern.
 * This code touches neither registers nor the OS, so it can be unit-tested on a host (esp/console/test/test_mbot2_shield.c).
 * \~japanese
 * @brief Neurons（mBuild）プロトコルのフレームと値の符号化
 *
 * 浮動小数点は使わない（FPU を使うタスクには属性の指定が要るため）。float の値は IEEE754 のビット列のまま整数で扱う。
 * レジスタにも OS にも触れないので，ホストで単体テストできる（esp/console/test/test_mbot2_shield.c）。
 */
#ifndef NEURONS_H
#define NEURONS_H

#include <stdbool.h>
#include <stdint.h>

/**
 * \~english  @defgroup neurons Neurons protocol
 * \~japanese @defgroup neurons Neurons プロトコル
 * \~
 * @ingroup cyberpi_low
 * \~english
 * @code{.unparsed}
 * frame   = F0 <payload> <checksum> F7
 * payload = [device ID] [type] [subtype] [command] [arguments ...]
 * @endcode
 * The checksum is the lower 7 bits of the sum of all payload bytes. Values are split into 7-bit pieces, lowest first.
 * The source of the specification is docs/CyberPi_mBot2_Shield_protocol.md (in Japanese).
 * \~japanese
 * @code{.unparsed}
 * フレーム   = F0 <ペイロード> <チェックサム> F7
 * ペイロード = [デバイス ID] [type] [subtype] [コマンド] [引数 ...]
 * @endcode
 * チェックサムはペイロード全バイトの和の下位 7 ビット。値は 7 ビットずつ下位から並べる。
 * 仕様の出典は docs/CyberPi_mBot2_Shield_protocol.md。
 * \~
 * @{
 */

/** \~english  @brief First byte of a frame.
 *  \~japanese @brief フレームの先頭のバイト */
#define NEURONS_HEAD			0xF0U
/** \~english  @brief Last byte of a frame.
 *  \~japanese @brief フレームの終わりのバイト */
#define NEURONS_END				0xF7U
/** \~english  @brief Longest payload: the block command of the LED strip (4 + 1 + 1 + 127 bytes) fits.
 *  \~japanese @brief ペイロードの最大の長さ。最長は LED テープの一括設定（4 + 1 + 1 + 127 バイト） */
#define NEURONS_PAYLOAD_MAX		136
/** \~english  @brief Longest frame.
 *  \~japanese @brief フレームの最大の長さ */
#define NEURONS_FRAME_MAX		(NEURONS_PAYLOAD_MAX + 3)

/**
 * \~english
 * @brief Build a frame.
 *
 * @param[out] out     Buffer of #NEURONS_FRAME_MAX bytes.
 * @param[in] payload Payload.
 * @param[in] len     Length of the payload, 1 to #NEURONS_PAYLOAD_MAX.
 * @return Length of the frame, or 0 if @p len is out of range.
 * \~japanese
 * @brief フレームを組む
 *
 * @param[out] out     #NEURONS_FRAME_MAX バイトの領域
 * @param[in] payload ペイロード
 * @param[in] len     ペイロードの長さ（1〜 #NEURONS_PAYLOAD_MAX ）
 * @return フレームの長さ。@p len が範囲外なら 0
 * \~
 * @hwtested
 */
extern int		neurons_frame(uint8_t *out, const uint8_t *payload, int len);

/** \~english  @brief State of the parser that takes frames out of received bytes.
 *  \~japanese @brief 受信したバイト列からフレームを取り出すための状態 */
typedef struct {
	/** \~english  @brief Payload followed by the checksum.
	 *  \~japanese @brief ペイロードとチェックサム */
	uint8_t	buf[NEURONS_PAYLOAD_MAX + 1];
	/** \~english  @brief Number of bytes received. Negative while waiting for #NEURONS_HEAD.
	 *  \~japanese @brief 受け取ったバイト数。負: 先頭の #NEURONS_HEAD を待っている */
	int		len;
} neurons_parser_t;

/**
 * \~english
 * @brief Initialize the parser.
 *
 * @param[out] p State of the parser.
 * \~japanese
 * @brief 状態を初期化する
 *
 * @param[out] p 取り出しの状態
 * \~
 * @hwtested
 */
extern void		neurons_parser_init(neurons_parser_t *p);

/**
 * \~english
 * @brief Feed one received byte to the parser.
 *
 * @param[in,out] p State of the parser.
 * @param[in] c Received byte.
 * @return Positive: a frame is complete, the value is the length of the payload, and the payload is in `p->buf`. 0: in progress. -1: broken frame.
 * \~japanese
 * @brief 受信した 1 バイトを入れる
 *
 * @param[in,out] p 取り出しの状態
 * @param[in] c 受信したバイト
 * @return 正: フレームがそろった。値はペイロードの長さで，中身は `p->buf` にある。0: 途中。-1: 壊れたフレーム
 * \~
 * @hwtested
 */
extern int		neurons_parse(neurons_parser_t *p, uint8_t c);

/**
 * \~english
 * @brief Write a value as 7-bit pieces.
 *
 * @param[out] p     Where to write.
 * @param[in] value Value.
 * @param[in] n     Number of bytes to write.
 * @return Next position to write.
 * \~japanese
 * @brief 値を 7 ビットずつに分けて書く
 *
 * @param[out] p     書込み先
 * @param[in] value 値
 * @param[in] n     書くバイト数
 * @return 次の書込み位置
 * \~
 * @hwtested
 */
extern uint8_t	*neurons_put(uint8_t *p, uint32_t value, int n);

/**
 * \~english
 * @brief Read a value made of 7-bit pieces.
 *
 * @param[in] p Where to read.
 * @param[in] n Number of bytes to read.
 * @return Value.
 * \~japanese
 * @brief 7 ビットずつに分けた値を読む
 *
 * @param[in] p 読む位置
 * @param[in] n 読むバイト数
 * @return 値
 * \~
 * @hwtested
 */
extern uint32_t	neurons_get(const uint8_t *p, int n);

/**
 * \~english
 * @brief Convert an integer to the bit pattern of a single-precision float.
 *
 * Bits that do not fit in 24 bits are cut off.
 *
 * @param[in] v Integer.
 * @return IEEE 754 bit pattern.
 * \~japanese
 * @brief 整数を単精度浮動小数点数のビット列にする
 *
 * 24 ビットに入らない分は切り捨てる。
 *
 * @param[in] v 整数
 * @return IEEE754 のビット列
 * \~
 * @hwtested
 */
extern uint32_t	neurons_float_from_int(int32_t v);

/**
 * \~english
 * @brief Convert the bit pattern of a single-precision float to an integer multiplied by 1000.
 *
 * @param[in] bits IEEE 754 bit pattern.
 * @return Value x 1000, rounded. Values that do not fit in 32 bits become the largest magnitude.
 * \~japanese
 * @brief 単精度浮動小数点数のビット列を，1000 倍した整数にする
 *
 * @param[in] bits IEEE754 のビット列
 * @return 値の 1000 倍（四捨五入）。32 ビットに入らない値は，表せる最大の大きさにする
 * \~
 * @hwtested
 */
extern int32_t	neurons_float_to_milli(uint32_t bits);

/** @} */

#endif /* NEURONS_H */
