/*
 *  Neurons（mBuild）プロトコルのフレームと値の符号化
 *
 *    F0 <ペイロード> <チェックサム> F7
 *    ペイロード = [デバイス ID] [type] [subtype] [コマンド] [引数 ...]
 *  チェックサムはペイロード全バイトの和の下位 7 ビット。値は 7 ビットずつ下位から並べる。
 *  仕様の出典はリポジトリ直下の CyberPi_mBot2_Shield_protocol.md。
 *
 *  浮動小数点は使わない（FPU を使うタスクには属性の指定が要るため）。float の値は
 *  IEEE754 のビット列のまま整数で扱う。レジスタにも OS にも触れないので，
 *  ホストで単体テストできる（esp/console/test/test_mbot2_shield.c）。
 */
#ifndef NEURONS_H
#define NEURONS_H

#include <stdbool.h>
#include <stdint.h>

#define NEURONS_HEAD			0xF0U
#define NEURONS_END				0xF7U
#define NEURONS_PAYLOAD_MAX		48
#define NEURONS_FRAME_MAX		(NEURONS_PAYLOAD_MAX + 3)

/* フレームを out（NEURONS_FRAME_MAX バイト）に組み，その長さを返す */
extern int		neurons_frame(uint8_t *out, const uint8_t *payload, int len);

typedef struct {
	uint8_t	buf[NEURONS_PAYLOAD_MAX + 1];	/* ペイロード＋チェックサム */
	int		len;							/* 負: 先頭の F0 を待っている */
} neurons_parser_t;

extern void		neurons_parser_init(neurons_parser_t *p);
/* 1 バイト入れる。戻り値: >0 ペイロード長（p->buf に入っている） 0 途中 -1 壊れたフレーム */
extern int		neurons_parse(neurons_parser_t *p, uint8_t c);

/* 値を 7 ビットずつ n バイトに分けて書き，次の書込み位置を返す */
extern uint8_t	*neurons_put(uint8_t *p, uint32_t value, int n);
extern uint32_t	neurons_get(const uint8_t *p, int n);

/* 整数 ⇔ IEEE754 単精度のビット列。読む側は 1000 倍した整数で返す */
extern uint32_t	neurons_float_from_int(int32_t v);
extern int32_t	neurons_float_to_milli(uint32_t bits);

#endif /* NEURONS_H */
