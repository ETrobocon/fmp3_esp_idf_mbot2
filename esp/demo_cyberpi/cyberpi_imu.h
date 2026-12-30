/*
 *  CyberPi 内蔵のモーションセンサー（加速度 3 軸 + 角速度 3 軸，I2C 0x69）
 *
 *  設定・軸・角度の名前は純正ファームウェア（44.01.011）の解析結果に合わせ，向きは
 *  mBot2 に載せた実機で確かめた。画面を上にして，超音波センサーのある側を前として，
 *  x=右，y=前，z=上（右手系）。加速度は重力の向きを表すので，水平に置くと z が -1g になる。
 */
#ifndef CYBERPI_IMU_H
#define CYBERPI_IMU_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
	int32_t	acc[3];			/* x, y, z。1/1000 g。範囲は ±4g */
	int32_t	gyro[3];		/* x, y, z まわり（右ねじの向きが正）。1/100 度/秒。範囲は ±2000 度/秒 */
} cyberpi_imu_t;

/* 見つけて設定する。id には WHO_AM_I の値を入れる（読めなければ 0） */
extern bool	cyberpi_imu_init(uint8_t *id);
extern bool	cyberpi_imu_read(cyberpi_imu_t *v);
/*
 *  加速度から求めた傾き（1/10 度）。動かしている間は正しくない。
 *    roll   左側を上げると正（±180 度）    pitch  前を上げると正（±90 度）
 */
extern void	cyberpi_imu_tilt(const cyberpi_imu_t *v, int32_t *roll, int32_t *pitch);

#endif /* CYBERPI_IMU_H */
