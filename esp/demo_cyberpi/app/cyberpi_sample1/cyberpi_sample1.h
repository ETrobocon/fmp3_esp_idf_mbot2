/*
 *  CyberPi sample1 デモ：表示タスクの定義
 */
#ifndef CYBERPI_SAMPLE1_H
#define CYBERPI_SAMPLE1_H

#define DEMO_TASK_PRI		6		/* main(5) より低く，HIGH(9) より高い（Cardputer 版と同じ） */
#define DEMO_TASK_STACK		4096
#define DEMO_PERIOD_MS		30U

#ifndef TOPPERS_MACRO_ONLY
extern void	demo_task(EXINF exinf);
#endif /* TOPPERS_MACRO_ONLY */

#endif /* CYBERPI_SAMPLE1_H */
