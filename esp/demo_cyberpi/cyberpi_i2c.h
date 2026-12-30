/*
 *  ソフトウェア I2C マスタ（8 ビットレジスタの読み書き。cyberpi_port.h の上）
 */
#ifndef CYBERPI_I2C_H
#define CYBERPI_I2C_H

#include <stdbool.h>
#include <stdint.h>

#define CYBERPI_I2C_TRIES	3		/* 1 回の呼出しで試す回数 */

extern void	cyberpi_i2c_init(void);		/* SDA を握ったままの相手が居れば放させる */
/* false: 送り直しても ACK が無い，または SCL が L のまま戻らない */
extern bool	cyberpi_i2c_write(uint8_t addr, uint8_t reg, uint8_t val);
extern bool	cyberpi_i2c_read(uint8_t addr, uint8_t reg, uint8_t *val);
/* 続けて len バイト読む。番地が自動で進む相手だけに使う（AW9523B は進まない） */
extern bool	cyberpi_i2c_read_n(uint8_t addr, uint8_t reg, uint8_t *buf, int len);

#endif /* CYBERPI_I2C_H */
