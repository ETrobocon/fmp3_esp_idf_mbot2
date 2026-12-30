/*
 *  CyberPi + mBot2 の API 確認アプリ：タスクの定義
 */
#ifndef API_CHECK_H
#define API_CHECK_H

#define API_TASK_PRI		6
#define API_TASK_STACK		4096

#ifndef TOPPERS_MACRO_ONLY
extern void	api_task(EXINF exinf);
#endif /* TOPPERS_MACRO_ONLY */

#endif /* API_CHECK_H */
