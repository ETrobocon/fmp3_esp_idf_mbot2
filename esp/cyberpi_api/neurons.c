/*
 *  Neurons（mBuild）プロトコルのフレームと値の符号化。説明は neurons.h。
 */
#include "neurons.h"

static uint8_t
checksum(const uint8_t *p, int len)
{
	uint32_t	sum = 0U;

	while (len-- > 0) {
		sum += *p++;
	}
	return (uint8_t) (sum & 0x7FU);
}

int
neurons_frame(uint8_t *out, const uint8_t *payload, int len)
{
	int		i;

	if (len <= 0 || len > NEURONS_PAYLOAD_MAX) {
		return 0;
	}
	out[0] = NEURONS_HEAD;
	for (i = 0; i < len; i++) {
		out[1 + i] = payload[i];
	}
	out[1 + len] = checksum(payload, len);
	out[2 + len] = NEURONS_END;
	return len + 3;
}

void
neurons_parser_init(neurons_parser_t *p)
{
	p->len = -1;
}

int
neurons_parse(neurons_parser_t *p, uint8_t c)
{
	int		n;

	if (c == NEURONS_HEAD) {
		p->len = 0;			/* 途中で切れたフレームは捨てて，新しい先頭に合わせる */
		return 0;
	}
	if (p->len < 0) {
		return 0;
	}
	if (c != NEURONS_END) {
		if (p->len >= (int) sizeof(p->buf)) {
			p->len = -1;
			return -1;
		}
		p->buf[p->len++] = c;
		return 0;
	}
	n = p->len - 1;
	p->len = -1;
	if (n <= 0 || p->buf[n] != checksum(p->buf, n)) {
		return -1;
	}
	return n;
}

uint8_t *
neurons_put(uint8_t *p, uint32_t value, int n)
{
	while (n-- > 0) {
		*p++ = (uint8_t) (value & 0x7FU);
		value >>= 7;
	}
	return p;
}

uint32_t
neurons_get(const uint8_t *p, int n)
{
	uint32_t	v = 0U;
	int			i;

	for (i = 0; i < n; i++) {
		v |= (uint32_t) (p[i] & 0x7FU) << (7 * i);
	}
	return v;
}

uint32_t
neurons_float_from_int(int32_t v)
{
	uint32_t	sign = 0U, m;
	int			e = 23;

	if (v == 0) {
		return 0U;
	}
	m = (uint32_t) v;
	if (v < 0) {
		sign = 1U << 31;
		m = 0U - m;
	}
	while (m >= (1U << 24)) {		/* 24 ビットに入らない分は切り捨てる */
		m >>= 1;
		e++;
	}
	while (m < (1U << 23)) {
		m <<= 1;
		e--;
	}
	return sign | ((uint32_t) (e + 127) << 23) | (m & 0x7FFFFFU);
}

int32_t
neurons_float_to_milli(uint32_t bits)
{
	int			e = (int) ((bits >> 23) & 0xFFU) - 127 - 23;
	uint64_t	m = (uint64_t) ((bits & 0x7FFFFFU) | 0x800000U) * 1000U;

	if ((bits & 0x7FFFFFFFU) == 0U || e < -40) {
		return 0;
	}
	if (e >= 0) {					/* 2^23 以上（と Inf・NaN）。下の飽和と同じ結果 */
		m = INT32_MAX;
	}
	else {
		m = (m + (1ULL << (-e - 1))) >> -e;
		if (m > (uint64_t) INT32_MAX) {
			m = INT32_MAX;
		}
	}
	return (bits >> 31) != 0U ? -(int32_t) m : (int32_t) m;
}
