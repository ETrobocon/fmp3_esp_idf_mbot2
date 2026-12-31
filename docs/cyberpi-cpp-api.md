# CyberPi + mBot2 の C++ API

LEGO SPIKE 用の [spike-rt の C++ API](https://github.com/ETrobocon/spike-rt-RasPike-ART/tree/main/drivers/include/libcpp/spike)に似せた、CyberPi + mBot2 用の C++ API です。
クラス名、メソッド名、ヘッダの名前（`Motor.h` など）は SPIKE と同じです。名前空間は `spikeapi` ではなく `cyberpi_api` です。

ソースは `esp/cyberpi_api_cpp/` にあり、[C 言語 API](cyberpi-api.md) の上に作っています。引数の範囲と戻り値は各ヘッダの説明が正本です。ヘッダからは、[英語と日本語の説明書を作れます](#説明書を作るdoxygen)。

ETロボコンの公式サンプルのうち `etrobo_tr` は、`spikeapi` を `cyberpi_api` に、ポートを下の表のものに置き換えるだけでコンパイルできました。リンクと実行はしていません。

## 使い方

```cpp
#include "Clock.h"
#include "Motor.h"
#include "UltrasonicSensor.h"

using namespace cyberpi_api;

static Motor            left(EPort::PORT_EM1, Motor::EDirection::COUNTERCLOCKWISE);
static Motor            right(EPort::PORT_EM2, Motor::EDirection::CLOCKWISE);
static UltrasonicSensor sonar(EPort::PORT_MBUILD2);
static Clock            timer;

/* 前に物が来るまで進む */
void
main_task(EXINF exinf)
{
	left.setSpeed(180);						/* 度/秒 */
	right.setSpeed(180);
	for (int32_t mm = 1000; mm > 200; mm = sonar.getDistance()) {
		timer.wait(50 * 1000);				/* us */
	}										/* -1（物が無い、応答が無い）でも抜ける */
	left.stop();
	right.stop();
}
```

コンフィギュレーションファイルには `INCLUDE("libcpp.cfg");` を書きます。FMP3 なので、タスクは `CLASS` で囲みます。

```
INCLUDE("libcpp.cfg");
CLASS(CLS_PRC1){
	CRE_TSK(MAIN_TASK, { TA_ACT, 0, main_task, 10, 4096, NULL });
}
```

組み立て方は[ビルドと書込み](#ビルドと書込み)にあります。小さな例は[ライントレースのデモ](#デモライントレースsample_cpp5)です。

### 決まり

- **自分のタスクの優先度の値は 6 以上にします。** モータの停止、装置の検出、グローバルなオブジェクトの生成が、その前に済みます。プロセッサ 2 のタスクは、最初に `libcpp_sync()` を呼んで待ちます。
- **浮動小数点を使うタスクには `TA_FPU` 属性を付けます。** 無いと例外が起きます。`IMU` の加速度・角速度・傾き・方位角も `float` です。
- **モータは止めるまで回り続けます。** プログラムが固まっても、CyberPi をリセットしても止まりません。リセットした後は、この API の起動処理が止めます。
- メソッドは、2 つのプロセッサの複数のタスクから呼べます。割込みハンドラからは呼べません。
- メソッドは失敗を返しません。はじめに `hasError()` を、後から `cyberpi::getErrorCount()`（読めなかった・送れなかった回数）を調べます。
- 例外、RTTI、標準出力（`printf`、`iostream`）は使えません。
- `new` は 32KB の領域から確保します（`LIBCPP_HEAP_SIZE` で変えられます）。足りなくなると、モータを止めてカーネルを終わらせます。

## ビルドと書込み

道具の準備、書込み、出力の見方は、[C 言語 API の「ビルドと書込み」](cyberpi-api.md#ビルドと書込み)と同じです（macOS と Linux）。準備が済んでいれば、次のコマンドで組めます。

```bash
cmake --preset seam-lx6-cyberpi-cpp && cmake --build --preset seam-lx6-cyberpi-cpp
```

できるのは `build/seam-lx6-cyberpi-cpp/xip/app_xip.bin` です。2 回目からの書込みは次のとおりです（`$PY` と `$PORT` は C 言語 API の説明のもの）。

```bash
$PY -m esptool --chip esp32 --port $PORT --baud 230400 \
    write_flash --flash_mode dio --flash_size 8MB --flash_freq 40m \
    0x10000 build/seam-lx6-cyberpi-cpp/xip/app_xip.bin
```

### 自分のアプリを作る

1. `esp/demo_cyberpi/app/sample_cpp5/` を写して、`esp/demo_cyberpi/app/myapp/` を作ります。
2. `CMakeLists.txt` の `_a1_cyberpi_cpp_apps` に `myapp` を足します。
3. ビルドします。

```bash
cmake --preset seam-lx6-cyberpi-cpp -DA1_CYBERPI_APP=myapp && cmake --build --preset seam-lx6-cyberpi-cpp
```

- できるのは `build/seam-lx6-cyberpi-cpp/xip/app_xip.bin` です。`-DA1_CYBERPI_APP=` を付けなければ、確認アプリに戻ります。
- コンフィギュレーションファイルは `app.cfg` です（無ければ `myapp.cfg`）。
- `myapp/` と、その 1 つ下のフォルダー（`myapp/LineTracer/` など）にある `.cpp` は、すべて自動で組み込みます。一覧に書く必要はありません。
- オブジェクトファイルを 1 か所に集めてリンクするので、API やカーネルのソースと同じ名前（`Motor.cpp` は可、`serial.cpp`・`libcpp.cpp` などは不可）は使えません。重なるとビルドが止まります。

## デモ：ライントレース（sample_cpp5）

spike-rt の LEGO SPIKE 用サンプル [sample_cpp5](https://github.com/ETrobocon/spike-rt-RasPike-ART/tree/main/sdk/workspace/sample_cpp5) を移植したものです（MIT ライセンス。`LICENSE` を同じフォルダーに置いています）。Quad RGB センサーを使って、黒い線を追って走ります。
ソースは `esp/demo_cyberpi/app/sample_cpp5/` にあります。

```bash
cmake --preset seam-lx6-cyberpi-sample_cpp5 && cmake --build --preset seam-lx6-cyberpi-sample_cpp5
```

書き込むのは `build/seam-lx6-cyberpi-sample_cpp5/xip/app_xip.bin` です。

### 動かし方

1. 白い紙の黒い線に、車体を線と平行に置きます。線がセンサーの**真ん中**を通るようにします。
2. 画面に線からのずれ（%）が出ます。負なら車体が線の左、正なら右です。`-` は、線が見えていない印です。
3. ジョイスティックを押し込んで離すと、走り出します。`-` のときは押しても走りません。
4. もう一度押し込むと止まります。続けて何度でも試せます。

次のときは自分で止まり、理由をシリアルに出します。

| 理由 | 表示 |
|---|---|
| 4 個とも白のまま 0.5 秒たった（線から外れた） | `line lost` |
| 4 個とも黒のまま 0.5 秒たった（太い横線か、持ち上げられた） | `all black` |
| センサーが 3 回続けて応答しない | `no reply from the sensor` |

**前に物があっても止まりません。** 止められるように、そばで見ていてください。

### 制御

`LineTracer.cpp` の周期タスク `tracer_task()` は、C 言語 API の [line_follow.c](../esp/cyberpi_api/line_follow.c) を呼びます。Quad RGB が 4 個の値から求めた線からのずれに比例して、左右の車輪に速度の差を付けます。

- まっすぐのときは 30rpm（180 度/秒）、上限は 60rpm です。
- 4 個とも白になると、最後に線が見えていた側へ曲がり続けて探します。4 個とも黒なら、まっすぐ進みます。
- しきい値の調整は要りません。白黒とずれは、センサーが判定します。

速さなどの値は `esp/cyberpi_api/line_follow.h` の `LINE_BASE_RPM` などで決まります。`seam-lx6-cyberpi-motor` のライントレースと共通なので、変えると両方に効きます。

### 元のサンプルとの違い

| 元（SPIKE） | 移植版 |
|---|---|
| 1 個のセンサーの反射光としきい値（`WHITE_BRIGHTNESS`・`BLACK_BRIGHTNESS`）で、線の縁を追う | 4 個のセンサーから求めたずれで、線の真ん中を追う（`line_follow.c`） |
| パワーを指令する | `Motor::setSpeed()` で速度を指令する |
| 100ms の周期 | 20ms。`line_follow.c` を模型で試した周期 |
| 力センサーを押すと始まり、止める操作は無い | ジョイスティックの押込みで始め、もう一度押すと止まる。線から外れたときなどは自分で止まる。止まった後は、また始められる |
| `PORT_B`・`PORT_A`・`PORT_E` | `PORT_EM1`・`PORT_EM2`・`PORT_MBUILD2` |
| C 言語の API（`pup_motor_set_power()` など） | C++ API のクラス（`Motor`、`ColorSensor`） |
| `main_task` は、走り出したら終わる | `main_task` が停止を見張る。止めるときは、`tracer_task` の終わりを待つ。待たないと、途中だった処理が、止めた後のモータをまた回すことがある |
| `printf` | `syslog` |
| `app.cfg` に TECS の設定がある | `libcpp.cfg` を読み込み、`CLASS` で囲む |

`LineTracer_Configure()` にポートを渡し、周期ハンドラが `tracer_task` を起動して、速度の計算（`steering_amount_calculation()`）とモータの制御（`motor_drive_control()`）を順に行う構成は、元のままです。

## ポート

SPIKE の `PORT_A`〜`PORT_F` はありません。mBot2 Shield のポートを指定します。

| ポート | つながるもの |
|---|---|
| `PORT_EM1` | 左車輪。`COUNTERCLOCKWISE` で、正の値が前進 |
| `PORT_EM2` | 右車輪。`CLOCKWISE` で、正の値が前進 |
| `PORT_MBUILD2` | センサー（mBuild ポート） |
| `PORT_S1`〜`PORT_S4` | サーボ |

センサーは数珠つなぎで、種類で見分けます。`ColorSensor` にも `UltrasonicSensor` にも `PORT_MBUILD2` を指定します。
モータにセンサーのポートを指定するなど、クラスに合わないポートでは `hasError()` が `true` になります。

## SPIKE との違い

| クラス | 違い |
|---|---|
| `Motor` | `isStalled()` は、回し始めて 0.2 秒たっても 20 度/秒に届かないことで判断する。`hold()` は速度 0 に保つだけで、元の角度に戻ることは保証しない。`setSpeed()` は ±1440 度/秒まで |
| `ColorSensor` | Quad RGB の 4 個のうち 1 個を使う。2 番目の引数で選ぶ（`L2`・`L1`・`R1`・`R2`。省略すると `R1`）。[4 個すべてを使うこともできる](#カラーセンサーを-4-個すべて使う)。RGB は 0〜255。`getAmbient()` は 0 を返し、ライトのメソッドは何もしない。`surface` は使わない |
| `UltrasonicSensor` | 3m 以内に物が無ければ -1。`isPresence()` は `false`。ライトは 8 個あり、1 つの値を 2 個ずつに使う |
| `ForceSensor` | 無い（mBot2 にそのセンサーが無い） |
| `Battery` | `getCurrent()` は 0 |
| `Button` | LEFT・CENTER・RIGHT はジョイスティックの左・押込み・右、Bluetooth は Menu ボタン |
| `Display` | 液晶に 5×5 の画素と文字を描く。負の数にはマイナスを付ける。[液晶の好きな位置に色付きで描くこともできる](#液晶に自由に描く) |
| `IMU` | `getTemperature()` は 0（今の SPIKE の API と同じ）。軸は x が前、y が左、z が上。方位角は上から見て時計回りが正 |
| `Light` | CyberPi の LED 5 個を同じ色にする |
| `Speaker` | 64〜7000Hz。はじめの音量は 50 |
| `Clock` | 差は無い。`get_tim()` は使っていない（[下の注意](#get_tim-の注意)） |

## サーボ

SPIKE の API には無い追加分です。`Servo.h` を読み込みます。

```cpp
static Servo arm(EPort::PORT_S4, 80, 150);		/* このアームは 80〜150 度だけ動ける */

arm.setAngle(100);								/* 100 度へ、サーボの全速で動く */
for (int i = 0; i < 30; i++) {					/* ゆっくり 130 度へ */
	arm.addAngle(1);
	timer.wait(30 * 1000);
}
arm.release();									/* 力を抜く */
```

| メソッド | すること |
|---|---|
| `setAngle(angle)` | 指定した角度へ動かす |
| `addAngle(diff)` | 指令した角度から増減する |
| `getAngle()` | 最後に指令した角度を返す（実際の角度ではない） |
| `release()` | 力を抜いて、手で動かせるようにする |

- **機構が動ける範囲を、コンストラクタに渡してください。** 範囲外の指令は端の角度になります。省略すると 0〜180 度です。動けないところへ力を入れ続けると、発熱して壊れる恐れがあります。
- オブジェクトを作っただけでは動きません。
- 動き終わるのを待たずに戻ります。`release()` を呼ぶまで力を入れ続けます。CyberPi をリセットしても力は抜けません。
- Shield の電源を入れてから一度も指令していないと、`getAngle()` は 0 です。`addAngle()` の前に `setAngle()` を呼んでください。

## カラーセンサーを 4 個すべて使う

SPIKE の API には無い追加分です。2 番目の引数に `ALL` を指定します。

```cpp
static ColorSensor quad(EPort::PORT_MBUILD2, ColorSensor::EChannel::ALL);

ColorSensor::RGB rgb[ColorSensor::NUM_CHANNELS];
quad.getRGB(rgb);								/* rgb[0]=R2、[1]=R1、[2]=L1、[3]=L2 */
int32_t average = quad.getReflection();			/* 4 個の平均 */
```

- **配列を渡すと、4 個の値を受け取ります。** 1 回の通信で読むので、4 個とも同じときの値です。`getRGB()`、`getHSV()`、`getColor()`、`getReflection()` で使えます。順は R2・R1・L1・L2 で、`EChannel` の並びと同じです。
- **1 つの値を返すメソッドは、4 個の RGB 値の平均を使います。** 白と黒の境目では中間の値になります。色を見分けるときは、配列で 1 個ずつ調べてください。
- 配列は、`ALL` 以外で作ったオブジェクトにも渡せます。

### センサー自身の判定を使う

Quad RGB は、白黒と色を自分で判定し、線からのずれも計算します。ライントレースにはこちらが向いています。

```cpp
int32_t offset = quad.getLineOffset();			/* 負なら車体が線の左、正なら右、ほぼ真上なら 0 */

ColorSensor::Values v;
quad.getValues(v);								/* v.intensity[]、v.white[]、v.color[]、v.offset を一度に */
if (v.color[1] == ColorSensor::EColor::RED) {	/* R1 の下が赤 */
	/* … */
}
```

| メソッド | 取得するもの | 配列 | `ALL` で 1 つの値を取ると |
|---|---|---|---|
| `getValues(values)` | 下の 4 つを一度に | — | — |
| `getIntensity()` | 明るさ | 可 | 4 個の平均 |
| `isWhite()` | 白か | 可 | 4 個とも白なら `true` |
| `detectColor()` | 色（`EColor`） | 可 | 4 個とも同じ色ならその色、違えば `UNKNOWN` |
| `getLineOffset()` | 線からのずれ | — | どのオブジェクトでも同じ |
| `getEvmValue(value)`、`getReflectValue(value)` | 純正ドライバにある値。**意味は不明** | 配列だけ | — |

> **注意**: `getEvmValue()` と `getReflectValue()` を呼ぶと、その後の約 0.5 秒までの間、ほかの値が実際よりずっと小さく（白い面の明るさ 243 が 14 など）、
> 白が黒と読めることがありました。センサーの中で測り方が切り替わるためとみられます。ライントレースの途中では使わないでください。

`getColorName(color)` で、色の 3 文字の名前（`"red"` など）が得られます。
`getColor()` は SPIKE と同じ方法で RGB 値から色を選び、`detectColor()` はセンサーの判定を使います。結果は一致しないことがあります。

### センサーの設定と自動送信

| メソッド | すること |
|---|---|
| `calibrate()` | 校正する。**判定の基準を書き換え、元に戻せません。4 個とも白い紙の上に置いて呼びます** |
| `study()` | 線と背景を学習するとみられる。**判定の基準を書き換えるとみられ、動作は確かめていません** |
| `setLightColor(value)`、`setRGBLightColor(value)` | 照明を設定する。値の意味は不明で、動作は確かめていません |
| `setReport(item, mode, period_ms)` | 値を自動で送らせる。終わりに `EReportMode::OFF` を設定する |
| `receiveReport(values, timeout_ms)` | 自動で送られた値を受け取る |

自動送信の値は、ほかのクラスが Shield やセンサーから値を読んでいる間に届くと失われます。モータや超音波センサーも使うプログラムでは、`getValues()` で読むほうが確実です。

## 液晶に自由に描く

SPIKE の API には無い追加分です。C 言語 API の `cyberpi_lcd.h` と同じことを、`Display` のメソッドでできます。

```cpp
static Display display;

display.fillRect(0, 0, Display::WIDTH, Display::HEIGHT, Display::rgb(0, 0, 64));	/* 全体を紺色に */
display.drawText(0, 0, "Hello", Display::rgb(255, 255, 0));						/* 黄色の文字、背景は黒 */
display.drawImage(40, 40, 48, 48, pixels);											/* rgb() の色を 48×48 個 */
```

| メソッド | 描くもの | C 言語 API |
|---|---|---|
| `fillRect(x, y, w, h, color)` | 1 色の矩形 | `cyberpi_lcd_fill` |
| `drawImage(x, y, w, h, pixels)` | 画像 | `cyberpi_lcd_image` |
| `drawText(x, y, text, fg, bg)` | 1 行の文字列（1 文字は 6×8 画素） | `cyberpi_lcd_text` |
| `drawText(x, y, cells, cols, rows, fg, bg)` | 格子に並べた文字 | `cyberpi_lcd_text` |
| `rgb(r, g, b)` | （色を作る） | 無い |

- 液晶は 128×128 画素で、左上が (0, 0) です。はみ出すものは、何も描かずに `false` を返します。
- `setOrientation()` の向きに従います。向きを変えても、すでに描いたものは回りません。
- これらで描いた後に `setImage()`、`showNumber()`、`off()` などを呼ぶと、はじめに液晶全体を消します。

## C 言語 API と一緒に使う

DC モータ、LED テープ、マイクなどのクラスはありません。`cyberpi.h` の `cyberpi::Lock` で排他してから、C 言語 API を呼びます。

```cpp
#include "cyberpi.h"

/* 30rpm で 1 秒進む。Shield が自分で止める */
void goForward()
{
	cyberpi::Lock	lock(cyberpi::EBus::MBOT2);		/* mbot2_ の関数。cyberpi_ の関数なら EBus::HUB */
	mbot2_drive(cyberpi::getShield(), 30, 30, 1000U);
}
```

## get_tim() の注意

2 つのプロセッサから時刻を読むと、`get_tim()` のシステム時刻が 2^32µs（約 72 分）ずつ先へ飛ぶことがあります。
プロセッサ間の時刻に 1µs 未満のずれが残り、カーネルがわずかな逆行を 32 ビットの一周と見なすためです。両方のプロセッサから 5 秒読み続けると、約 143 万回のうち 125 万回で飛びました。

この API の時刻は `fch_hrt()` から作っていて、同じ条件で 1 回も飛びませんでした。時間を測るときは、`get_tim()` ではなく `Clock` を使ってください。

## 説明書を作る（doxygen）

```
bash scripts/gen_cyberpi_api_docs.sh        # C 言語と C++ の、英語と日本語
bash scripts/gen_cyberpi_api_docs.sh ja     # 日本語だけ
```

C++ 版は `build/cyberpi_cpp_api_docs/en/index.html` と `build/cyberpi_cpp_api_docs/ja/index.html` です。コメントの書き方は [C 言語 API](cyberpi-api.md#関数の説明書を作るdoxygen) と同じで、`@hosttested`（ホスト単体テストだけで確認）が加わります。

## 確認アプリ

preset `seam-lx6-cyberpi-cpp` は、USB シリアル（115200bps）から C++ API を 1 つずつ試すアプリです。

組み方と書込みは[ビルドと書込み](#ビルドと書込み)にあります。

- 起動すると、停止を送ってから値を読むだけで、何も動かしません。
- `help` で命令の一覧が出ます。例：`info`、`speed 90 90 1000 0`、`color`、`heading 5000`、`text Hello`。
- **`power` と `speed` は車輪が回ります。車体を浮かせるか、広い床で試してください。** 指定した時間（最長 3 秒）の後に止まります。`hold` を選ぶと、その後 3.5 秒は止まったまま力が入ります。

## 確かめた範囲

確認は 2026-12-30〜31 に、同じ 1 台で行いました。メソッドごとの範囲は、ヘッダと説明書に書いてあります。

| 対象 | 方法 | 結果 |
|---|---|---|
| 起動処理、装置の検出、グローバルなオブジェクトの生成 | 実機 | 動いた |
| 電池電圧、距離、色、加速度・角速度の読出し | 実機 | 読めた |
| モータの前進・後退、左右で違う速度、`stop()`・`brake()`・`hold()`、パワーの制限（100 度/秒・パワー 20 まで、1 秒ずつ） | 実機（車輪を浮かせ、読み出した角度で確認） | 指令どおり。止め方による差は見られなかった |
| サーボの角度の指令・増減・範囲の制限・力の解放 | 実機（S3・S4 のロボットアーム、目と読み出した指令値で確認） | 指令どおり |
| カラーセンサー 4 個の同時読取りと平均 | 実機（灰色に見える面の上） | 平均は 4 個の値から計算したものと一致 |
| センサー自身の判定（明るさ・白黒・色） | 実機（白い紙の黒線の上） | 両端の L2・R2 が白、中央の L1・R1 が黒。まとめ読みと 1 つずつの読取りが一致 |
| 線からのずれ | 実機（線の真上、左、右に手で置いた） | 真上で 0、左で約 -200、右で約 +100。自動送信でも同じ値。右へ少しずれただけで L1・R1 が両方とも黒の間は 0 |
| 自動送信（全 5 項目、100ms ごとに 2 秒） | 実機 | どの項目も 21 回届き、止めた後の 0.5 秒は 0 回 |
| デモ sample_cpp5 の走行（線を追う、ボタンで止まる、持ち上げると止まる、止まった後にまた始める） | 実機（床の上、目で確認） | 動いた |
| デモ sample_cpp5（左右の速度の向きと大きさ、自分で止まる条件、やり直し） | ホスト単体テスト | PASS |
| 校正・学習・照明の命令、センサー自身の判定の計算 | ホスト単体テスト | PASS |
| 液晶に自由に描く（矩形、画像、文字、文字の格子） | 実機（普通の向き、目で確認） | 正しく出た。全体の塗りつぶしは約 16ms、48×48 の画像は約 4ms |
| 同上、4 つの向き | 実機（エラーなく送れたことだけ）とホスト単体テスト | どの向きでも同じ絵になる（ホスト） |
| ボタン 4 つ | 実機（1 つずつ押した） | 正しく読めた |
| 方位角 | 実機（机の上で手で右へ 90 度回し、元に戻した） | 90.7 度、戻して 0.7 度。その後、置いたままの約 2 分半で 2.3 度まで増えた |
| `Clock` の飛びと逆行（両方のプロセッサから 5 秒読み続ける、2 回） | 実機 | 0 回 |
| 2 つのプロセッサから同時に使う（5 秒） | 実機 | 読み書きの失敗 0 回 |
| 画面の数字・文字・スクロール・5×5 の模様、LED の赤・緑・青、440Hz と 880Hz の音 | 実機（目と耳で確認） | 正しく出た |
| モータの符号・単位・制限・ストールの判断、色の判定、画面の向き、方位角の計算、`new` と `delete` など | ホスト単体テスト（`test_cyberpi_cpp.cpp`） | PASS |

**未確認**: デモ sample_cpp5 が線の途切れやセンサーの応答なしで止まること、`ColorSensor` の `calibrate()`（C 言語 API では確認済み）・`study()`・照明の命令・`EReportMode::CHANGE`、S1・S2 のサーボ、ストールしたときの `isStalled()`、`hold()` の保つ力、画面の向きの変更・1 画素の点灯・消去の見た目、音量の違い。
