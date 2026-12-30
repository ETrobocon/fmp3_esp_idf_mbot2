/*
 *  CyberPi + mBot2 の C++ API 確認アプリ：タスクの定義
 */
#ifndef CPP_CHECK_H
#define CPP_CHECK_H

/*  C++ API の起動処理より後に動くように，6 以上にする（libcpp_cfg.h） */
#define MAIN_PRIORITY		10
#define LOAD_PRIORITY		11
#define STACK_SIZE			4096

#ifndef TOPPERS_MACRO_ONLY
#ifdef __cplusplus
extern "C" {
#endif
extern void	main_task(EXINF exinf);
extern void	load_task(EXINF exinf);
#ifdef __cplusplus
}
#endif
#endif /* TOPPERS_MACRO_ONLY */

#endif /* CPP_CHECK_H */
