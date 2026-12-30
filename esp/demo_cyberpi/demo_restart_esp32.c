/*
 *  CyberPi デモ（無印 ESP32）：自動再起動とウォッチドッグ。説明は demo_restart_esp32.h。
 *
 *  値は ESP-IDF v5.5.4 から写した（IDF のヘッダ群を FMP3 の翻訳単位へ持ち込まないため）:
 *    components/soc/esp32/register/soc/rtc_cntl_reg.h（WDTCONFIG0 +0x8C ほか，STORE6 +0xB8）
 *    components/soc/esp32/include/soc/reset_reasons.h（0x01 / 0x09 / 0x0D / 0x10）
 *    components/soc/esp32/include/soc/clk_tree_defs.h（RC_SLOW 約 150 kHz）
 *    components/esp_rom/esp32/ld/esp32.rom.ld（rtc_get_reset_reason = 0x400081d4）
 *  S3 とはレジスタの番地・リセット長のビット位置・ROM の番地が違う。期限の値を
 *  半分にして書く補正（S3 の rwdt_ll.h）も無印 ESP32 には無い。
 */
#include <kernel.h>
#include <sil.h>
#include <stdbool.h>
#include "demo_restart_esp32.h"

#define RTC_CNTL_BASE			0x3FF48000U
#define RTC_CNTL_WDTCONFIG0		(RTC_CNTL_BASE + 0x8CU)
#define RTC_CNTL_WDTCONFIG1		(RTC_CNTL_BASE + 0x90U)
#define RTC_CNTL_WDTFEED		(RTC_CNTL_BASE + 0xA0U)
#define RTC_CNTL_WDTWPROTECT	(RTC_CNTL_BASE + 0xA4U)
#define RTC_CNTL_STORE6			(RTC_CNTL_BASE + 0xB8U)
#define RWDT_WKEY				0x50D83AA1U

#define RWDT_EN					(1U << 31)
#define RWDT_STG0_S				28
/*
 *  3 = デジタルコアのリセット。4（RTC ごとのリセット）にはしない: STORE6 の印が
 *  消えるうえ，ストラップピンが読み直される。CyberPi は LCD の CS が GPIO12
 *  （H だとフラッシュ電源が 1.8V になるストラップ）に在る。
 */
#define RWDT_STG_RESET_SYSTEM	3U
#define RWDT_CPU_RESET_LEN_S	14
#define RWDT_SYS_RESET_LEN_S	11
#define RWDT_FEED				(1U << 31)
#define RC_SLOW_HZ				150000U

#define EXIT_WDT_TIMEOUT_MS		500U

#define DEMO_RESTART_MAGIC		0x44454D4FU	/* "DEMO" */
#define ROM_RTC_GET_RESET_REASON	((int (*)(int)) 0x400081d4U)

void
demo_wdt_start(uint32_t timeout_ms)
{
	uint32_t	ticks = (uint32_t) (((uint64_t) timeout_ms * RC_SLOW_HZ) / 1000U);

	sil_wrw_mem((void *) RTC_CNTL_WDTWPROTECT, RWDT_WKEY);
	sil_wrw_mem((void *) RTC_CNTL_WDTCONFIG0, 0U);
	sil_wrw_mem((void *) RTC_CNTL_WDTCONFIG1, ticks);
	sil_wrw_mem((void *) RTC_CNTL_WDTFEED, RWDT_FEED);
	sil_wrw_mem((void *) RTC_CNTL_WDTCONFIG0,
				RWDT_EN
				| (RWDT_STG_RESET_SYSTEM << RWDT_STG0_S)
				| (7U << RWDT_SYS_RESET_LEN_S)
				| (7U << RWDT_CPU_RESET_LEN_S));
	sil_wrw_mem((void *) RTC_CNTL_WDTWPROTECT, 0U);
}

void
demo_wdt_feed(void)
{
	sil_wrw_mem((void *) RTC_CNTL_WDTWPROTECT, RWDT_WKEY);
	sil_wrw_mem((void *) RTC_CNTL_WDTFEED, RWDT_FEED);
	sil_wrw_mem((void *) RTC_CNTL_WDTWPROTECT, 0U);
}

const char *
demo_reset_reason_str(void)
{
	static const char	*s;
	static char			other[] = "Start: reset 0x??";
	const char			*hex = "0123456789abcdef";
	int					reason;
	uint32_t			hint;

	if (s != NULL) {
		return s;
	}
	reason = ROM_RTC_GET_RESET_REASON(0);
	hint = sil_rew_mem((void *) RTC_CNTL_STORE6);
	sil_wrw_mem((void *) RTC_CNTL_STORE6, 0U);

	if (reason == 0x01) {
		s = "Start: power-on";
	}
	else if (hint == DEMO_RESTART_MAGIC) {
		s = "Restart: kernel exit";
	}
	else if (reason == 0x09 || reason == 0x0D || reason == 0x10) {
		s = "Restart: watchdog";
	}
	else {
		other[sizeof(other) - 3U] = hex[(reason >> 4) & 0xF];
		other[sizeof(other) - 2U] = hex[reason & 0xF];
		s = other;
	}
	return s;
}

/*
 *  終了フック（target 層の weak を置き換える）
 *
 *  ext_ker() のあと各コアの target_exit() から呼ばれる。コア 0（PRID が 0xABAB でない方）
 *  だけが印を書いて RWDT の期限を縮める。LCD には触らない（表示タスクの I2C 転送の
 *  途中かもしれない。起動時に cyberpi_i2c_init() がバスを解放する）。
 */
void
software_term_hook(void)
{
	uint32_t	prid;

	__asm__ volatile("rsr.prid %0" : "=r"(prid));
	if ((prid & 0xFFFFU) != 0xABABU) {
		sil_wrw_mem((void *) RTC_CNTL_STORE6, DEMO_RESTART_MAGIC);
		demo_wdt_start(EXIT_WDT_TIMEOUT_MS);
	}
	for (;;) {
		/* RWDT のリセットを待つ */
	}
}
