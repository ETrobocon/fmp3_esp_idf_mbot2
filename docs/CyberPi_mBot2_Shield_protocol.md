# CyberPi ⇔ mBot2 Shield 通信プロトコル 解析メモ

公式ファームウェア（CyberOS）のフラッシュダンプを静的に解析して分かったことと、その内容を fmp3_esp_idf
（TOPPERS/FMP3）から実機に送って確かめた結果のまとめです。実機での確認は 2026-12-28 に、CyberPi・mBot2 Shield・
超音波センサー・Quad RGB センサー・ロボットアーム（サーボ 2 個）各 1 台で行いました。公式ファームウェア自身の通信はキャプチャしていません。

| 印 | 意味 |
|---|---|
| 🟢 実機 | 実機に送受信して確かめたもの |
| ✅ 確定 | ファームウェアのコード・定数から直接読み取ったもの（実機では未確認） |
| 🔶 推定 | 状況証拠から推定したもの。実機での確認が必要 |
| ❓ 不明 | 現時点で手がかりがないもの |

- 解析対象：mBot2 の CyberPi から吸い出した 8MB のフラッシュダンプ（0x100000 番地の公式 CyberOS、ESP-IDF v3.3 + MicroPython 1.11 前後）
- 主な出典：ファームに組み込まれた MicroPython モジュールのバイトコード
  - `mbot2.py`（ユーザー向け API）
  - `mbuild_modules/starter_shield.py`（Shield ドライバ）
  - `neurons_protocol/neurons_engine.py`（送受信処理）
  - `neurons_protocol/neurons_protocol_parse.py`（フレームの定数と通信路の割り当て）
  - `neurons_protocol/neurons_data_conversion.py`（値のエンコード）
  - `neurons_protocol/neurons_dicts.py`（コマンド辞書）
  - `driver/mbuild_ope.py`（UART の初期化）
  - `mbuild_modules/quad_color_sensor.py`（Quad RGB センサーのドライバ）
- 補助の出典：Makeblock が公開している [neuron-engine](https://github.com/Makeblock-official/neuron-engine)（MIT ライセンス）。CyberPi より前の世代の、ホスト側の JavaScript 実装です。使った箇所には「neuron-engine」と書きました
- 実機確認に使ったコード：fmp3_esp_idf の `esp/cyberpi_api/` と `esp/demo_cyberpi/app/`（preset `seam-lx6-cyberpi-motor`）
- C 言語から使う場合：[cyberpi-api.md](cyberpi-api.md)

---

## 1. 概要

- ✅ mBot2 Shield は、CyberPi から見ると **mBuild（社内名 Neurons）デバイスの一種**として扱われています。
  - 内部名：`m_starter_shield`
  - type：`0x67`、subtype：`0x07`
- ✅ 超音波センサーなどの mBuild モジュールと同じ **Neurons プロトコル**で通信します。
- ✅ Python 側でペイロード（中身）を組み立て、C で書かれた通信層（`communication_o.send_with_protocol()`）がフレームに包んで UART に送ります。

```
mbot2.EM_set_speed(50, "EM1")
  └ starter_shield.encoder_motor_set_speed(1, 50)
      └ neurons_request('m_starter_shield', 'encoder_motor_set_speed', (1, 50), device_index)
          └ common_neurons_command_request()   … ペイロードを組み立てる（Python）
              └ communication_o.send_with_protocol(phy, NEURONS_PROTOCOL_GROUP_ID, payload)  … フレーム化して送信（C）
```

fmp3_esp_idf では、同じことを C の 4 つの層で行います。

| 層 | ファイル（`esp/cyberpi_api/`） | 役割 |
|---|---|---|
| 装置 | `mbot2_shield.{h,c}`、`mbot2_sensor.{h,c}` | Shield のコマンド、センサーのコマンド |
| 装置に共通 | `mbot2_dev.{h,c}` | 装置の検出、送信と問い合わせ、汎用コマンド、自動送信の受信 |
| プロトコル | `neurons.{h,c}` | フレームの組み立てと解析、値の符号化（ハードウェアに触らない） |
| UART | `mbot2_uart.{h,c}` | UART1・UART2 の初期化と、ポーリングでの送受信 |

```
mbot2_motor_speed(&shield, MBOT2_EM1, 50)
  └ mbot2_dev_send()                              … 装置の番号・type・subtype・コマンドを付ける
      └ neurons_float_from_int() / neurons_put()  … 引数を符号化する
      └ neurons_frame()                           … F0・チェックサム・F7 を付ける
      └ mbot2_uart_write()                        … UART2 に送る
```

---

## 2. 物理層

| 項目 | 内容 | 確度 |
|---|---|---|
| 方式 | UART、8N1 | 🟢 |
| 系統数 | 2 系統。`PHY_UART1_ID`、`PHY_UART2_ID` を両方立ち上げ、どちらにも Neurons プロトコルを割り当てている | ✅ `driver/mbuild_ope.py` |
| チャンネル番号 | UART1 = 2、UART2 = 3（`DEFULLT_CHANNEL = 2`） | ✅ `neurons_process.py` |
| どちらが Shield 用か | **UART2**。Shield の先に mBuild モジュールが数珠つなぎになり、すべて同じ UART2 に居る。UART1 からは応答がなかった | 🟢 |
| ボーレート | **921600bps**（9600〜1000000bps の 11 通りを試し、応答したのは 921600bps だけ。C 層の初期化に見える 115200bps は既定値で、通信には使われていない） | 🟢 |
| GPIO ピン（UART2） | **TX = GPIO15、RX = GPIO21**（CyberPi から見た向き） | 🟢 |
| GPIO ピン（UART1） | TX = GPIO23、RX = GPIO22（C 層の UART 初期化の引数）。相手がなく、速度も含めて実機では未確認 | ✅ |
| 信号レベル | ESP32 なので 3.3V | 🔶 |
| Shield 側の MCU | GD32F403 | ✅ 公式仕様 |

### センサーまでの経路

超音波センサーと Quad RGB センサーは、Shield の mBuild ポートに数珠つなぎにします。

```
CyberPi (ESP32) ── UART2 ── Shield (GD32F403) ── mBuild ポート ── センサー 1 ── センサー 2
  TX = GPIO15                 ID 1                                   ID 2          ID 3
  RX = GPIO21
```

- 🟢 Shield と 2 つのセンサーは、どれも UART2（921600bps）で応答します。
- 🔶 センサーの通信は、**Shield の GD32F403 が中継している**と見られます。`assign_id` を 1 回一斉送信すると、CyberPi に近い順に番号が付きます（§6）。全装置が 1 本の線に並んでつながっているだけなら、同じ命令を同時に受け取るので、つないだ順に番号を付けられません。各装置が自分の番号を決めて次の装置へ渡していると考えると、結果に合います。その場合、2 台目のセンサーの通信は 1 台目のセンサーも通ります。
- 🟢 送る側は中継を意識する必要がありません。宛先の `device_id` を付けて UART2 に送ると、応答はセンサー自身の ID・type・subtype で返ります（例：超音波センサーは `[id] 63 0F 01 …`）。Shield の ID や type は付きません。

中継は応答からの推定で、Shield の回路図や基板の配線では確かめていません。確かめるには、基板の配線を追うか、Shield の CyberPi 側と mBuild 側の信号をロジックアナライザーで同時に測ります。中継していれば、mBuild 側の信号が遅れて出るか、内容が変わるはずです。

---

## 3. フレーム構造

```
+------+----------------------------------------------+----------+------+
| 0xF0 | ペイロード（§4）                             | checksum | 0xF7 |
+------+----------------------------------------------+----------+------+
```

| 部分 | 内容 | 確度 |
|---|---|---|
| 先頭 | `0xF0`（`NEURONS_PROTOCOL_HEAD = 240`） | 🟢 |
| 終端 | `0xF7`（`NEURONS_PROTOCOL_END = 247`） | 🟢 |
| ペイロード | デバイス ID 以外は、どのバイトも最上位ビットが 0（7 ビット単位で詰めるため、0xF0 や 0xF7 が途中に現れない） | ✅ |
| チェックサム | ペイロードの全バイトの合計 `& 0x7F`（デバイス ID も含む） | 🟢 |

> デバイス ID のバイトだけは 7 ビットに詰められず、生の値がそのまま入ります。
> 全デバイス宛ての一斉送信では `0xFF` になります（§6）。

---

## 4. ペイロード

### 4.1 リクエスト（CyberPi → デバイス）

`common_neurons_command_request()` が組み立てます。✅

```
[device_id] [type] [subtype] [command_id] [引数 1] [引数 2] ...
   1byte     1byte   1byte      1byte       型に応じた長さ（§5）
```

- `device_id`：ID の割り当て（§6）で決まった値の下位 8 ビット
- `type` と `subtype`：Shield の場合は `0x67`、`0x07`。辞書で subtype が `None` の種類は subtype のバイトを省きます。
- `command_id`：コマンドの番号（§8）
- 引数：辞書に書かれた型の順に、§5 の方式でエンコードします。

どの UART に送るかは `copo` という 1 バイトの値で選びます。✅
- `copo = (channel << 4) | port`
- 送信時は `copo >> 4` を PHY 番号として使います。
- `copo == 0` のときは、Neurons に登録されているすべての PHY に同じフレームを送ります（一斉送信）。
- デバイスごとの `copo` は、ID の割り当てに応答が返ってきた通信路から決まり、`device_id` の上位 8 ビットに保存されます。

### 4.2 汎用コマンド

`general_command_request()` が組み立てます。✅

```
[device_id] [type] ([subtype]) [引数 ...]
```

- `command_id` のバイトはありません。
- subtype のバイトは、辞書で subtype が定義されているもの（type 0x61 の 3 種）だけに付きます。

一覧は §7 にあります。

### 4.3 レスポンス（デバイス → CyberPi）

`common_neurons_command_response()` が解釈します。✅

```
type が 0x20 より大きく 0x61 より小さい場合（subtype なし）:
  [device_id] [type] [command_id] [戻り値 ...]

それ以外（Shield の 0x67 はこちら）:
  [device_id] [type] [subtype] [command_id] [戻り値 ...]
```

- 戻り値は §8 の「応答」列の型の順にデコードします。
- `get_*` 系のコマンドは `neurons_blocking_read()` で送られ、最大 200ms（`BLOCKING_READ_MAT_TIME_MS`）応答を待ちます。応答がなければ、辞書に定義された既定値（Shield の場合はすべて 0）を返します。
- 受信したフレームを汎用コマンドとして扱うか、通常のコマンドとして扱うかは、`type` のバイトで分けます。`type & 0x10 == 0x10` か `type & 0x12 == 0x12` なら汎用コマンドの応答として処理します。✅

> C 層は、受信したフレームの外枠を外したうえで、独自の内部ヘッダを付けて Python 側に渡しています。
> 内部ヘッダは `[channel] [flag] ...` で、flag が 1 ならデータは 5 バイト目から、0 なら 4 バイト目から始まります。
> この部分はワイヤ上の形式ではありません。

---

## 5. 値のエンコード

すべての値は **7 ビットずつに分け、下位から順に並べます**。✅（`neurons_data_conversion.py`）

| 型 | バイト数 | 値の範囲 | エンコード方法 |
|---|---|---|---|
| `BYTE` | 1 | 0〜127 | `v & 0x7F` |
| `byte` | 2 | -128〜127（int8） | 8 ビット値を 7 ビット × 2 に分ける |
| `SHORT` | 2 | 0〜16383（符号なし 14 ビット） | 14 ビット値を 7 ビット × 2 に分ける |
| `short` | 3 | -32768〜32767（int16） | 16 ビット値を 7 ビット × 3 に分ける |
| `long` | 5 | int32 | 32 ビット値を 7 ビット × 5 に分ける |
| `float` | 5 | IEEE754 単精度 | ビット列を 32 ビット整数とみなし、7 ビット × 5 に分ける |
| `STR1` | 1 + n | 長さ 0〜127 | `BYTE` の長さに続けて、生のバイト列（ASCII） |
| `STR2` | 2 + n | 長さ 0〜16383 | `SHORT` の長さに続けて、生のバイト列 |
| `STR3`（応答のみ） | 2 + 2n | | `SHORT` の長さに続けて、1 文字ずつ `SHORT`（UTF-8 として連結） |

一般形は次のとおりです。

```
out[i] = (value >> (7 * i)) & 0x7F     (i = 0 .. バイト数 - 1)
```

### 実装例（fmp3_esp_idf）

`esp/cyberpi_api/neurons.c` からの抜粋です。ペイロードの長さは 136 バイト（`NEURONS_PAYLOAD_MAX`）までです。

```c
#include "neurons.h"

static uint8_t
checksum(const uint8_t *p, int len)
{
	uint32_t	sum = 0U;

	while (len-- > 0) {
		sum += *p++;
	}
	return (uint8_t) (sum & 0x7FU);
}

/* フレームを out（NEURONS_FRAME_MAX バイト）に組み，その長さを返す */
int
neurons_frame(uint8_t *out, const uint8_t *payload, int len)
{
	int		i;

	if (len <= 0 || len > NEURONS_PAYLOAD_MAX) {
		return 0;
	}
	out[0] = NEURONS_HEAD;
	for (i = 0; i < len; i++) {
		out[1 + i] = payload[i];
	}
	out[1 + len] = checksum(payload, len);
	out[2 + len] = NEURONS_END;
	return len + 3;
}

/* 値を 7 ビットずつ n バイトに分けて書き，次の書込み位置を返す */
uint8_t *
neurons_put(uint8_t *p, uint32_t value, int n)
{
	while (n-- > 0) {
		*p++ = (uint8_t) (value & 0x7FU);
		value >>= 7;
	}
	return p;
}

uint32_t
neurons_get(const uint8_t *p, int n)
{
	uint32_t	v = 0U;
	int			i;

	for (i = 0; i < n; i++) {
		v |= (uint32_t) (p[i] & 0x7FU) << (7 * i);
	}
	return v;
}
```

型ごとの使い方は次のとおりです。浮動小数点演算を使わないように、`float` は整数との変換関数で扱います。

| 型 | 書く | 読む |
|---|---|---|
| `BYTE` | `*p++ = v & 0x7FU` | `d[0]` |
| `byte` | `neurons_put(p, (uint8_t) v, 2)` | `(int8_t) (uint8_t) neurons_get(d, 2)` |
| `SHORT` | `neurons_put(p, v, 2)` | `neurons_get(d, 2)` |
| `short` | `neurons_put(p, (uint16_t) v, 3)` | `(int16_t) (uint16_t) neurons_get(d, 3)` |
| `long` | `neurons_put(p, (uint32_t) v, 5)` | `(int32_t) neurons_get(d, 5)` |
| `float` | `neurons_put(p, neurons_float_from_int(v), 5)` | `neurons_float_to_milli(neurons_get(d, 5))`（1000 倍した整数） |

文字列型（`STR1`〜`STR3`）は使っていないので、実装していません。

`encoder_motor_set_speed(1, 50.0)` を組み立てて送る例です（`mbot2_motor_speed()` と同じ内容）。

```c
#include "mbot2_uart.h"
#include "neurons.h"

void
send_em1_speed_50(void)
{
	uint8_t	payload[16], frame[NEURONS_FRAME_MAX], *p = payload;

	*p++ = 0x01U;								/* device_id */
	*p++ = 0x67U;								/* type */
	*p++ = 0x07U;								/* subtype */
	*p++ = 0x13U;								/* encoder_motor_set_speed */
	*p++ = 1U;									/* EM1 */
	p = neurons_put(p, neurons_float_from_int(50), 5);	/* 50rpm */
	mbot2_uart_write(1, frame, neurons_frame(frame, payload, (int) (p - payload)));	/* 1 = UART2 */
}
```

受信側は、1 バイトずつ `neurons_parse()` に渡します。正しいフレームがそろうと、ペイロードの長さを返します。

---

## 6. デバイス ID の割り当てとハートビート

✅（`neurons_engine.py`）

1. CyberPi は定期的に、全デバイス宛てに `assign_id` を一斉送信します。
   - ペイロード：`FF 10 00`（device_id = 0xFF、type = 0x10、引数 BYTE = 0）
   - 送信間隔：起動直後の 20 回は 0.1 秒ごと、それ以降は 0.5 秒ごと（`POLLING_TIME_FOR_ASSIGNMENT_ID`）
2. 各デバイスは `assign_id` の応答を返します。
   - 応答のペイロード：`[device_id] 10 [type: BYTE] [subtype: BYTE]`
3. CyberPi は応答から「オンラインのデバイス一覧」を作ります。
   - 種類ごとに `device_id = (copo << 8) | 応答の device_id` を記録します。
   - type が 0x20 より大きく 0x61 より小さい種類は、subtype なしとして扱います。
4. `assign_id` を送るたびに、各デバイスの未応答回数を 1 増やします。3 回続けて応答しなかったデバイスは一覧から外され、そのデバイスの読み取り結果のキャッシュも消されます（`activation_block_update()`）。
5. API の `device_index`（1 始まり）は、この一覧の何番目のデバイスかを表します。

実機で `assign_id` を UART2 に送ると、つながっている装置がすべて応答しました。🟢

| 装置 | device_id | type / subtype | `assign_id` の応答 |
|---|---|---|---|
| mBot2 Shield | 1 | `0x67` / `0x07` | `F0 01 10 67 07 7F F7` |
| 超音波センサー | 2 | `0x63` / `0x0F` | `F0 02 10 63 0F 04 F7` |
| Quad RGB センサー | 3 | `0x63` / `0x20` | `F0 03 10 63 20 16 F7` |

- 🟢 `device_id` は CyberPi に近い順の 1 始まりです。Shield が 1 で、その先のセンサーが 2、3 になります。Quad RGB センサーを Shield の mBuild ポートに直接つなぎ、その先に超音波センサーをつないだ状態では、Quad RGB センサーが 2（`F0 02 10 63 20 15 F7`）、超音波センサーが 3（`F0 03 10 63 0F 05 F7`）でした。
- 🟢 センサーの番号は、つなぐ順で変わります。上の表は配線をつなぎ直す前の記録で、番号が逆です。そのため、fmp3_esp_idf のドライバは番号を決め打ちせず、type と subtype で探します（`mbot2_shield_probe()`、`mbot2_ultrasonic_probe()`、`mbot2_quad_probe()`）。
- 🟢 最初に 1 回 ID を割り当てれば、その後 `assign_id` を定期的に送らなくても、コマンドと問い合わせは動きます。接続が外れたことの検出（上の 4）は、fmp3_esp_idf では行っていません。

---

## 7. 汎用コマンド（全デバイス共通）

✅（`general_command_request_dict` / `general_command_response_dict`）

| 名前 | type | subtype | リクエストの引数 | 応答 |
|---|---|---|---|---|
| `assign_id` | `0x10` | — | BYTE | BYTE BYTE |
| `reset_block` | `0x11` | — | — | — |
| `query_version` | `0x12` | — | — | BYTE BYTE SHORT |
| `set_baud_rate` | `0x13` | — | BYTE | — |
| `test_traffic` | `0x14` | — | BYTE BYTE BYTE BYTE BYTE | BYTE BYTE BYTE BYTE BYTE |
| `universal_response` | `0x15` | — | BYTE | BYTE |
| `set_command_response` | `0x61` | `0x01` | BYTE | — |
| `set_block_rgb_led` | `0x61` | `0x02` | byte byte byte | — |
| `handshake` | `0x61` | `0x03` | — | — |

- 🟢 **`test_traffic`（0x14）**：Shield に `01 02 03 04 05` を送ると、`06 07 08 09 0A` が返りました。どれも 5 大きい値です。超音波センサーと Quad RGB センサーは応答しませんでした。
- 🟢 **続けて検出するときの注意**：`assign_id` には、数珠つなぎの装置がすべて返事をします。1 台見つけたところでやめると、残りの返事が受信側にたまります。再起動した装置を探し直すときは、**先に受信を捨ててください**。古い返事を「見つかった」と読むと、装置に ID が付かないまま終わります。超音波センサーで実際に起き、以後の問い合わせに応答しませんでした。

実機で分かったことです。🟢

- `query_version` の応答は、Shield が `1B 01 06 00 01 00`、超音波と Quad RGB センサーが `1B 01 02 00` でした（先頭の device_id と type を除く）。Shield の応答は、辞書の型（BYTE BYTE SHORT）より長くなっています。
- `reset_block` を超音波センサーに送ると、センサーは `FF 14 01 02 03 04 05`（全体宛ての `test_traffic`）を送りました。
- `universal_response` はエラーの通知にも使われるようです。値の意味は状況からの推定です（🔶）。

| 応答 | 受け取った状況 |
|---|---|
| `[id] 15 12` | Shield 宛ての type・subtype を付けたモータ停止を、`device_id` = `FF` で一斉送信したときの、センサーからの応答（自分宛てではない種類？） |
| `[id] 15 13` | 引数の要るコマンドを引数なしで送ったとき（引数の誤り？） |
| `[id] 15 0F` | 他の装置の `test_traffic` を受けたとき（正常？） |

neuron-engine では、この値を `0x0F` = 正常、`0x10` = 処理中（busy）、`0x11` = 種類（type）の誤り、`0x12` = チェックサムの誤り、としています。`0x0F` は上の推定と合いますが、`0x12` は合いません。世代が違うので、mBuild の装置で同じ意味かどうかは未確認です（🔶）。`0x13` は載っていません。

---

## 8. mBot2 Shield コマンド一覧（type 0x67 / subtype 0x07）

✅（`common_neurons_command_request_dict` / `common_neurons_command_response_dict` のキー 26375 = 0x6707）

- 引数の名前は `starter_shield.py` の関数の引数名、`[min..max]` はドライバが送信前に切り詰める範囲（`num_range_scale`）です。
- 単位は次のとおりです。`speed`、エンコーダモータの `angle`、0x05 の `run_time` は実機で確かめました（🟢）。残りは引数名と `mbot2.py` での使われ方からの推定です（🔶）。
  - `speed`：rpm
  - `power`：%
  - `run_time`、`accel_time`、`decel_time`：ms
  - `angle`、`wheel_angle`：度
- `motor_index`、`servo_index`、`strip_index`、`port`：1 始まり。0 は「すべて」（§9 のポート表を参照）。`servo_index` は 3 = S3、4 = S4 を実機で確かめました（🟢）。0 は送っていません。

| ID | コマンド | リクエストの引数 | 応答 |
|---|---|---|---|
| `0x01` | `car_spd_mode_forward` | speed:float [-240..240]<br>run_time:long [0..3600000]<br>accel_time:SHORT [0..10000]<br>decel_time:SHORT [0..10000] | — |
| `0x02` | `car_spd_mode_backward` | speed:float [-240..240]<br>run_time:long [0..3600000]<br>accel_time:SHORT [0..10000]<br>decel_time:SHORT [0..10000] | — |
| `0x03` | `car_spd_mode_turn_left` | speed:float [-240..240]<br>run_time:long [0..3600000]<br>accel_time:SHORT [0..10000]<br>decel_time:SHORT [0..10000] | — |
| `0x04` | `car_spd_mode_turn_right` | speed:float [-240..240]<br>run_time:long [0..3600000]<br>accel_time:SHORT [0..10000]<br>decel_time:SHORT [0..10000] | — |
| `0x05` | `car_spd_mode_apiece` | left_speed:float [-240..240]<br>right_speed:float [-240..240]<br>run_time:long [0..3600000]<br>accel_time:SHORT [0..10000]<br>decel_time:SHORT [0..10000] | — |
| `0x06` | `car_pos_mode_straight` | wheel_angle:long [-10000..10000]<br>run_time:long [0..3600000]<br>accel_time:SHORT [0..10000]<br>decel_time:SHORT [0..10000] | — |
| `0x07` | `car_pos_mode_wheel_clockwise` | wheel_angle:long [-10000..10000]<br>run_time:long [0..3600000]<br>accel_time:SHORT [0..10000]<br>decel_time:SHORT [0..10000] | — |
| `0x09` | `car_stop` | decel_time:SHORT [0..10000] | — |
| `0x0E` | `get_expansion_board_type` | — | BYTE |
| `0x0F` | `get_new_board_power_all_state` | — | BYTE BYTE BYTE BYTE BYTE |
| `0x11` | `encoder_motor_set_power` | motor_index:BYTE [0..127]<br>power:float [-100..100] | — |
| `0x12` | `encoder_motor_set_power_both` | power_1:float [-100..100]<br>power_2:float [-100..100] | — |
| `0x13` | `encoder_motor_set_speed` | motor_index:BYTE [0..127]<br>speed:float [-240..240] | — |
| `0x14` | `encoder_motor_set_angle` | port:BYTE [0..2]<br>angle:long [-10000..10000]<br>run_time:long [0..3600000]<br>accel_time:SHORT [0..10000]<br>decel_time:SHORT [0..10000] | — |
| `0x15` | `encoder_motor_release` | motor_index:BYTE [0..127] | — |
| `0x16` | `encoder_motor_lock` | motor_index:BYTE [0..127]<br>lock_state:BYTE [0..1] | — |
| `0x17` | `encoder_motor_reset_position` | motor_index:BYTE [0..127] | — |
| `0x18` | `encoder_motor_lock_power` | motor_index:BYTE [0..127]<br>lock_power:BYTE [0..127] | — |
| `0x1A` | `encoder_motor_get_positon` | motor_index:BYTE | BYTE long |
| `0x1B` | `encoder_motor_get_speed` | motor_index:BYTE | BYTE float |
| `0x1C` | `encoder_motor_get_power` | motor_index:BYTE | BYTE float |
| `0x31` | `multifunction_digital_write` | port:BYTE [0..127]<br>value:BYTE [0..1] | — |
| `0x32` | `multifunction_digital_read` | port:BYTE | BYTE BYTE |
| `0x33` | `multifunction_analog_read` | port:BYTE | BYTE float |
| `0x34` | `multifunction_pwm_set` | port:BYTE [0..127]<br>duty:BYTE [0..100]<br>frequency:SHORT [0..2000] | — |
| `0x41` | `dc_motor_stop` | motor_index:BYTE [0..127] | — |
| `0x42` | `dc_motor_set_power` | motor_index:BYTE [0..127]<br>power:float [-100..100] | — |
| `0x43` | `dc_motor_set_power_both` | power_1:float [-100..100]<br>power_2:float [-100..100] | — |
| `0x44` | `dc_motor_change_power` | motor_index:BYTE [0..127]<br>power:float [-200..200] | — |
| `0x48` | `dc_motor_get_power` | motor_index:BYTE | BYTE float |
| `0x51` | `servo_set_angle` | servo_index:BYTE [0..127]<br>angle:SHORT [0..180] | — |
| `0x52` | `servo_set_angle_all` | angle_1:SHORT [0..180]<br>angle_2:SHORT [0..180]<br>angle_3:SHORT [0..180]<br>angle_4:SHORT [0..180] | — |
| `0x53` | `servo_change_angle` | servo_index:BYTE [0..127]<br>angle:short [-180..180] | — |
| `0x54` | `servo_change_angle_all` | angle_1:short [-180..180]<br>angle_2:short [-180..180]<br>angle_3:short [-180..180]<br>angle_4:short [-180..180] | — |
| `0x55` | `servo_release` | servo_index:BYTE [0..127] | — |
| `0x56` | `servo_set_pulse_width` | servo_index:BYTE [0..127]<br>pulse_width:SHORT [0..16383] | — |
| `0x5A` | `servo_get_angle` | servo_index:BYTE | BYTE SHORT |
| `0x5B` | `servo_get_angle_all` | — | SHORT SHORT SHORT SHORT |
| `0x61` | `led_strip_set_single` | strip_index:BYTE [0..127]<br>led_index:BYTE [0..127]<br>red_value:SHORT [0..255]<br>green_value:SHORT [0..255]<br>blue_value:SHORT [0..255] | — |
| `0x62` | `led_strip_off_all` | strip_index:BYTE [0..127] | — |
| `0x63` | `led_strip_set_red` | strip_index:BYTE [0..127]<br>led_index:BYTE [0..127]<br>value:SHORT [0..255] | — |
| `0x64` | `led_strip_set_green` | strip_index:BYTE [0..127]<br>led_index:BYTE [0..127]<br>value:SHORT [0..255] | — |
| `0x65` | `led_strip_set_blue` | strip_index:BYTE [0..127]<br>led_index:BYTE [0..127]<br>value:SHORT [0..255] | — |
| `0x66` | `led_strip_change_red` | strip_index:BYTE [0..127]<br>led_index:BYTE [0..127]<br>value:short [-255..255] | — |
| `0x67` | `led_strip_change_green` | strip_index:BYTE [0..127]<br>led_index:BYTE [0..127]<br>value:short [-255..255] | — |
| `0x68` | `led_strip_change_blue` | strip_index:BYTE [0..127]<br>led_index:BYTE [0..127]<br>value:short [-255..255] | — |
| `0x69` | `led_strip_set_mode` | strip_index:BYTE [0..127]<br>mode:BYTE（0：静止、3：流れる、4：明滅） | — |
| `0x6A` | `led_strip_set_block` | strip_index:BYTE [0..127]<br>data:STR1（関数側の引数 `led_num` は送られない） | — |
| `0x6B` | `led_strip_set_brightness` | strip_index:BYTE [0..127]<br>brightness:BYTE [0..100] | — |
| `0x6C` | `led_strip_change_brightness` | strip_index:BYTE [0..127]<br>brightness:byte [-100..100] | — |
| `0x6D` | `led_strip_get_brightness` | strip_index:BYTE | BYTE BYTE |
| `0x6E` | `led_strip_set_move` | strip_index:BYTE [0..127]<br>move_step:byte [-128..127]<br>move_cycle:BYTE [0..127] | — |
| `0x71` | `power_get_battery_voltag` | — | float |
| `0x72` | `power_set_battery_voltag_mode` | mode:BYTE<br>period:long | — |
| `0x73` | `power_get_usb_state` | — | BYTE |
| `0x74` | `power_set_usb_state_mode` | mode:BYTE<br>period:long | — |
| `0x75` | `power_get_switch_state` | — | BYTE |
| `0x76` | `power_set_switch_state_mode` | mode:BYTE<br>period:long | — |
| `0x77` | `power_get_charge_state` | — | BYTE |
| `0x78` | `power_set_charge_state_mode` | mode:BYTE<br>period:long | — |
| `0x79` | `power_get_battery_level` | — | BYTE |
| `0x7A` | `power_get_battery_level_mode` | mode:BYTE（推定）<br>period:long（推定） | — |
| `0x7B` | `power_get_power_all_state` | — | BYTE BYTE BYTE BYTE |
| `0x7C` | `power_set_power_all_state_mode` | mode:BYTE<br>period:long | — |
| `0x7D` | `power_get_ext_battery_voltag` | — | float |
| `0x7E` | `power_set_ext_battery_voltag_mode` | mode:BYTE<br>period:long | — |
| `0x7F` | `power_get_ext_battery_level` | — | BYTE |

### 実機で確かめた動作 🟢

- **左右と向き**：EM1 が左車輪で、正の速度で前進します。EM2 は右車輪で、正の速度で**後進**します（モータが鏡写しに付いているため）。
- **`car_spd_mode_apiece`（0x05）の符号**：左右とも正が前進です。右の符号は Shield が直すので、送る側で反転してはいけません。読み出す角度と速度は直されず、前進で EM2 の値は減ります。
- **`car_spd_mode_apiece`（0x05）の時間**：`run_time` が過ぎると、CyberPi から停止を送らなくても Shield が止めます。走行中に送り直すと、新しい速度と時間に置き換わります（ライントレースで約 10ms おきに送り直しています）。
- **`encoder_motor_set_speed`（0x13）は、止めるまで回り続けます。CyberPi をリセットしても止まりません。** 起動時に必ず停止を送る必要があります。
- **応答に入るモータ番号**：要求は 1 始まりですが、応答は `encoder_motor_get_positon`（0x1A）と `encoder_motor_get_speed`（0x1B）が **0 始まり**、`encoder_motor_get_power`（0x1C）が 1 始まりです。
- **停止中の速度**は −0.0（`00 00 00 00 08`）で届きます。
- **電源の状態**：`power_get_usb_state`（0x73）、`power_get_switch_state`（0x75）、`power_get_charge_state`（0x77）は、USB をつないで Shield の電源を入れた状態でどれも 1 でした。`power_get_battery_level`（0x79）は 48、`power_get_power_all_state`（0x7B）は `01 01 01 04` でした。後の 2 つの値の意味は未確認です。
- **外部電池**：`power_get_ext_battery_voltag`（0x7D）は 0.05V、`power_get_ext_battery_level`（0x7F）は 0 でした。
- **`get_new_board_power_all_state`（0x0F）** は `01 01 01 04 00` でした。先頭の 4 バイトは 0x7B と同じ値です。
- **何もつながないポート**：S1・S2 とも、`multifunction_digital_read`（0x32）は 0、`multifunction_analog_read`（0x33）は 0.015、`led_strip_get_brightness`（0x6D）は 0 でした。DC モータの出力（0x48）は、停止中で 2 個とも 0 でした。

指令した速度と、実際に回った角度です（床の上、`car_spd_mode_apiece` で 1 秒、加減速時間 0）。

| 指令 | 左の角度 | 右の角度 | 定常の速さ（左 / 右） |
|---|---|---|---|
| +30rpm | 180° | 178° | 30.3 / 30.0rpm |
| +60rpm | 364° | 360° | 60.4 / 60.1rpm |
| −60rpm | −362° | −356° | −59.7 / −59.7rpm |

車輪を浮かせ、読み出した角度で確かめた動作です（加減速時間は、書いたもの以外は 0）。左は EM1、右は EM2 です。前進では、左が正、右が負に変わります。

| コマンド | 指令 | 左の変化 | 右の変化 |
|---|---|---|---|
| `car_spd_mode_forward`（0x01） | 30rpm、0.5 秒 | +87° | −87° |
| 同上（加速・減速とも 0.5 秒） | 30rpm、1 秒 | +87° | −87° |
| `car_spd_mode_backward`（0x02） | 30rpm、0.5 秒 | −87° | +87° |
| `car_spd_mode_turn_left`（0x03） | 30rpm、0.5 秒 | −88° | −87° |
| `car_spd_mode_turn_right`（0x04） | 30rpm、0.5 秒 | +88° | +87° |
| 0x06（直進の角度指定） | 90°、0.7 秒 | +87° | −87° |
| 0x07（旋回の角度指定。正で時計回り） | 90°、0.7 秒 | +87° | +90° |
| `encoder_motor_set_angle`（0x14） | 90°、0.7 秒 | +88°（EM1 に送ったとき） | +88°（EM2 に送ったとき） |

- **加速・減速の時間は `run_time` に含まれます。** 0.5 秒ずつを指定した 1 秒の走行は、一定速度の 0.5 秒分の角度になりました。
- **`encoder_motor_set_angle`（0x14）は、今の位置からの角度です。** 右は符号が直されません。
- **停止（0x09）**：減速時間を 500ms にしても、30rpm からほぼすぐに止まりました。
- **`encoder_motor_release`（0x15）**：回転中の EM1 に送ると、EM1 だけが止まりました。
- **出力の指定（0x11、0x12）**：30% で 61〜68rpm でした（負荷なし、電池電圧 4.2V）。

### サーボの動作 🟢

Smart World 3-in-1 のロボットアームで確かめました。腕の上下が S4、手先の開閉が S3 です。

- **`servo_set_angle`（0x51）**：指令した角度へ動きます。速さや時間の引数はないので、ゆっくり動かすには角度を少しずつ変えて送ります（確認アプリは 30ms ごとに 1 度）。
- **`servo_get_angle`（0x5A）**：返るのは**最後に指令した角度で、実際の角度ではありません**。まだ指令していないサーボは 0 です。そのため、0 が返っても腕が 0 度にあるとは限りません。応答に入る番号は、要求と同じ 1 始まりです（S1〜S4 の 4 個とも）。
- **`servo_get_angle_all`（0x5B）**：4 個分の指令した角度が返ります。指令する前は 0 です。
- **0x52〜0x54**：0x52 は 4 個の角度をまとめて指令し、0x53 と 0x54 は今の指令に足します。読み出した値と、アームの動き（目視）で確かめました。`servo_release` の後も、読み出す値は変わりません。
- **指令した角度は、CyberPi をリセットしても Shield に残ります**（リセット後の 0x5A で確認）。🔶 サーボの力も入ったままと見られます。
- **`servo_release`（0x55）**：サーボの力が抜け、腕を手で軽く動かせるようになります（S3 と S4 で確認）。

角度と動きの関係です（目視）。

| サーボ | 角度を減らす | 角度を増やす | 使った範囲 |
|---|---|---|---|
| S4（腕の上下） | 上がる | 下がる | 80（一番上）〜150（一番下） |
| S3（手先の開閉） | 開く | 閉じる | 20（全開）〜149（全閉） |

> **範囲は、この 1 台の組み立て方に合わせた値です。** サーボの付け方で変わるので、組み直したら測り直してください。
> コマンド自体は 0〜180 を受け付けるので、範囲の制限は送る側で行います。

### 未確認の推定

- 🔶 番号を含むほかの `get` 系（DC モータ、LED など）でも、応答の先頭の `BYTE` はその番号と見られます。0 始まりか 1 始まりかは、コマンドごとに確かめる必要があります。
- 🟢 `*_mode` 系（0x72、0x74 など）は、値を自動で送る方式を設定するコマンドです。`mode` は 0 が問い合わせたときだけ、1 が値の変わったとき、2 が一定周期（`period`、ms）です（✅ `starter_shield.py` の定数）。
  - 周期 100ms で実際に届いたのは、電池電圧（0x72）、電源状態（0x7C）、外部電池電圧（0x7E）です。届くフレームの ID は、値を読むコマンド（0x71、0x7B、0x7D）と同じです。
  - USB（0x74）、スイッチ（0x76）、充電（0x78）、電池残量（0x7A）は、設定した直後に、同じ ID で 1 バイトの返事が 1 回来るだけでした。周期的には届きません。
  - 0 に戻すと止まりました。1 で値が変わったときに届くかは未確認です。

### ドライバ側の食い違い

`starter_shield.py` には、Shield の辞書にないコマンド名を送ろうとする関数があります。✅

- `servo_reset`
- `servo_set_report_mode`
- `servo_get_load`
- `power_set_battery_level_mode`

辞書側にあるのは `power_get_battery_level_mode`（0x7A、引数 `BYTE long`）です。
これらの関数を呼んでも、実際には何も送られないと考えられます。

---

## 9. mbot2 API との対応

✅（`mbot2.py`）

| `mbot2` の関数 | 送られる Shield コマンド |
|---|---|
| `mbot2.forward(speed, run_time, accel_time, decel_time)` | `car_spd_mode_forward`（0x01） |
| `mbot2.backward(speed, run_time, accel_time, decel_time)` | `car_spd_mode_backward`（0x02） |
| `mbot2.turn_left(speed, run_time, accel_time, decel_time)` | `car_spd_mode_turn_left`（0x03） |
| `mbot2.turn_right(speed, run_time, accel_time, decel_time)` | `car_spd_mode_turn_right`（0x04） |
| `mbot2.straight(distance, speed)` | `car_pos_mode_straight`（0x06） |
| `mbot2.turn(angle, speed)` | `car_pos_mode_wheel_clockwise`（0x07） |
| `mbot2.drive_speed(EM1_speed, EM2_speed, run_time, accel_time, decel_time)` | `car_spd_mode_apiece`（0x05） |
| `mbot2.drive_power(EM1_power, EM2_power, run_time, accel_time, decel_time)` | `encoder_motor_set_power_both`（0x12） |
| `mbot2.EM_set_power(power, port)` | `encoder_motor_set_power`（0x11） |
| `mbot2.EM_set_speed(speed, port)` | `encoder_motor_set_speed`（0x13） |
| `mbot2.EM_turn(angle, speed, port, mode)` | `encoder_motor_set_angle`（0x14） |
| `mbot2.EM_get_angle(port)` | `encoder_motor_get_positon`（0x1A） |
| `mbot2.EM_get_speed(port)` | `encoder_motor_get_speed`（0x1B） |
| `mbot2.EM_get_power(port)` | `encoder_motor_get_power`（0x1C） |
| `mbot2.EM_reset_angle(port)` | `encoder_motor_reset_position`（0x17） |
| `mbot2.EM_lock(is_lock, port)` | `encoder_motor_lock`（0x16） |
| `mbot2.motor_set(power, port)` | `dc_motor_set_power`（0x42） |
| `mbot2.motor_get(port)` | `dc_motor_get_power`（0x48） |
| `mbot2.motor_add(power, port)` | `dc_motor_change_power`（0x44） |
| `mbot2.motor_drive(power1, power2)` | `dc_motor_set_power_both`（0x43） |
| `mbot2.motor_stop(port)` | `dc_motor_stop`（0x41） |
| `mbot2.servo_set(angle, port)` | `servo_set_angle`（0x51） |
| `mbot2.servo_get(port)` | `servo_get_angle`（0x5A） |
| `mbot2.servo_add(angle, port)` | `servo_change_angle`（0x53） |
| `mbot2.servo_drive(angle1, angle2, angle3, angle4)` | `servo_set_angle_all`（0x52） |
| `mbot2.servo_release(port)` | `servo_release`（0x55） |
| `mbot2.led_on(r, g, b, id, port)` | `led_strip_set_single`（0x61） |
| `mbot2.led_show(color, port)` | `led_strip_set_block`（0x6A） |
| `mbot2.led_move(step, cycle, port)` | `led_strip_set_move`（0x6E） |
| `mbot2.led_off(id, port)` | `led_strip_set_single`（0x61） |
| `mbot2.led_set_bri(brightness, port)` | `led_strip_set_brightness`（0x6B） |
| `mbot2.led_get_bri(port)` | `led_strip_get_brightness`（0x6D） |
| `mbot2.led_add_bri(brightness, port)` | `led_strip_change_brightness`（0x6C） |
| `mbot2.write_digital(val, port)` | `multifunction_digital_write`（0x31） |
| `mbot2.read_digital(port)` | `multifunction_digital_read`（0x32） |
| `mbot2.set_pwm(duty, frq, port)` | `multifunction_pwm_set`（0x34） |
| `mbot2.read_analog(port)` | `multifunction_analog_read`（0x33） |

ポート名と番号の対応（`port_table`）：

| ポート名 | 番号 |
|---|---|
| `all` / `ALL` | 0 |
| `EM1` / `S1` / `M1`（小文字も可） | 1 |
| `EM2` / `S2` / `M2` | 2 |
| `S3` | 3 |
| `S4` | 4 |

補足：
- `forward()` など秒単位の引数は、ドライバに渡す前に `int(秒 × 1000)` でミリ秒に直されます。
- `_config.py` の `mbot2_use_cali_para` が 1 で、時間指定がある場合は、ジャイロで補正する別の処理（`forward_with_gyro` など）に切り替わります。

### fmp3_esp_idf のドライバとの対応 🟢

主な関数です。§7・§8・§12 のコマンドは、`set_baud_rate` を除いてすべて関数があります。一覧は [cyberpi-api.md](cyberpi-api.md) にあります。

| 関数 | 送るコマンド |
|---|---|
| `mbot2_shield_probe(&sh, timeout_ms)` | `assign_id` を繰り返し送り、Shield の応答を探す |
| `mbot2_motor_speed(&sh, motor, rpm)` | `encoder_motor_set_speed`（0x13） |
| `mbot2_drive(&sh, left, right, ms)` | `car_spd_mode_apiece`（0x05）。前進が正 |
| `mbot2_motor_stop(&sh)` | `car_stop`（0x09）と `encoder_motor_set_power_both`（0x12、出力 0）。Shield が見つかっていなければ `FF` 宛てに一斉送信 |
| `mbot2_motor_get_angle(&sh, motor, &deg)` | `encoder_motor_get_positon`（0x1A） |
| `mbot2_motor_get_speed(&sh, motor, &milli_rpm)` | `encoder_motor_get_speed`（0x1B） |
| `mbot2_servo_set(&sh, port, deg)` | `servo_set_angle`（0x51）。port は 1〜4、角度は 0〜180。範囲外は送らずに `false` を返す |
| `mbot2_servo_release(&sh, port)` | `servo_release`（0x55） |
| `mbot2_servo_get(&sh, port, &deg)` | `servo_get_angle`（0x5A） |
| `mbot2_battery_mv(&sh, &mv)` | `power_get_battery_voltag`（0x71） |

---

## 10. フレームの例

### 10.1 送信

`sh`、`us`、`quad` は、`probe` で見つけた Shield（ID 1）、超音波センサー（ID 2）、Quad RGB センサー（ID 3）です。センサーの ID はつなぐ順で変わります（§6）。

| fmp3_esp_idf の呼び出し | フレーム |
|---|---|
| `mbot2_shield_probe(&sh, 1000U)`（`assign_id` の一斉送信） | `F0 FF 10 00 0F F7` |
| `mbot2_motor_speed(&sh, MBOT2_EM1, 50)` | `F0 01 67 07 13 01 00 00 20 12 04 39 F7` |
| `mbot2_drive(&sh, 50, -20, 1000U)` | `F0 01 67 07 05 00 00 20 12 04 00 00 00 0D 0C 68 07 00 00 00 00 00 00 00 32 F7` |
| `mbot2_motor_stop(&sh)`（2 フレーム） | `F0 01 67 07 09 00 00 78 F7`<br>`F0 01 67 07 12 00 00 00 00 00 00 00 00 00 00 01 F7` |
| `mbot2_motor_get_angle(&sh, MBOT2_EM1, &deg)` | `F0 01 67 07 1A 01 0A F7` |
| `mbot2_servo_set(&sh, 3, 90)` | `F0 01 67 07 51 03 5A 00 1D F7` |
| `mbot2_servo_release(&sh, 4)` | `F0 01 67 07 55 04 48 F7` |
| `mbot2_servo_get(&sh, 4, &deg)` | `F0 01 67 07 5A 04 4D F7` |
| `mbot2_battery_mv(&sh, &mv)` | `F0 01 67 07 71 60 F7` |
| `mbot2_ultrasonic_mm(&us, &mm)` | `F0 02 63 0F 01 75 F7` |
| `mbot2_quad_read(&quad, &val)` | `F0 03 63 20 07 0D F7` |
| `mbot2_quad_rgb(&quad, rgb)` | `F0 03 63 20 08 0E F7` |

ドライバにないコマンドは、確認アプリのシリアル命令 `x <1|2> <16 進のペイロード>` で送れます（フレーム化はアプリが行います。2 は UART2）。
たとえば公式の `car_spd_mode_forward(50, 1000, 0, 0)` は次のとおりです。**モータが回ります。**

```
x 2 01 67 07 01 00 00 20 12 04 68 07 00 00 00 00 00 00 00
```

### 10.2 実機から受信した応答 🟢

| 内容 | フレーム | 値 |
|---|---|---|
| 電池の電圧 | `F0 01 67 07 71 5F 37 1E 04 04 1C F7` | 4.238V |
| EM1 の角度 | `F0 01 67 07 1A 00 00 00 00 00 00 09 F7` | 0 度（モータ番号は 0 始まり） |
| EM2 の速度 | `F0 01 67 07 1B 01 00 00 00 00 08 13 F7` | −0.0rpm |
| S4 の角度 | `F0 01 67 07 5A 04 10 01 5E F7` | 144 度（番号は 1 始まり。最後に指令した角度） |
| S3 の角度（指令する前） | `F0 01 67 07 5A 03 00 00 4C F7` | 0 |
| 4 個のサーボの角度（指令する前） | `F0 01 67 07 5B 00 00 00 00 00 00 00 00 4A F7` | 4 個とも 0 |
| 超音波センサーの距離 | `F0 02 63 0F 01 2E 0F 29 10 04 6F F7` | 34.6cm |
| 超音波センサーの距離（反射なし） | `F0 02 63 0F 01 00 00 58 1C 04 6D F7` | 300.0cm |
| Quad RGB センサーの全データ | `F0 03 63 20 07 10 00 1E 00 29 00 6E 00 00 00 00 00 00 00 00 02 04 04 00 5C F7` | §12.2 |

### 10.3 使い方の例

Shield を見つけて、両輪を 30rpm で 1 秒前進させ、電池の電圧を読みます。`mbot2_*` は排他をしないので、使うタスクは 1 つだけにします。

```c
#include "mbot2_shield.h"
#include "mbot2_uart.h"

bool
forward_1s(int32_t *mv)
{
	mbot2_dev_t	sh = { -1, 0U };

	mbot2_uart_init();
	mbot2_motor_stop(&sh);					/* 前の指令で回っているかもしれない */
	if (!mbot2_shield_probe(&sh, 1000U)) {
		return false;
	}
	if (!mbot2_drive(&sh, 30, 30, 1000U)) {	/* 1 秒後に Shield が止める */
		return false;
	}
	mbot2_uart_wait_ms(1400U);
	return mbot2_battery_mv(&sh, mv);
}
```

---

## 11. 確認の結果と残っている項目

静的解析の時点で未確定だった項目は、実機で次のように決まりました。🟢

| 項目 | 解析時 | 実機の結果 |
|---|---|---|
| チェックサムの計算方法 | sum & 0x7F と推定 | 推定どおり |
| ボーレート | 不明 | 921600bps |
| Shield 側の UART のピンと PHY | 不明 | UART2（TX = GPIO15、RX = GPIO21） |
| Shield の device_id | 1 と推定 | 1 |
| 単位（rpm、ms、度） | 推定 | rpm・ms・度（0x05、0x13、0x1A、0x1B） |
| `servo_get_angle` の応答に入る番号 | 0 始まりか 1 始まりか不明 | 1 始まり |

まだ確かめていないこと：

- センサーの通信を Shield の GD32F403 が中継していること（§2）
- `assign_id` を受けた装置が、次の装置へ ID を渡す手順（§13）
- UART1（mBuild ポート側と見られる）につながる装置と、その速度
- 0x01（向きの確認に使っただけ）、0x02〜0x04、0x06、0x07、0x14 など、残りのモータのコマンド。DC モータ、LED、多機能ポート
- サーボの 0x52〜0x54 と 0x56、番号 0（すべて）の指定、S1・S2 を動かすこと
- 物をつかんで持ち上げること、力を入れ続けたときの発熱、走行との同時使用
- サーボの指令値と実際の角度の誤差（角度は測っていない）
- 60rpm を超える速度
- `power_get_battery_level` と `power_get_power_all_state` の値の意味
- §12 の「実機での確認」が空欄のコマンド

fmp3_esp_idf で確かめるときの手順：

1. `cmake --preset seam-lx6-cyberpi-motor && cmake --build --preset seam-lx6-cyberpi-motor` でビルドし、書き込む（手順は `docs/status.md` の CyberPi の節）
2. USB シリアル（115200bps）で `p` を送り、Shield が見つかることを確かめる
3. `x` 命令でコマンドを送り、応答を見る。**送る前に §8・§12 で意味を確かめる。`get` でないコマンドは、モータやサーボを動かしたり、センサーの設定を変えたりします**

---

## 12. mBuild センサーのコマンド

✅ コマンド名・番号・型は `neurons_dicts.py` の辞書によるものです。センサーは Shield と同じ UART2 に居ます。

### 12.1 超音波センサー（`m_led_ultrasonic_sensor`、type 0x63 / subtype 0x0F）

| ID | コマンド | リクエストの引数 | 応答 | 実機での確認 |
|---|---|---|---|---|
| `0x01` | `get_centimeter` | — | float | 🟢 距離（cm）。反射がないと 300.0 |
| `0x02` | `set_led_bri` | byte × 8 | — | 🟢 `get_led_bri` の値が変わる |
| `0x03` | `get_led_bri` | — | byte × 8 | 🟢 8 個とも 80 |
| `0x04` | `change_led_bri` | byte × 8 | — | 🟢 今の値に足される |
| `0x7F` | `set_report_mode` | mode:BYTE<br>period:long | — | 🟢 mode 2 で、問い合わせなしに `get_centimeter` の応答が届く |

- 🟢 前に物があっても 300.0 を返し続ける状態に、一度なりました。問い合わせには応答するので、通信の成否では見分けられません。`reset_block`（`[id] 11`）を送ると測定が戻りました。原因は分かっていません。
- fmp3_esp_idf では、起動時に `mbot2_ultrasonic_init()` で必ず `reset_block` を送り、`mbot2_ultrasonic_mm()` で距離を mm で読みます。再起動の直後は、最初の 1 回が 300.0 になることがあります。

### 12.2 Quad RGB センサー（`m_quad_color_sensor`、type 0x63 / subtype 0x20）

| ID | コマンド | リクエストの引数 | 応答 | 実機での確認 |
|---|---|---|---|---|
| `0x01` | `study` | — | — | 線と背景の学習と見られる。動作は未確認（下の注意） |
| `0x02` | `calibration` | — | — | 🟢 値の基準が変わる。白い紙の上で送る（下の注意） |
| `0x03` | `get_intensity` | — | SHORT × 4 | 🟢 明るさ |
| `0x04` | `get_state` | — | BYTE × 4 | 🟢 白 1、黒 0 |
| `0x05` | `get_offset` | — | short | 🟢 線からのずれ |
| `0x06` | `get_color` | — | BYTE × 4 | 🟢 色番号 |
| `0x07` | `get_all_data` | — | SHORT × 4、BYTE × 4、short、BYTE × 4 | 🟢 上の 4 つを、明るさ・白黒・ずれ・色番号の順にまとめたもの |
| `0x08` | `get_color_rgb` | — | SHORT × 12 | 🟢 センサーごとに R・G・B（0〜255） |
| `0x09` | `get_evm_data` | — | SHORT × 4 | 応答はある。意味は不明 |
| `0x0A` | `get_reflect_data` | — | SHORT × 4 | 応答はある（すべて 0）。意味は不明 |
| `0x10` | `set_light_color` | BYTE | — | |
| `0x11` | `set_rgb_color` | BYTE | — | |
| `0x7B` | `set_all_data_report_mode` | mode:BYTE<br>period:long | — | 🟢 mode 2 で周期的に届く |
| `0x7C` | `set_color_report_mode` | 同上 | — | 🟢 mode 2 で周期的に届く |
| `0x7D` | `set_offset_report_mode` | 同上 | — | 🟢 mode 2 で周期的に届く |
| `0x7E` | `set_state_report_mode` | 同上 | — | 🟢 mode 2 で周期的に届く |
| `0x7F` | `set_intensity_report_mode` | 同上 | — | 🟢 mode 2 で周期的に届く |

- ✅ 4 個の値の順は **R2、R1、L1、L2** です（`quad_color_sensor.py` のポート名の対応。`RGB1`〜`RGB4` の順）。実際の左右の並びとの対応は、実機では確かめていません。
- 🟢 `get_offset` は、白地の黒線に対して車体が左へずれると負、右へずれると正です。✅ 公式の `get_offset_track()` は、この値に 100/512 を掛けて % にしています。
- ✅ 色番号：0 白、1 紫、2 赤、3 橙、4 黄、5 緑、6 シアン、7 青、8 桃、9 黒。
- fmp3_esp_idf では、`mbot2_quad_read()` が 0x07、`mbot2_quad_rgb()` が 0x08 を使います。

> **注意：`study` と `calibration` は、センサーの設定を変えます。**
> 解析中に、意味を確かめないまま `study` を 1 回、`calibration` を 3 回送りました。どちらにも応答はありませんでした。
> `calibration` は、センサーの下が白い紙ではない状態で送っています。最初の 1 回の直後に、明るさは `16 30 41 110` から
> `22 53 43 197` へ、RGB は 27〜241 の範囲からほぼすべて 255 へ変わりました。公式の説明では、校正は白い紙の上で行います。
> その後も白黒・ずれ・色の判別とライントレースは動きました。
> 後で白い紙の上に置き、`calibration` を 1 回送り直しました。応答はなく、紙の上の RGB は 4 個とも、校正前の 255（上限）から
> 254〜255 に変わりました。白黒は 4 個とも 1、色番号は 4 個とも 0（白）で、前後とも同じです。明るさも前後で変わらず、
> R1 だけが 176、ほかの 3 個は 253 でした。校正後も、黒と色の判別とライントレースが正しく動くことを確かめました（目視）。

### 12.3 ライントレースの例

`esp/cyberpi_api/line_follow.c` は、`offset` に比例した速度差を左右に付けて、白地の黒線を追います。公式の例（`left = 30 - 0.6 × offset[%]`、
`right = 30 + 0.6 × offset[%]`）と同じ比率です。制御の中心は次のとおりです。

```c
#include "line_follow.h"
#include "mbot2_shield.h"

/* 1 周期分。線が見えている間 true */
bool
trace_step(const mbot2_dev_t *sh, const mbot2_dev_t *quad, line_follow_t *lf, uint32_t dt_ms)
{
	mbot2_quad_t	q;
	uint32_t		white = 0U;
	int				i, left, right;

	if (!mbot2_quad_read(quad, &q)) {
		return false;
	}
	for (i = 0; i < MBOT2_QUAD_CH; i++) {
		white |= (uint32_t) (q.white[i] & 1U) << i;
	}
	if (line_follow_step(lf, white, q.offset, dt_ms, &left, &right) != LINE_RUN) {
		mbot2_motor_stop(sh);
		return false;
	}
	return mbot2_drive(sh, left, right, 300U);	/* CyberPi が止まれば 0.3 秒で Shield が止める */
}
```

実際のアプリ（`app/mbot2_motor/mbot2_motor.c` の `line_trace()`）には、ボタン・障害物・時間切れで止まる処理も入っています。

---

## 13. mBuild デバイスを自作する場合

装置側のソフトウェアに必要なものを、これまでの解析から整理しました。**自作の装置を作って確かめたものではありません。** フレームと値の形式は §3〜§5 のとおりです。ID を次の装置へ渡す手順は分かっていないので、作る前に実測が必要です（§13.3）。

### 13.1 実装するもの

| 層 | 内容 | 必要度 |
|---|---|---|
| UART | 上流（CyberPi 側）用と下流用の 2 系統。921600bps、8N1。取りこぼさないように DMA か割込みで受信する | 必須（末尾専用なら上流だけ） |
| フレーム | `F0` … チェックサム `F7` の組み立てと解析、7 ビット単位の値の変換（§3、§5） | 必須 |
| 中継 | 上流と下流の間の転送（§13.2） | 後ろに装置をつなぐなら必須 |
| ID の登録 | `FF 10 …` を受けて自分の ID を覚え、`[id] 10 [type] [subtype]` を返す（§6） | 必須 |
| 自分のコマンド | `[id] [type] [subtype] [command_id] …` を受け、同じ 4 バイトで始まる応答を返す（§4） | 必須 |
| 汎用コマンド | `reset_block`（0x11）、`query_version`（0x12）、`universal_response`（0x15）（§7） | あるとよい |
| 自動送信 | 一定周期か、値が変わったときに、問い合わせなしで送る（§12.1 の 0x7F など） | 任意 |

- ✅ 公式ファームウェアは、応答を最大 200ms 待ちます（§4.3）。
- ✅ ID の登録には応答し続ける必要があります。公式ファームウェアは `assign_id` を起動直後は 0.1 秒、その後は 0.5 秒ごとに送り、3 回続けて応答しなかった装置を一覧から外します（§6）。
- モータなど動くものを作る場合は、通信が途切れたら止まる処理も入れてください。Shield のエンコーダモータは、CyberPi をリセットしても止まりません（§8）。

### 13.2 中継の動作 🔶

§2 の「センサーまでの経路」の推定に基づきます。

| 受け取ったフレーム | 動作 |
|---|---|
| 上流から、自分の ID 宛て | 処理して上流へ応答する。下流へは流さない |
| 上流から、ほかの ID 宛て | 下流へ流す |
| 上流から、`FF`（全体宛て） | 処理して、下流へも流す（`assign_id` は §13.3） |
| 下流から | そのまま上流へ流す |

自分の応答と下流からの転送が混ざるとフレームが壊れるので、上流への送信はフレーム単位で順番待ちにします。

### 13.3 作る前に確かめること

❓ `assign_id` を受けた装置が、次の装置へ何を渡すかは分かっていません。CyberPi が送るのは `FF 10 00` です。

🔶 末尾の数に 1 を足して自分の ID とし、その数を次の装置へ渡す（`FF 10 01`、`FF 10 02` …）、という手順が考えられます。

確かめるには、受信したバイト列を記録するだけの試作機を末尾につなぎます。Shield、センサー 2 個の後ろ（4 台目）で `FF 10 03` が届けば、この推測どおりです。末尾に置く装置は中継が要らないので、最初の試作にも向いています。

### 13.4 type と subtype の決め方、ホスト側の対応

neuron-engine では、type を次のように使い分けています。既存の装置と重ならない subtype を選びます。

| type | 種類 |
|---|---|
| `0x62` | モータ、サーボ |
| `0x63` | センサー |
| `0x64` | ボタン、つまみなどの入力 |
| `0x65` | LED、表示 |
| `0x66` | 音 |

- **fmp3_esp_idf から使う場合**：type と subtype は自由に決められます。`mbot2_dev_probe()` で装置を探し、`mbot2_dev_send()` と `mbot2_dev_query()` でコマンドを送ります。
- **公式ファームウェアから使う場合**：🔶 コマンドの辞書（`neurons_dicts.py`）にない装置は、標準の API では使えないと見られます。既存のセンサーと同じ type・subtype・応答で動かす方法が考えられます。

### 13.5 流用できるコード

`esp/cyberpi_api/neurons.{h,c}` は、OS にもハードウェアにも依存しないので、装置側でも使えます。フレームの組み立てと解析、値の変換が入っています。扱えるペイロードは 136 バイトまでです。中継、ID の登録、コマンドの振り分けは新しく書きます。

---

## 付録 A. ファームウェアの情報

| 項目 | 内容 |
|---|---|
| 公式 CyberOS の位置 | 0x100000〜0x4239C0（チェックサムと SHA-256 の検証済み） |
| ESP-IDF | v3.3 |
| MicroPython | 1.11 前後（行列積の演算子なし、2 バイトの qstr ハッシュ） |
| 組み込み Python モジュール | 174 個 |
| /flash（FAT12） | 0x480000〜。設定ファイル、サンプルプログラム、効果音。コマンド表の元になった CSV は含まれない |
| コマンド辞書の元データ | `neurons_protocol/csv_files/request_common_neurons_command.csv` などから `neurons_dict_create.py` で生成され、`neurons_dicts.py` としてファームに組み込まれている |

## 付録 B. 解析の方法

1. フラッシュダンプからアプリのイメージを探し、セグメントを分解した
2. rodata にある MicroPython の qstr プール（本体と組み込みモジュール用の 2 つ）を見つけ、番号と文字列の対応表を作った
3. `mp_frozen_mpy_names` と `mp_frozen_mpy_content` から各モジュールのバイトコードを特定し、MicroPython 1.11 の命令セットで逆アセンブルした
4. `neurons_dicts.py` の最上位のコードをスタックマシンで評価し、辞書を JSON に戻した
5. C 層（Xtensa のコード）は、Capstone 6 での静的解析が安定しないため、UART の初期化（ピンと既定の速度）だけを逆アセンブルした。残りは未解析
6. fmp3_esp_idf の確認アプリから実機にフレームを送り、応答と、車輪・アームの動きで確かめた
