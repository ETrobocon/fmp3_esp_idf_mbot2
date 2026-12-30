/**
 * @file
 * \~english
 * @brief Ultrasonic sensor and Quad RGB (line follower) sensor of the mBot2.
 * \~japanese
 * @brief mBot2 の超音波センサーと Quad RGB（ライントレース）センサー
 */
#ifndef MBOT2_SENSOR_H
#define MBOT2_SENSOR_H

#include "mbot2_dev.h"

/**
 * \~english  @defgroup mbot2_ultrasonic Ultrasonic sensor
 * \~japanese @defgroup mbot2_ultrasonic 超音波センサー
 * \~
 * @ingroup mbot2
 * \~
 * @{
 */

/** \~english  @brief Largest distance (mm). Also returned when the distance cannot be measured.
 *  \~japanese @brief 距離の最大（mm）。測れないときもこの値が返る */
#define MBOT2_ULTRASONIC_MAX_MM	3000
/** \~english  @brief Number of LEDs.
 *  \~japanese @brief LED の個数 */
#define MBOT2_ULTRASONIC_LEDS	8
/** \~english  @brief Largest brightness of the LEDs.
 *  \~japanese @brief LED の明るさの最大 */
#define MBOT2_ULTRASONIC_LED_MAX	100

/**
 * \~english
 * @brief Find the sensor.
 *
 * Normally use mbot2_ultrasonic_init(), which also restarts it.
 *
 * @param[out] us         Sensor found.
 * @param[in] timeout_ms Longest time to search (ms).
 * @retval true  The device was found.
 * @retval false Not found. `bus` of the handle becomes negative.
 * \~japanese
 * @brief センサーを探す
 *
 * ふつうは，再起動も行う mbot2_ultrasonic_init() を使う。
 *
 * @param[out] us         見つけたセンサー
 * @param[in] timeout_ms 探す時間の上限（ms）
 * @retval true  見つかった。
 * @retval false 見つからなかった。`bus` は負になる。
 * \~
 * @hwtested
 */
extern bool	mbot2_ultrasonic_probe(mbot2_dev_t *us, uint32_t timeout_ms);

/**
 * \~english
 * @brief Find the sensor, restart it and make it ready.
 *
 * Once on the unit tested, the sensor kept returning #MBOT2_ULTRASONIC_MAX_MM although something was in front of it and communication worked. The cause is unknown. This restart brought the measurement back.
 *
 * @param[out] us         Sensor found.
 * @param[in] timeout_ms Longest time for each of the two searches, before and after the restart (ms).
 * @retval true  The device was found.
 * @retval false Not found. `bus` of the handle becomes negative.
 * \~japanese
 * @brief センサーを探し，再起動させてから使えるようにする
 *
 * 通信はできるのに，前に物があっても #MBOT2_ULTRASONIC_MAX_MM を返し続ける状態になることがあり（実機で 1 回。原因は未特定），この再起動で測定が戻った。
 *
 * @param[out] us         見つけたセンサー
 * @param[in] timeout_ms 再起動の前と後に探す時間の，それぞれの上限（ms）
 * @retval true  見つかった。
 * @retval false 見つからなかった。`bus` は負になる。
 * \~
 * @hwtested
 */
extern bool	mbot2_ultrasonic_init(mbot2_dev_t *us, uint32_t timeout_ms);

/**
 * \~english
 * @brief Read the distance.
 *
 * @param[in] us Sensor found by mbot2_ultrasonic_init().
 * @param[out] mm Distance (mm). #MBOT2_ULTRASONIC_MAX_MM if it cannot be measured.
 * @retval true  A valid reply arrived and the result was stored.
 * @retval false No valid reply within #MBOT2_REPLY_MS, an argument is out of range, or the device has not been found. The result is left unchanged.
 * \~japanese
 * @brief 距離を読む
 *
 * @param[in] us mbot2_ultrasonic_init() で見つけたセンサー
 * @param[out] mm 距離（mm）。測れないときは #MBOT2_ULTRASONIC_MAX_MM
 * @retval true  正しい応答が届き，結果を書き込んだ。
 * @retval false #MBOT2_REPLY_MS 以内に正しい応答がないか，引数が範囲外か，装置が見つかっていない。結果は書き換えない。
 * \~
 * @hwtested
 */
extern bool	mbot2_ultrasonic_mm(const mbot2_dev_t *us, int32_t *mm);

/**
 * \~english
 * @brief Set the brightness of the eight LEDs.
 *
 * Which element belongs to which LED has not been confirmed.
 *
 * @param[in] us  Sensor found by mbot2_ultrasonic_init().
 * @param[in] val Brightness of each LED, 0 to #MBOT2_ULTRASONIC_LED_MAX.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 *
 * @hwlimited The values read back changed as commanded.
 * \~japanese
 * @brief LED 8 個の明るさを設定する
 *
 * 並びと実際の位置の対応は未確認。
 *
 * @param[in] us  mbot2_ultrasonic_init() で見つけたセンサー
 * @param[in] val 各 LED の明るさ（0〜 #MBOT2_ULTRASONIC_LED_MAX ）
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 *
 * @hwlimited 読み出した値が指令どおりに変わったことだけを確かめた。
 */
extern bool	mbot2_ultrasonic_led_set(const mbot2_dev_t *us, const uint8_t val[MBOT2_ULTRASONIC_LEDS]);

/**
 * \~english
 * @brief Change the brightness of the eight LEDs relative to the current one.
 *
 * @param[in] us   Sensor found by mbot2_ultrasonic_init().
 * @param[in] diff Change for each LED, -#MBOT2_ULTRASONIC_LED_MAX to #MBOT2_ULTRASONIC_LED_MAX.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 *
 * @hwlimited The values read back changed as commanded.
 * \~japanese
 * @brief LED 8 個の明るさを増減する
 *
 * @param[in] us   mbot2_ultrasonic_init() で見つけたセンサー
 * @param[in] diff 各 LED の増減（ -#MBOT2_ULTRASONIC_LED_MAX 〜 #MBOT2_ULTRASONIC_LED_MAX ）
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 *
 * @hwlimited 読み出した値が指令どおりに変わったことだけを確かめた。
 */
extern bool	mbot2_ultrasonic_led_add(const mbot2_dev_t *us, const int8_t diff[MBOT2_ULTRASONIC_LEDS]);

/**
 * \~english
 * @brief Read the brightness of the eight LEDs.
 *
 * @param[in] us  Sensor found by mbot2_ultrasonic_init().
 * @param[out] val Brightness of each LED, 0 to #MBOT2_ULTRASONIC_LED_MAX.
 * @retval true  A valid reply arrived and the result was stored.
 * @retval false No valid reply within #MBOT2_REPLY_MS, an argument is out of range, or the device has not been found. The result is left unchanged.
 * \~japanese
 * @brief LED 8 個の明るさを読む
 *
 * @param[in] us  mbot2_ultrasonic_init() で見つけたセンサー
 * @param[out] val 各 LED の明るさ（0〜 #MBOT2_ULTRASONIC_LED_MAX ）
 * @retval true  正しい応答が届き，結果を書き込んだ。
 * @retval false #MBOT2_REPLY_MS 以内に正しい応答がないか，引数が範囲外か，装置が見つかっていない。結果は書き換えない。
 * \~
 * @hwtested
 */
extern bool	mbot2_ultrasonic_led_get(const mbot2_dev_t *us, uint8_t val[MBOT2_ULTRASONIC_LEDS]);

/**
 * \~english
 * @brief Set automatic reports of the distance.
 *
 * Receive them with mbot2_dev_receive() and turn them into values with mbot2_ultrasonic_decode().
 *
 * @param[in] us        Sensor found by mbot2_ultrasonic_init().
 * @param[in] mode      #MBOT2_REPORT_OFF, #MBOT2_REPORT_CHANGE or #MBOT2_REPORT_PERIOD.
 * @param[in] period_ms Interval (ms), #MBOT2_REPORT_MS_MIN to #MBOT2_REPORT_MS_MAX. Needed for every mode.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 *
 * @hwlimited Only #MBOT2_REPORT_OFF and #MBOT2_REPORT_PERIOD.
 * \~japanese
 * @brief 距離の自動送信を設定する
 *
 * mbot2_dev_receive() で受け， mbot2_ultrasonic_decode() で値にする。
 *
 * @param[in] us        mbot2_ultrasonic_init() で見つけたセンサー
 * @param[in] mode      #MBOT2_REPORT_OFF, #MBOT2_REPORT_CHANGE, #MBOT2_REPORT_PERIOD のどれか
 * @param[in] period_ms 間隔（ms）。 #MBOT2_REPORT_MS_MIN 〜 #MBOT2_REPORT_MS_MAX （どの mode でも範囲内の値が要る）
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 *
 * @hwlimited 確かめたのは #MBOT2_REPORT_OFF と #MBOT2_REPORT_PERIOD だけ。
 */
extern bool	mbot2_ultrasonic_report(const mbot2_dev_t *us, int mode, uint32_t period_ms);

/**
 * \~english
 * @brief Get the distance from an automatic report.
 *
 * @param[in] msg Message from mbot2_dev_receive().
 * @param[out] mm  Distance (mm).
 * @retval true  The distance was stored.
 * @retval false The message is not a distance. @p mm is left unchanged.
 * \~japanese
 * @brief 自動送信で届いた距離を取り出す
 *
 * @param[in] msg mbot2_dev_receive() で取り出したもの
 * @param[out] mm  距離（mm）
 * @retval true  距離を取り出した。
 * @retval false 距離ではない。@p mm は書き換えない。
 * \~
 * @hwtested
 */
extern bool	mbot2_ultrasonic_decode(const mbot2_msg_t *msg, int32_t *mm);

/** @} */

/**
 * \~english  @defgroup mbot2_quad Quad RGB sensor
 * \~japanese @defgroup mbot2_quad Quad RGB センサー
 * \~
 * @ingroup mbot2
 * \~english
 * The array index is 0 = R2, 1 = R1, 2 = L1, 3 = L2, as in the official driver.
 * \~japanese
 * 配列の添字は 0=R2，1=R1，2=L1，3=L2（純正ドライバの対応）。
 * \~
 * @{
 */

/** \~english  @brief Number of sensors in the unit.
 *  \~japanese @brief センサーの個数 */
#define MBOT2_QUAD_CH			4

/** \~english  @brief Values of the Quad RGB sensor.
 *  \~japanese @brief Quad RGB センサーの値 */
typedef struct {
	/** \~english  @brief Brightness.
	 *  \~japanese @brief 明るさ */
	uint16_t	intensity[MBOT2_QUAD_CH];
	/** \~english  @brief 1: white, 0: black.
	 *  \~japanese @brief 1: 白，0: 黒 */
	uint8_t		white[MBOT2_QUAD_CH];
	/** \~english  @brief Color number. See mbot2_quad_color_name().
	 *  \~japanese @brief 色番号。 mbot2_quad_color_name() を参照 */
	uint8_t		color[MBOT2_QUAD_CH];
	/** \~english  @brief Offset of the car from a black line on white. Negative when the car is to the left, positive when it is to the right.
	 *  \~japanese @brief 白地の黒線からの車体のずれ。左へずれると負，右へずれると正 */
	int32_t		offset;
} mbot2_quad_t;

/**
 * \~english
 * @brief Find the sensor.
 *
 * @param[out] q          Sensor found.
 * @param[in] timeout_ms Longest time to search (ms).
 * @retval true  The device was found.
 * @retval false Not found. `bus` of the handle becomes negative.
 * \~japanese
 * @brief センサーを探す
 *
 * @param[out] q          見つけたセンサー
 * @param[in] timeout_ms 探す時間の上限（ms）
 * @retval true  見つかった。
 * @retval false 見つからなかった。`bus` は負になる。
 * \~
 * @hwtested
 */
extern bool	mbot2_quad_probe(mbot2_dev_t *q, uint32_t timeout_ms);

/**
 * \~english
 * @brief Read the brightness, black/white, color and offset at once.
 *
 * @param[in] q   Sensor found by mbot2_quad_probe().
 * @param[out] val Values read.
 * @retval true  A valid reply arrived and the result was stored.
 * @retval false No valid reply within #MBOT2_REPLY_MS, an argument is out of range, or the device has not been found. The result is left unchanged.
 * \~japanese
 * @brief 明るさ・白黒・色・ずれをまとめて読む
 *
 * @param[in] q   mbot2_quad_probe() で見つけたセンサー
 * @param[out] val 読んだ値
 * @retval true  正しい応答が届き，結果を書き込んだ。
 * @retval false #MBOT2_REPLY_MS 以内に正しい応答がないか，引数が範囲外か，装置が見つかっていない。結果は書き換えない。
 * \~
 * @hwtested
 */
extern bool	mbot2_quad_read(const mbot2_dev_t *q, mbot2_quad_t *val);

/**
 * \~english
 * @brief Read the brightness.
 *
 * @param[in] q   Sensor found by mbot2_quad_probe().
 * @param[out] val Brightness of each sensor.
 * @retval true  A valid reply arrived and the result was stored.
 * @retval false No valid reply within #MBOT2_REPLY_MS, an argument is out of range, or the device has not been found. The result is left unchanged.
 * \~japanese
 * @brief 明るさを読む
 *
 * @param[in] q   mbot2_quad_probe() で見つけたセンサー
 * @param[out] val 各センサーの明るさ
 * @retval true  正しい応答が届き，結果を書き込んだ。
 * @retval false #MBOT2_REPLY_MS 以内に正しい応答がないか，引数が範囲外か，装置が見つかっていない。結果は書き換えない。
 * \~
 * @hwtested
 */
extern bool	mbot2_quad_intensity(const mbot2_dev_t *q, uint16_t val[MBOT2_QUAD_CH]);

/**
 * \~english
 * @brief Read black or white.
 *
 * @param[in] q   Sensor found by mbot2_quad_probe().
 * @param[out] val 1: white, 0: black.
 * @retval true  A valid reply arrived and the result was stored.
 * @retval false No valid reply within #MBOT2_REPLY_MS, an argument is out of range, or the device has not been found. The result is left unchanged.
 * \~japanese
 * @brief 白黒を読む
 *
 * @param[in] q   mbot2_quad_probe() で見つけたセンサー
 * @param[out] val 1: 白，0: 黒
 * @retval true  正しい応答が届き，結果を書き込んだ。
 * @retval false #MBOT2_REPLY_MS 以内に正しい応答がないか，引数が範囲外か，装置が見つかっていない。結果は書き換えない。
 * \~
 * @hwtested
 */
extern bool	mbot2_quad_white(const mbot2_dev_t *q, uint8_t val[MBOT2_QUAD_CH]);

/**
 * \~english
 * @brief Read the offset from the line.
 *
 * @param[in] q      Sensor found by mbot2_quad_probe().
 * @param[out] offset Offset of the car. Negative: to the left of the line. Positive: to the right.
 * @retval true  A valid reply arrived and the result was stored.
 * @retval false No valid reply within #MBOT2_REPLY_MS, an argument is out of range, or the device has not been found. The result is left unchanged.
 * \~japanese
 * @brief 線からのずれを読む
 *
 * @param[in] q      mbot2_quad_probe() で見つけたセンサー
 * @param[out] offset 車体のずれ。左へずれると負，右へずれると正
 * @retval true  正しい応答が届き，結果を書き込んだ。
 * @retval false #MBOT2_REPLY_MS 以内に正しい応答がないか，引数が範囲外か，装置が見つかっていない。結果は書き換えない。
 * \~
 * @hwtested
 */
extern bool	mbot2_quad_offset(const mbot2_dev_t *q, int32_t *offset);

/**
 * \~english
 * @brief Read the color numbers.
 *
 * @param[in] q   Sensor found by mbot2_quad_probe().
 * @param[out] val Color number of each sensor. See mbot2_quad_color_name().
 * @retval true  A valid reply arrived and the result was stored.
 * @retval false No valid reply within #MBOT2_REPLY_MS, an argument is out of range, or the device has not been found. The result is left unchanged.
 * \~japanese
 * @brief 色番号を読む
 *
 * @param[in] q   mbot2_quad_probe() で見つけたセンサー
 * @param[out] val 各センサーの色番号。 mbot2_quad_color_name() を参照
 * @retval true  正しい応答が届き，結果を書き込んだ。
 * @retval false #MBOT2_REPLY_MS 以内に正しい応答がないか，引数が範囲外か，装置が見つかっていない。結果は書き換えない。
 * \~
 * @hwtested
 */
extern bool	mbot2_quad_color(const mbot2_dev_t *q, uint8_t val[MBOT2_QUAD_CH]);

/**
 * \~english
 * @brief Read the RGB values.
 *
 * @param[in] q   Sensor found by mbot2_quad_probe().
 * @param[out] rgb `rgb[sensor][0]` is red, `[1]` green and `[2]` blue, each 0 to 255.
 * @retval true  A valid reply arrived and the result was stored.
 * @retval false No valid reply within #MBOT2_REPLY_MS, an argument is out of range, or the device has not been found. The result is left unchanged.
 * \~japanese
 * @brief RGB の値を読む
 *
 * @param[in] q   mbot2_quad_probe() で見つけたセンサー
 * @param[out] rgb `rgb[添字][0]` が赤，`[1]` が緑，`[2]` が青（0〜255）
 * @retval true  正しい応答が届き，結果を書き込んだ。
 * @retval false #MBOT2_REPLY_MS 以内に正しい応答がないか，引数が範囲外か，装置が見つかっていない。結果は書き換えない。
 * \~
 * @hwtested
 */
extern bool	mbot2_quad_rgb(const mbot2_dev_t *q, uint16_t rgb[MBOT2_QUAD_CH][3]);

/**
 * \~english
 * @brief Read the values of `get_evm_value`.
 *
 * @param[in] q   Sensor found by mbot2_quad_probe().
 * @param[out] val Value of each sensor. The meaning is unknown.
 * @retval true  A valid reply arrived and the result was stored.
 * @retval false No valid reply within #MBOT2_REPLY_MS, an argument is out of range, or the device has not been found. The result is left unchanged.
 *
 * @warning For up to about 0.5 s after this call, the other values can be read much smaller than they are, and white as black.
 *
 * @hwlimited Only that a reply arrives.
 * \~japanese
 * @brief `get_evm_value` の値を読む
 *
 * @param[in] q   mbot2_quad_probe() で見つけたセンサー
 * @param[out] val 各センサーの値。意味は不明
 * @retval true  正しい応答が届き，結果を書き込んだ。
 * @retval false #MBOT2_REPLY_MS 以内に正しい応答がないか，引数が範囲外か，装置が見つかっていない。結果は書き換えない。
 *
 * @warning 呼んだ後の約 0.5 秒までの間，ほかの値が実際よりずっと小さく，白が黒と読めることがある。
 *
 * @hwlimited 応答があることだけを確かめた。
 */
extern bool	mbot2_quad_evm(const mbot2_dev_t *q, uint16_t val[MBOT2_QUAD_CH]);

/**
 * \~english
 * @brief Read the values of `get_reflect_value`.
 *
 * @param[in] q   Sensor found by mbot2_quad_probe().
 * @param[out] val Value of each sensor. The meaning is unknown.
 * @retval true  A valid reply arrived and the result was stored.
 * @retval false No valid reply within #MBOT2_REPLY_MS, an argument is out of range, or the device has not been found. The result is left unchanged.
 *
 * @warning For up to about 0.5 s after this call, the other values can be read much smaller than they are, and white as black.
 *
 * @hwlimited Only that a reply arrives.
 * \~japanese
 * @brief `get_reflect_value` の値を読む
 *
 * @param[in] q   mbot2_quad_probe() で見つけたセンサー
 * @param[out] val 各センサーの値。意味は不明
 * @retval true  正しい応答が届き，結果を書き込んだ。
 * @retval false #MBOT2_REPLY_MS 以内に正しい応答がないか，引数が範囲外か，装置が見つかっていない。結果は書き換えない。
 *
 * @warning 呼んだ後の約 0.5 秒までの間，ほかの値が実際よりずっと小さく，白が黒と読めることがある。
 *
 * @hwlimited 応答があることだけを確かめた。
 */
extern bool	mbot2_quad_reflect(const mbot2_dev_t *q, uint16_t val[MBOT2_QUAD_CH]);

/**
 * \~english
 * @brief Get the name of a color number.
 *
 * | Number | Name | Color |
 * |---|---|---|
 * | 0 | wht | white |
 * | 1 | pur | purple |
 * | 2 | red | red |
 * | 3 | org | orange |
 * | 4 | yel | yellow |
 * | 5 | grn | green |
 * | 6 | cyn | cyan |
 * | 7 | blu | blue |
 * | 8 | pnk | pink |
 * | 9 | blk | black |
 *
 * @param[in] color Color number (constants of the official driver).
 * @return Name of three letters. `"???"` if out of range.
 * \~japanese
 * @brief 色番号の名前を得る
 *
 * | 番号 | 名前 | 色 |
 * |---|---|---|
 * | 0 | wht | 白 |
 * | 1 | pur | 紫 |
 * | 2 | red | 赤 |
 * | 3 | org | 橙 |
 * | 4 | yel | 黄 |
 * | 5 | grn | 緑 |
 * | 6 | cyn | シアン |
 * | 7 | blu | 青 |
 * | 8 | pnk | 桃 |
 * | 9 | blk | 黒 |
 *
 * @param[in] color 色番号（純正ドライバの定数）
 * @return 3 文字の名前。範囲外は `"???"`
 * \~
 * @hwtested
 */
extern const char	*mbot2_quad_color_name(uint8_t color);

/**
 * \~english
 * @brief Calibrate the sensor on white.
 *
 * @param[in] q Sensor found by mbot2_quad_probe().
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 * @warning This rewrites the reference values the sensor uses for its decisions. No command to restore them has been found. Call it with all four sensors over white paper.
 * \~japanese
 * @brief 白でセンサーを校正する
 *
 * @param[in] q mbot2_quad_probe() で見つけたセンサー
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 * @warning センサーの判定の基準を書き換える。元に戻す命令は見つかっていない。4 個とも白い紙の上にある状態で呼ぶこと。
 * \~
 * @hwtested
 */
extern bool	mbot2_quad_calibrate(const mbot2_dev_t *q);

/**
 * \~english
 * @brief Learn the line and the background (as far as the analysis shows).
 *
 * @param[in] q Sensor found by mbot2_quad_probe().
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 * @warning This seems to rewrite the reference values the sensor uses for its decisions. No command to restore them has been found.
 * \~japanese
 * @brief 線と背景を学習する（解析からの推定）
 *
 * @param[in] q mbot2_quad_probe() で見つけたセンサー
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 * @warning センサーの判定の基準を書き換えるとみられる。元に戻す命令は見つかっていない。
 * \~
 * @untested
 */
extern bool	mbot2_quad_study(const mbot2_dev_t *q);

/**
 * \~english
 * @brief Set the lighting (command 0x10).
 *
 * @param[in] q   Sensor found by mbot2_quad_probe().
 * @param[in] val 0 to 127. The meaning of the values is unknown.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 * \~japanese
 * @brief 照明を設定する（命令 0x10）
 *
 * @param[in] q   mbot2_quad_probe() で見つけたセンサー
 * @param[in] val 0〜127。値の意味は不明
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 * \~
 * @untested
 */
extern bool	mbot2_quad_light_color(const mbot2_dev_t *q, int val);

/**
 * \~english
 * @brief Set the lighting for reading RGB (command 0x11).
 *
 * @param[in] q   Sensor found by mbot2_quad_probe().
 * @param[in] val 0 to 127. The meaning of the values is unknown.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 * \~japanese
 * @brief RGB の読取りに使う照明を設定する（命令 0x11）
 *
 * @param[in] q   mbot2_quad_probe() で見つけたセンサー
 * @param[in] val 0〜127。値の意味は不明
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 * \~
 * @untested
 */
extern bool	mbot2_quad_rgb_color(const mbot2_dev_t *q, int val);

/** \~english  @brief Items that mbot2_quad_report() can report.
 *  \~japanese @brief mbot2_quad_report() で送らせる項目 */
typedef enum {
	/** \~english  @brief Brightness, black/white, offset and color together.
	 *  \~japanese @brief 明るさ・白黒・ずれ・色をまとめて */
	MBOT2_QUAD_REPORT_ALL = 0x7B,
	/** \~english  @brief Color numbers.
	 *  \~japanese @brief 色番号 */
	MBOT2_QUAD_REPORT_COLOR = 0x7C,
	/** \~english  @brief Offset from the line.
	 *  \~japanese @brief 線からのずれ */
	MBOT2_QUAD_REPORT_OFFSET = 0x7D,
	/** \~english  @brief Black or white.
	 *  \~japanese @brief 白黒 */
	MBOT2_QUAD_REPORT_WHITE = 0x7E,
	/** \~english  @brief Brightness.
	 *  \~japanese @brief 明るさ */
	MBOT2_QUAD_REPORT_INTENSITY = 0x7F
} mbot2_quad_report_t;

/**
 * \~english
 * @brief Set automatic reports of one item.
 *
 * Receive them with mbot2_dev_receive() and turn them into values with mbot2_quad_decode().
 *
 * @param[in] q         Sensor found by mbot2_quad_probe().
 * @param[in] item      Item to report.
 * @param[in] mode      #MBOT2_REPORT_OFF, #MBOT2_REPORT_CHANGE or #MBOT2_REPORT_PERIOD.
 * @param[in] period_ms Interval (ms), #MBOT2_REPORT_MS_MIN to #MBOT2_REPORT_MS_MAX. Needed for every mode.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 *
 * @hwlimited Only #MBOT2_REPORT_OFF and #MBOT2_REPORT_PERIOD.
 * \~japanese
 * @brief 1 つの項目の自動送信を設定する
 *
 * mbot2_dev_receive() で受け， mbot2_quad_decode() で値にする。
 *
 * @param[in] q         mbot2_quad_probe() で見つけたセンサー
 * @param[in] item      送らせる項目
 * @param[in] mode      #MBOT2_REPORT_OFF, #MBOT2_REPORT_CHANGE, #MBOT2_REPORT_PERIOD のどれか
 * @param[in] period_ms 間隔（ms）。 #MBOT2_REPORT_MS_MIN 〜 #MBOT2_REPORT_MS_MAX （どの mode でも範囲内の値が要る）
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 *
 * @hwlimited 確かめたのは #MBOT2_REPORT_OFF と #MBOT2_REPORT_PERIOD だけ。
 */
extern bool	mbot2_quad_report(const mbot2_dev_t *q, mbot2_quad_report_t item, int mode, uint32_t period_ms);

/**
 * \~english
 * @brief Get the values from an automatic report.
 *
 * @param[in] msg Message from mbot2_dev_receive().
 * @param[in,out] val Only the items that arrived are written.
 * @retval true  Values were stored.
 * @retval false The message is not a value of the Quad RGB sensor. @p val is left unchanged.
 * \~japanese
 * @brief 自動送信で届いた値を取り出す
 *
 * @param[in] msg mbot2_dev_receive() で取り出したもの
 * @param[in,out] val 届いた項目だけを書き換える
 * @retval true  値を取り出した。
 * @retval false Quad RGB センサーの値ではない。@p val は書き換えない。
 * \~
 * @hwtested
 */
extern bool	mbot2_quad_decode(const mbot2_msg_t *msg, mbot2_quad_t *val);

/** @} */

#endif /* MBOT2_SENSOR_H */
