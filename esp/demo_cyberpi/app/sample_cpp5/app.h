#ifndef SAMPLE_CPP5_APP_H
#define SAMPLE_CPP5_APP_H

#ifdef __cplusplus
extern "C" {
#endif

#include <kernel.h>

/* タスク優先度。C++ API の起動処理より後に動くように，6 以上にする */
#define MAIN_PRIORITY    6 /* メインタスク */
#define TRACER_PRIORITY  7 /* ライントレースタスク */

/* タスク周期の定義 */
#define LINE_TRACER_PERIOD  (20 * 1000) /* ライントレースタスク:20msec周期 */

#ifndef STACK_SIZE
#define STACK_SIZE      (4096)
#endif /* STACK_SIZE */

#ifndef TOPPERS_MACRO_ONLY

extern void main_task(EXINF exinf);
extern void tracer_task(EXINF exinf);

#endif /* TOPPERS_MACRO_ONLY */

#ifdef __cplusplus
}
#endif

#endif /* SAMPLE_CPP5_APP_H */
