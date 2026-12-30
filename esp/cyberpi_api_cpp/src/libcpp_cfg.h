/*
 *  CyberPi + mBot2 の C++ API が使うタスク（libcpp.cfg）の定義
 */
#ifndef LIBCPP_CFG_H
#define LIBCPP_CFG_H

/*
 *  起動処理は優先度 4，それが終わるまでプロセッサ 1 を塞ぐタスクは優先度 5。
 *  アプリケーションのタスクは 6 以上（値が大きいほど低い）にする。
 */
#define LIBCPP_INIT_PRI		4
#define LIBCPP_SYNC_PRI		5
#define LIBCPP_SOUND_PRI	3
#define LIBCPP_IMU_PRI		5
#define LIBCPP_INIT_STACK	4096
#define LIBCPP_STACK		2048
#define LIBCPP_CLOCK_US		600000000U	/* 10 分 */

#ifndef TOPPERS_MACRO_ONLY
#ifdef __cplusplus
extern "C" {
#endif
extern void	libcpp_init_task(EXINF exinf);
extern void	libcpp_sync_task(EXINF exinf);
extern void	libcpp_sound_task(EXINF exinf);
extern void	libcpp_imu_task(EXINF exinf);
extern void	libcpp_clock_handler(EXINF exinf);
#ifdef __cplusplus
}
#endif
#endif /* TOPPERS_MACRO_ONLY */

#endif /* LIBCPP_CFG_H */
