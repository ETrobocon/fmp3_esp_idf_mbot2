/*
 *  mBot2 Shield のモータ確認アプリ：タスクの定義
 */
#ifndef MBOT2_MOTOR_H
#define MBOT2_MOTOR_H

#define MOTOR_TASK_PRI		6
#define MOTOR_TASK_STACK	4096

#ifndef TOPPERS_MACRO_ONLY
extern void	motor_task(EXINF exinf);
#endif /* TOPPERS_MACRO_ONLY */

#endif /* MBOT2_MOTOR_H */
