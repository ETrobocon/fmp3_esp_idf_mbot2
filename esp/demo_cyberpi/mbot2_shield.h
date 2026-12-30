/*
 *  mBot2 Shield（エンコーダモータと電池電圧）と，その先の超音波・Quad RGB センサーのドライバ
 *
 *  排他をしない。使うタスクは 1 つだけという約束である。
 *  motor は 1=EM1（左車輪），2=EM2（右車輪）。速度は rpm，角度は度。
 *  モータは左右で鏡写しに付いていて，EM1 は正で前進，EM2 は正で後進になる
 *  （実機で目視）。両輪の命令（mbot2_drive()）だけは左右とも前進が正で，右の符号は
 *  Shield が直す。どちらの場合も，読み出す角度と速度は前進で EM1 が増え，EM2 が減る。
 *
 *  mbot2_motor_speed() は時間を指定しない命令で，止めるまで回り続ける。CyberPi が
 *  止まっても Shield は回し続けるので，呼ぶ側が必ず mbot2_motor_stop() を呼ぶこと。
 */
#ifndef MBOT2_SHIELD_H
#define MBOT2_SHIELD_H

#include <stdbool.h>
#include <stdint.h>
#include "neurons.h"

#define MBOT2_EM1			1
#define MBOT2_EM2			2
#define MBOT2_SPEED_MAX		240			/* 純正ドライバが切り詰める範囲（rpm） */
#define MBOT2_DRIVE_MS_MAX	3600000U
#define MBOT2_ULTRASONIC_MAX_MM	3000
#define MBOT2_NUM_SERVO		4			/* S1〜S4 */
#define MBOT2_SERVO_MAX		180			/* 度 */
#define MBOT2_REPLY_MS		50U

typedef struct {
	int		bus;		/* 負: 見つかっていない */
	uint8_t	id;
} mbot2_dev_t;

/* 両方のバスに assign_id を送り，Shield（type 0x67，subtype 0x07）の応答を探す */
extern bool	mbot2_shield_probe(mbot2_dev_t *sh, uint32_t timeout_ms);

/* 同じ方法で超音波センサー（type 0x63，subtype 0x0F）を探す */
extern bool	mbot2_ultrasonic_probe(mbot2_dev_t *us, uint32_t timeout_ms);
/*
 *  超音波センサーを探し，再起動させてから使えるようにする。
 *  通信はできるのに，前に物があっても MBOT2_ULTRASONIC_MAX_MM を返し続ける状態に
 *  なることがあり（実機で 1 回。原因は未特定），この再起動で測定が戻った。
 */
extern bool	mbot2_ultrasonic_init(mbot2_dev_t *us, uint32_t timeout_ms);
/* 距離（mm）。測れないときは MBOT2_ULTRASONIC_MAX_MM が返る */
extern bool	mbot2_ultrasonic_mm(const mbot2_dev_t *us, int32_t *mm);

/*
 *  Quad RGB（ライントレース）センサー（type 0x63，subtype 0x20）。
 *  配列の添字は 0=R2，1=R1，2=L1，3=L2（純正ドライバの対応）。
 */
#define MBOT2_QUAD_CH			4

typedef struct {
	uint16_t	intensity[MBOT2_QUAD_CH];	/* 明るさ */
	uint8_t		white[MBOT2_QUAD_CH];		/* 1=白，0=黒（実機で目視） */
	uint8_t		color[MBOT2_QUAD_CH];		/* 色番号。mbot2_quad_color_name() */
	int32_t		offset;						/* 白地の黒線からの車体のずれ。左へずれると負，右へずれると正 */
} mbot2_quad_t;

extern bool	mbot2_quad_probe(mbot2_dev_t *q, uint32_t timeout_ms);
extern bool	mbot2_quad_read(const mbot2_dev_t *q, mbot2_quad_t *val);
/* rgb[添字][0=R，1=G，2=B] */
extern bool	mbot2_quad_rgb(const mbot2_dev_t *q, uint16_t rgb[MBOT2_QUAD_CH][3]);
/* 色番号の 3 文字の名前（純正ドライバの定数）。範囲外は "???" */
extern const char	*mbot2_quad_color_name(uint8_t color);

extern bool	mbot2_motor_speed(const mbot2_dev_t *sh, int motor, int rpm);
/* 両輪を同時に回す（前進が正）。ms が過ぎたら Shield が自分で止める（1〜3600000） */
extern bool	mbot2_drive(const mbot2_dev_t *sh, int left_rpm, int right_rpm, uint32_t ms);
extern bool	mbot2_motor_get_angle(const mbot2_dev_t *sh, int motor, int32_t *deg);
extern bool	mbot2_motor_get_speed(const mbot2_dev_t *sh, int motor, int32_t *milli_rpm);
extern bool	mbot2_battery_mv(const mbot2_dev_t *sh, int32_t *mv);
/*
 *  サーボ（port は 1=S1 … 4=S4）。角度は 0〜MBOT2_SERVO_MAX 度。
 *  指令した角度へサーボの全速で動き，release するまで力を入れ続ける。読み出せるのは最後に
 *  指令した角度で，実際の角度ではない。Shield の電源を入れてから指令していなければ 0 になる。
 */
extern bool	mbot2_servo_set(const mbot2_dev_t *sh, int port, int deg);
extern bool	mbot2_servo_release(const mbot2_dev_t *sh, int port);
extern bool	mbot2_servo_get(const mbot2_dev_t *sh, int port, int32_t *deg);
/* 両方のモータの出力を 0 にする。Shield が見つかっていなければ両方のバスの全デバイスへ送る */
extern void	mbot2_motor_stop(const mbot2_dev_t *sh);

#endif /* MBOT2_SHIELD_H */
