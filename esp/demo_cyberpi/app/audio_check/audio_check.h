/*
 *  CyberPi のスピーカー・マイク確認アプリ：タスクの定義
 */
#ifndef AUDIO_CHECK_H
#define AUDIO_CHECK_H

#define AUDIO_TASK_PRI		6
#define AUDIO_TASK_STACK	4096

#ifndef TOPPERS_MACRO_ONLY
extern void	audio_task(EXINF exinf);
#endif /* TOPPERS_MACRO_ONLY */

#endif /* AUDIO_CHECK_H */
