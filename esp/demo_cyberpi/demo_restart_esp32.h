/*
 *  CyberPi デモ（無印 ESP32）：自動再起動とウォッチドッグ
 *
 *  Cardputer 版（esp/demo_cardputer/demo_restart_s3.h）と同じ方式:
 *    - RTC_CNTL の RWDT を表示タスクが周期的に餌付けし，途絶えたらシステムリセット。
 *    - sample1 の `Q`／`Z` でカーネルが終了したら，終了フックが RWDT の期限を縮めて待つ。
 *    - 終了フックは RTC_CNTL_STORE6（システムリセットで消えない）に印を書き，
 *      次の起動で demo_reset_reason_str() が理由を読み分ける。
 */
#ifndef DEMO_RESTART_ESP32_H
#define DEMO_RESTART_ESP32_H

#include <stdint.h>

#define DEMO_WDT_TIMEOUT_MS		5000U

extern void			demo_wdt_start(uint32_t timeout_ms);
extern void			demo_wdt_feed(void);
/* 21 文字以内。1 回目の呼出しで印を消す */
extern const char	*demo_reset_reason_str(void);

#endif /* DEMO_RESTART_ESP32_H */
