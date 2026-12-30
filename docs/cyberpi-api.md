# CyberPi + mBot2 の C 言語 API

CyberPi 本体と、mBot2 Shield・超音波センサー・Quad RGB センサーを C 言語から使うための API です。
ソースは `esp/cyberpi_api/` にあり、`cyberpi_api.h` を 1 つ読み込めば全部使えます。引数の範囲と戻り値は各ヘッダの説明が正本です。ヘッダからは、[英語と日本語の説明書を作れます](#関数の説明書を作るdoxygen)。
通信の中身は [CyberPi_mBot2_Shield_protocol.md](CyberPi_mBot2_Shield_protocol.md) にあります。
この上に、LEGO SPIKE の API に似せた [C++ API](cyberpi-cpp-api.md) もあります。

## 使い方

```c
#include "cyberpi_api.h"

/* 前に物が来るまで、30rpm で進む */
void
run_until_near(void)
{
	mbot2_dev_t	sh = { -1, 0U }, us = { -1, 0U };
	int32_t		mm;

	mbot2_uart_init();
	mbot2_motor_stop(&sh);						/* 前の指令で回っているかもしれない */
	if (!mbot2_shield_probe(&sh, 1000U) || !mbot2_ultrasonic_init(&us, 1000U)) {
		return;
	}
	while (mbot2_ultrasonic_mm(&us, &mm) && mm > 200) {
		(void) mbot2_drive(&sh, 30, 30, 300U);	/* 送り直しが途切れれば、300ms で Shield が止める */
		mbot2_uart_wait_ms(50U);
	}
	mbot2_motor_stop(&sh);
}
```

本体の機能は、`cyberpi_port_init()` → `cyberpi_board_init()` → `cyberpi_lcd_init()` の順に初期化します。
そのほかに、`cyberpi_light_init()` と `cyberpi_imu_init()` があります。

### 決まり

- **1 つのタスクから呼びます。** 排他はしません。タスクのスタックは 4096 バイトで確認しています。
- **戻り値は `bool` です。** 送る命令の `true` は「引数が範囲内で、送った」ことだけを表します。装置が受け付けたかは分かりません。読む命令の `true` は、正しい長さの応答が 50ms 以内に届いたことを表します。
- **範囲外の引数は切り詰めません。** 何も送らずに `false` を返します。
- **浮動小数点は使いません。** 小数のある値は、1000 倍などの整数で受け渡しします（`milli_rpm`、`mv` など）。
- **時間を指定しない回転の命令は、止めるまで続きます。** `mbot2_motor_speed()`、`mbot2_motor_power()`、`mbot2_dc_power()` などです。CyberPi をリセットしても Shield は回し続けるので、起動時と終了時に停止を送ってください。できれば、時間を指定できる `mbot2_drive()` を使います。

## 関数の説明書を作る（doxygen）

各ヘッダには doxygen 形式のコメントが英語と日本語の両方で入っていて、言語ごとに HTML の説明書を作れます。doxygen が必要です（macOS なら `brew install doxygen`。1.18.0 で確認）。

```
bash scripts/gen_cyberpi_api_docs.sh        # 英語と日本語の両方
bash scripts/gen_cyberpi_api_docs.sh ja     # 日本語だけ（en なら英語だけ）
```

`build/cyberpi_api_docs/en/index.html` と `build/cyberpi_api_docs/ja/index.html` ができます（C++ API の説明書も一緒に作ります）。トップページから、もう一方の言語へ移れます。

ヘッダを変えるときの決まりです。

- 1 つのコメントの中に、`\~english` に続けて英語、`\~japanese` に続けて日本語を書きます。両方に共通の部分は `\~` の後に書きます。
- 説明、引数、戻り値のどれかが片方の言語でも欠けると、スクリプトが失敗します。
- 確かめた範囲は、`@hwtested`（実機で確認）、`@hwlimited 確かめた内容`（実機で一部だけ）、`@untested`（解析だけ）で書きます。後の 2 つは、一覧のページにも載ります。
- 日本語の文で `#マクロ名` や `関数名()` をリンクにするには、前後の全角文字との間に半角の空白を入れます。
- 設定とトップページは `esp/cyberpi_api/doxygen/` にあります。

## 関数の一覧と、確かめた範囲

🟢 は実機で動作か応答を確かめたもの、✅ は公式ファームウェアの解析だけのものです。✅ は命令の番号と引数の型は確かですが、**実際の動きは確かめていません**。
確認は 2026-12-28〜30 に、同じ 1 台で行いました。2026-12-30 の走行の命令は、車輪を浮かせ、読み出した車輪の角度で確かめたものです。

### CyberPi 本体（🟢）

| ヘッダ | 関数 |
|---|---|
| `cyberpi_board.h` | `cyberpi_buttons`、`cyberpi_led`、`cyberpi_amp`、`cyberpi_board_check` |
| `cyberpi_lcd.h` | `cyberpi_lcd_fill`、`cyberpi_lcd_image`、`cyberpi_lcd_text` |
| `cyberpi_imu.h` | `cyberpi_imu_read`（加速度・角速度）、`cyberpi_imu_tilt`（傾き）、`cyberpi_yaw_zero`・`cyberpi_yaw_update`・`cyberpi_yaw_ddeg`（向き） |
| `cyberpi_light.h` | `cyberpi_light_read` |
| `cyberpi_audio.h` | `cyberpi_spk_start`・`write`・`stop`、`cyberpi_mic_start`・`read`・`flush`・`stop` |
| `audio_dsp.h` | `audio_sin`・`audio_step`（音の生成）、`audio_rms`・`audio_peak`・`audio_tone_level`（分析） |

### 車輪とモータ（`mbot2_shield.h`）

| 関数 | 命令 | 確認 |
|---|---|---|
| `mbot2_shield_probe` | `assign_id` | 🟢 |
| `mbot2_drive`、`mbot2_drive_ramp` | 0x05 | 🟢 |
| `mbot2_forward` | 0x01 | 🟢 加速・減速の時間は、走行時間に含まれる |
| `mbot2_backward`、`mbot2_turn_left`、`mbot2_turn_right` | 0x02〜0x04 | 🟢 |
| `mbot2_straight`、`mbot2_turn` | 0x06、0x07 | 🟢 `mbot2_turn` は正で時計回り |
| `mbot2_drive_stop`、`mbot2_motor_stop` | 0x09、0x12 | 🟢 `mbot2_drive_stop` は、減速時間を 500ms にしてもほぼすぐ止まった |
| `mbot2_motor_speed` | 0x13 | 🟢 |
| `mbot2_motor_power`、`mbot2_motor_power_both` | 0x11、0x12 | 🟢（±30% まで） |
| `mbot2_motor_turn` | 0x14 | 🟢 今の位置からの角度 |
| `mbot2_motor_release`、`mbot2_motor_reset_angle` | 0x15、0x17 | 🟢（解放は、回転中のモータが止まったことだけ） |
| `mbot2_motor_lock`、`mbot2_motor_lock_power` | 0x16、0x18 | ✅ |
| `mbot2_motor_get_angle`、`mbot2_motor_get_speed` | 0x1A、0x1B | 🟢 |
| `mbot2_motor_get_power` | 0x1C | 🟢 |
| `mbot2_dc_stop`、`mbot2_dc_power`、`mbot2_dc_power_both`、`mbot2_dc_power_add` | 0x41〜0x44 | ✅ |
| `mbot2_dc_get_power` | 0x48 | 🟢（停止中の応答だけ） |

### サーボ、多機能ポート、LED テープ（`mbot2_shield.h`）

| 関数 | 命令 | 確認 |
|---|---|---|
| `mbot2_servo_set`、`mbot2_servo_get` | 0x51、0x5A | 🟢（動かしたのは S3・S4） |
| `mbot2_servo_release` | 0x55 | 🟢（S3・S4） |
| `mbot2_servo_get_all` | 0x5B | 🟢 |
| `mbot2_servo_set_all`、`mbot2_servo_add`、`mbot2_servo_add_all` | 0x52〜0x54 | 🟢（動かしたのは S3・S4） |
| `mbot2_servo_pulse` | 0x56 | ✅ 幅の単位が不明 |
| `mbot2_port_read`、`mbot2_port_analog` | 0x32、0x33 | 🟢（何もつながない S1・S2 の応答だけ） |
| `mbot2_port_write`、`mbot2_port_pwm` | 0x31、0x34 | ✅ |
| `mbot2_strip_set`、`mbot2_strip_off`、`mbot2_strip_set_color`、`mbot2_strip_add_color`、`mbot2_strip_mode`、`mbot2_strip_brightness`、`mbot2_strip_add_brightness`、`mbot2_strip_move` | 0x61〜0x69、0x6B、0x6C、0x6E | ✅ |
| `mbot2_strip_get_brightness` | 0x6D | 🟢（LED テープをつながないときの応答だけ） |
| `mbot2_strip_block` | 0x6A | ✅ データの形式が不明なので、渡した値をそのまま送る |

### 電源と基板（`mbot2_shield.h`）

| 関数 | 命令 | 確認 |
|---|---|---|
| `mbot2_battery_mv` | 0x71 | 🟢 |
| `mbot2_usb_state`、`mbot2_switch_state`、`mbot2_charge_state` | 0x73、0x75、0x77 | 🟢（どれも 1 の場合だけ） |
| `mbot2_battery_level`、`mbot2_power_state`、`mbot2_power_state_new` | 0x79、0x7B、0x0F | 🟢（応答だけ。値の意味は未確認） |
| `mbot2_board_type` | 0x0E | 🟢（この実機では 1） |
| `mbot2_ext_battery_mv`、`mbot2_ext_battery_level` | 0x7D、0x7F | 🟢（応答だけ。この実機では 50 と 0） |
| `mbot2_power_report`、`mbot2_power_decode` | 0x72〜0x7E の偶数 | 🟢 周期的に届いたのは電池電圧・電源状態・外部電池電圧だけ。USB・スイッチ・充電・残量は届かないので、問い合わせて読む |

### センサー（`mbot2_sensor.h`）

| 関数 | 命令 | 確認 |
|---|---|---|
| `mbot2_ultrasonic_probe`、`mbot2_ultrasonic_init`、`mbot2_ultrasonic_mm` | 0x01 | 🟢 |
| `mbot2_ultrasonic_led_get` | 0x03 | 🟢 |
| `mbot2_ultrasonic_led_set`、`mbot2_ultrasonic_led_add` | 0x02、0x04 | 🟢（読み出した値が変わったことだけ） |
| `mbot2_ultrasonic_report`、`mbot2_ultrasonic_decode` | 0x7F | 🟢（一定周期だけ） |
| `mbot2_quad_probe`、`mbot2_quad_read`、`mbot2_quad_intensity`、`mbot2_quad_white`、`mbot2_quad_offset`、`mbot2_quad_color`、`mbot2_quad_rgb` | 0x03〜0x08 | 🟢 |
| `mbot2_quad_evm`、`mbot2_quad_reflect` | 0x09、0x0A | 🟢（応答だけ。値の意味は不明） |
| `mbot2_quad_calibrate` | 0x02 | 🟢 **判定の基準を書き換える。白い紙の上で呼ぶ** |
| `mbot2_quad_study` | 0x01 | ✅ **判定の基準を書き換えるとみられる** |
| `mbot2_quad_light_color`、`mbot2_quad_rgb_color` | 0x10、0x11 | ✅ 値の意味は不明 |
| `mbot2_quad_report`、`mbot2_quad_decode` | 0x7B〜0x7F | 🟢（一定周期だけ） |

### 装置に共通（`mbot2_dev.h`）

| 関数 | 汎用命令 | 確認 |
|---|---|---|
| `mbot2_dev_scan`、`mbot2_dev_probe` | 0x10 | 🟢 |
| `mbot2_dev_reset`、`mbot2_dev_version` | 0x11、0x12 | 🟢 |
| `mbot2_dev_test` | 0x14 | 🟢（応答したのは Shield だけ。センサー 2 台は応答なし） |
| `mbot2_dev_ack`、`mbot2_dev_led`、`mbot2_dev_handshake` | 0x61 の 0x01〜0x03 | ✅ |
| `mbot2_dev_receive` | 自動送信とエラー通知（0x15）の受信 | 🟢（超音波の距離とエラー通知） |
| `mbot2_dev_send`、`mbot2_dev_query` | 任意の装置・命令 | — |

**通信速度の変更（0x13）は用意していません。** 値の意味が分からず、送ると通信できなくなる恐れがあるためです。
公式ファームウェアの辞書に無い装置（自作の mBuild 装置など）は、`mbot2_dev_probe()`・`mbot2_dev_send()`・`mbot2_dev_query()` で使えます。

## 確認アプリ

preset `seam-lx6-cyberpi-api`（`esp/demo_cyberpi/app/api_check/`）は、USB シリアル（115200bps）から API を 1 つずつ呼ぶアプリです。
API は `esp/cyberpi_api/`、これを使うアプリは `esp/demo_cyberpi/app/` に分けてあります。自分のアプリを作るときのひな形にもなります。ソースの一覧は `CMakeLists.txt` の `api_check` の節にあります。

```
cmake --preset seam-lx6-cyberpi-api && cmake --build --preset seam-lx6-cyberpi-api
```

書込みの手順は [status.md](status.md) の CyberPi の節と同じです。

- 起動すると、停止を送ってから、装置の検出と値の読出しだけを行います。何も動かしません。
- `help` で命令の一覧が出ます。例：`forward 30 1000 0 0`、`servo_set 4 120`、`quad`、`tone 1000 300 40`。
- `ok` は API が `true` を返したこと、`NG` は `false` を返したことを表します。
- `(HOLD)` の付いた命令は、1 秒後に自動で停止を送ります。
- **車輪が回る命令は、車体を浮かせるか、広い床で試してください。サーボは動ける範囲を制限していません。**

## テスト

`bash esp/console/test/run_host_tests.sh` に、次の確認が含まれます。

- 解析メモの表にある Shield の 67 命令、超音波の 5 命令、Quad RGB の 17 命令すべてについて、送るバイト列か応答の読み方
- 範囲外の引数と、見つかっていない装置に対して、何も送らないこと
- 実機で記録した応答の読み方（記録のあるもの）
