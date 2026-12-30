/**
 * @file
 * \~english
 * @brief Functions common to the mBot2 Shield and the mBuild devices: finding devices, sending commands, queries and common commands.
 * \~japanese
 * @brief mBot2 Shield と mBuild 装置に共通の部分（装置の検出，命令の送信，問い合わせ，汎用命令）
 */
#ifndef MBOT2_DEV_H
#define MBOT2_DEV_H

#include <stdbool.h>
#include <stdint.h>
#include "neurons.h"

/**
 * \~english  @defgroup mbot2_dev Common to all devices
 * \~japanese @defgroup mbot2_dev 装置に共通の機能
 * \~
 * @ingroup mbot2
 * \~english
 * The commands of the Shield are in mbot2_shield.h and those of the sensors in mbot2_sensor.h.
 * Use mbot2_dev_send() and mbot2_dev_query() for devices or commands not covered there.
 *
 * No locking is done. Only one task may call the `mbot2_` functions.
 * \~japanese
 * Shield の命令は mbot2_shield.h，センサーの命令は mbot2_sensor.h にある。
 * mbot2_dev_send() と mbot2_dev_query() は，それらに無い装置や命令を使うときのためのもの。
 *
 * 排他をしない。`mbot2_` で始まる関数を呼ぶタスクは 1 つだけにすること。
 * \~
 * @{
 */

/** \~english  @brief Longest time to wait for a reply (ms).
 *  \~japanese @brief 応答を待つ時間の上限（ms） */
#define MBOT2_REPLY_MS		50U

/** \~english  @brief Kind of device: mBot2 Shield.
 *  \~japanese @brief 装置の種類: mBot2 Shield */
#define MBOT2_KIND_SHIELD		0x6707U
/** \~english  @brief Kind of device: ultrasonic sensor.
 *  \~japanese @brief 装置の種類: 超音波センサー */
#define MBOT2_KIND_ULTRASONIC	0x630FU
/** \~english  @brief Kind of device: Quad RGB sensor.
 *  \~japanese @brief 装置の種類: Quad RGB センサー */
#define MBOT2_KIND_QUAD			0x6320U

/** \~english  @brief Handle of a device. Initialize it with `{ -1, 0U }`.
 *  \~japanese @brief 装置を指す値。`{ -1, 0U }` で初期化する */
typedef struct {
	/** \~english  @brief Bus number. Negative: not found.
	 *  \~japanese @brief バスの番号。負: 見つかっていない */
	int		bus;
	/** \~english  @brief Device ID on the bus.
	 *  \~japanese @brief バスの上での装置の ID */
	uint8_t	id;
} mbot2_dev_t;

/** \~english  @brief Device found by mbot2_dev_scan().
 *  \~japanese @brief mbot2_dev_scan() で見つけた装置 */
typedef struct {
	/** \~english  @brief Handle of the device.
	 *  \~japanese @brief 装置を指す値 */
	mbot2_dev_t	dev;
	/** \~english  @brief Kind of the device: type in the upper byte and subtype in the lower byte.
	 *  \~japanese @brief 装置の種類（上位バイトが type，下位バイトが subtype） */
	uint16_t	kind;
} mbot2_found_t;

/**
 * \~english
 * @brief Find the first connected device of a kind.
 *
 * Device IDs are assigned again on both buses, in the order of connection.
 *
 * @param[out] dev        Device found.
 * @param[in] kind       Kind of the device: type in the upper byte and subtype in the lower byte.
 * @param[in] timeout_ms Longest time to search (ms).
 * @retval true  The device was found.
 * @retval false Not found. `bus` of the handle becomes negative.
 * \~japanese
 * @brief つながっている装置のうち，指定した種類の最初の 1 台を探す
 *
 * 両方のバスで，つながっている順に装置の ID を割り当て直す。
 *
 * @param[out] dev        見つけた装置
 * @param[in] kind       装置の種類（上位バイトが type，下位バイトが subtype）
 * @param[in] timeout_ms 探す時間の上限（ms）
 * @retval true  見つかった。
 * @retval false 見つからなかった。`bus` は負になる。
 * \~
 * @hwtested
 */
extern bool	mbot2_dev_probe(mbot2_dev_t *dev, uint16_t kind, uint32_t timeout_ms);

/**
 * \~english
 * @brief List all connected devices.
 *
 * @param[out] list    Devices that replied.
 * @param[in] max     Number of elements of @p list.
 * @param[in] time_ms Time to wait for replies (ms). The function always takes this long.
 * @return Number of devices stored in @p list.
 * \~japanese
 * @brief つながっている装置を並べる
 *
 * @param[out] list    応答した装置
 * @param[in] max     @p list の要素の数
 * @param[in] time_ms 応答を待つ時間（ms）。いつもこの時間だけかかる
 * @return @p list に入れた装置の数
 * \~
 * @hwtested
 */
extern int	mbot2_dev_scan(mbot2_found_t *list, int max, uint32_t time_ms);

/**
 * \~english
 * @brief Send any command.
 *
 * @p fmt has one character for each argument. Pass the arguments as `int`, except for `R`.
 * | Character | Type | Bytes sent |
 * |---|---|---|
 * | `B` | 0 to 127 | 1 |
 * | `b` | int8 | 2 |
 * | `S` | 0 to 16383 | 2 |
 * | `s` | int16 | 3 |
 * | `l` | int32 | 5 |
 * | `f` | integer sent as a float | 5 |
 * | `R` | length and byte string: two arguments, `const uint8_t *` and `int` (0 to 127 bytes of 0 to 127) | 1 + length |
 *
 * The range of the values is not checked. Upper bits that do not fit are cut off.
 *
 * @param[in] dev  Device found by mbot2_dev_probe() or mbot2_dev_scan().
 * @param[in] kind Kind of the device: type in the upper byte and subtype in the lower byte.
 * @param[in] cmd  Command number.
 * @param[in] fmt  Types of the arguments. Empty string if there are none.
 * @param[in] ...  Arguments.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: @p fmt is wrong, the command is too long, or the device has not been found.
 * \~japanese
 * @brief 任意の命令を送る
 *
 * @p fmt は引数の型を 1 文字ずつ並べたもの。`R` 以外の引数は `int` で渡す。
 * | 文字 | 型 | 送るバイト数 |
 * |---|---|---|
 * | `B` | 0〜127 | 1 |
 * | `b` | int8 | 2 |
 * | `S` | 0〜16383 | 2 |
 * | `s` | int16 | 3 |
 * | `l` | int32 | 5 |
 * | `f` | 整数を float にして送る | 5 |
 * | `R` | 長さとバイト列。引数は `const uint8_t *` と `int` の 2 個（0〜127 の値を 0〜127 個） | 1 + 長さ |
 *
 * 値の範囲は検査しない。入りきらない上位のビットは切り捨てる。
 *
 * @param[in] dev  mbot2_dev_probe() か mbot2_dev_scan() で見つけた装置
 * @param[in] kind 装置の種類（上位バイトが type，下位バイトが subtype）
 * @param[in] cmd  命令の番号
 * @param[in] fmt  引数の型。引数が無ければ空の文字列
 * @param[in] ...  引数
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。@p fmt が正しくないか，長すぎるか，装置が見つかっていない。
 * \~
 * @hwtested
 */
extern bool	mbot2_dev_send(const mbot2_dev_t *dev, uint16_t kind, uint8_t cmd, const char *fmt, ...);

/**
 * \~english
 * @brief Send any query and wait for the reply.
 *
 * @param[in] dev  Device found by mbot2_dev_probe() or mbot2_dev_scan().
 * @param[in] kind Kind of the device: type in the upper byte and subtype in the lower byte.
 * @param[in] cmd  Command number.
 * @param[in] want Expected length of the reply after the command number (bytes).
 * @param[in] fmt  Types of the arguments. See mbot2_dev_send().
 * @param[in] ...  Arguments.
 * @return Data after the command number, valid until the next call of an `mbot2_` function. NULL if there is no reply within #MBOT2_REPLY_MS or its length is not @p want.
 * \~japanese
 * @brief 任意の問い合わせを送り，応答を待つ
 *
 * @param[in] dev  mbot2_dev_probe() か mbot2_dev_scan() で見つけた装置
 * @param[in] kind 装置の種類（上位バイトが type，下位バイトが subtype）
 * @param[in] cmd  命令の番号
 * @param[in] want 応答のうち，命令の番号より後ろの長さ（バイト）
 * @param[in] fmt  引数の型。 mbot2_dev_send() を参照
 * @param[in] ...  引数
 * @return 命令の番号より後ろのデータ。次に `mbot2_` で始まる関数を呼ぶまで有効。 #MBOT2_REPLY_MS 以内に応答が無いか，長さが @p want でなければ NULL
 * \~
 * @hwtested
 */
extern const uint8_t	*mbot2_dev_query(const mbot2_dev_t *dev, uint16_t kind, uint8_t cmd, int want,
										const char *fmt, ...);

/** \~english  @brief Message received without a query: an automatic report, an error notice and so on.
 *  \~japanese @brief 問い合わせなしに届いたもの（自動送信，エラーの通知など） */
typedef struct {
	/** \~english  @brief Device that sent the message.
	 *  \~japanese @brief 送ってきた装置 */
	mbot2_dev_t	dev;
	/** \~english  @brief Kind of the device. For a common command, type << 8 (0x1500: notice such as an error).
	 *  \~japanese @brief 装置の種類。汎用命令なら type << 8（0x1500 = エラーなどの通知） */
	uint16_t	kind;
	/** \~english  @brief Command number. 0 for a common command.
	 *  \~japanese @brief 命令の番号。汎用命令なら 0 */
	uint8_t		cmd;
	/** \~english  @brief Length of the data (bytes).
	 *  \~japanese @brief データの長さ（バイト） */
	uint8_t		len;
	/** \~english  @brief Data.
	 *  \~japanese @brief データ */
	uint8_t		data[NEURONS_PAYLOAD_MAX];
} mbot2_msg_t;

/**
 * \~english
 * @brief Take out one message received without a query.
 *
 * Messages that arrive during a query are discarded.
 * Only 128 bytes (about 1.4 ms) can be held, so keep calling this function while automatic reports are in use.
 * Turn a message into values with mbot2_ultrasonic_decode(), mbot2_quad_decode() or mbot2_power_decode().
 *
 * @param[out] msg Message.
 * @retval true  A message was stored.
 * @retval false Nothing has arrived.
 *
 * @hwlimited Distance of the ultrasonic sensor, values of the Quad RGB sensor, power values and error notices were received.
 * \~japanese
 * @brief 問い合わせなしに届いたものを 1 つ取り出す
 *
 * 問い合わせの最中に届いた分は捨てられる。
 * 受信は 128 バイト（約 1.4ms 分）しかためられないので，自動送信を使う間は続けて呼ぶこと。
 * 値にするには mbot2_ultrasonic_decode(), mbot2_quad_decode(), mbot2_power_decode() を使う。
 *
 * @param[out] msg 届いたもの
 * @retval true  1 つ取り出した。
 * @retval false 届いていない。
 *
 * @hwlimited 超音波の距離，Quad RGB の値，電源の値，エラー通知を受信した。
 */
extern bool	mbot2_dev_receive(mbot2_msg_t *msg);

/**
 * \~english
 * @brief Mode of automatic reports: reply only to queries.
 *
 * Used by mbot2_dev_report(), mbot2_ultrasonic_report(), mbot2_quad_report() and mbot2_power_report().
 * \~japanese
 * @brief 自動送信の mode: 問い合わせたときだけ
 *
 * mbot2_dev_report(), mbot2_ultrasonic_report(), mbot2_quad_report(), mbot2_power_report() で使う。
 * \~
 * @hwtested
 */
#define MBOT2_REPORT_OFF		0
/**
 * \~english
 * @brief Mode of automatic reports: when the value changes.
 * \~japanese
 * @brief 自動送信の mode: 値が変わったとき
 * \~
 * @untested
 */
#define MBOT2_REPORT_CHANGE		1
/**
 * \~english
 * @brief Mode of automatic reports: at a fixed interval.
 * \~japanese
 * @brief 自動送信の mode: 一定の間隔ごと
 * \~
 * @hwtested
 */
#define MBOT2_REPORT_PERIOD		2
/** \~english  @brief Shortest interval of automatic reports (ms).
 *  \~japanese @brief 自動送信の間隔の最小（ms） */
#define MBOT2_REPORT_MS_MIN		10U
/** \~english  @brief Longest interval of automatic reports (ms).
 *  \~japanese @brief 自動送信の間隔の最大（ms） */
#define MBOT2_REPORT_MS_MAX		3600000U

/**
 * \~english
 * @brief Set automatic reports with any command.
 *
 * Use this for devices other than the sensors and the Shield, which have their own functions.
 *
 * @param[in] dev       Device found by mbot2_dev_probe() or mbot2_dev_scan().
 * @param[in] kind      Kind of the device: type in the upper byte and subtype in the lower byte.
 * @param[in] cmd       Number of the command that sets the reports.
 * @param[in] mode      #MBOT2_REPORT_OFF, #MBOT2_REPORT_CHANGE or #MBOT2_REPORT_PERIOD.
 * @param[in] period_ms Interval (ms), #MBOT2_REPORT_MS_MIN to #MBOT2_REPORT_MS_MAX. Needed for every mode.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 *
 * @hwlimited Only #MBOT2_REPORT_OFF and #MBOT2_REPORT_PERIOD.
 * \~japanese
 * @brief 任意の命令で自動送信を設定する
 *
 * センサーと Shield には専用の関数がある。それ以外の装置で使う。
 *
 * @param[in] dev       mbot2_dev_probe() か mbot2_dev_scan() で見つけた装置
 * @param[in] kind      装置の種類（上位バイトが type，下位バイトが subtype）
 * @param[in] cmd       自動送信を設定する命令の番号
 * @param[in] mode      #MBOT2_REPORT_OFF, #MBOT2_REPORT_CHANGE, #MBOT2_REPORT_PERIOD のどれか
 * @param[in] period_ms 間隔（ms）。 #MBOT2_REPORT_MS_MIN 〜 #MBOT2_REPORT_MS_MAX （どの mode でも範囲内の値が要る）
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 *
 * @hwlimited 確かめたのは #MBOT2_REPORT_OFF と #MBOT2_REPORT_PERIOD だけ。
 */
extern bool	mbot2_dev_report(const mbot2_dev_t *dev, uint16_t kind, uint8_t cmd, int mode,
							uint32_t period_ms);

/** @} */

/**
 * \~english  @defgroup mbot2_dev_common Common commands
 * \~japanese @defgroup mbot2_dev_common 汎用命令
 * \~
 * @ingroup mbot2_dev
 * \~english
 * Commands that every device should have.
 *
 * There is no function for changing the communication speed (common command 0x13), because the meaning of its value is unknown and sending it might make communication impossible.
 * \~japanese
 * どの装置にも使える命令。
 *
 * 通信速度の変更（汎用命令 0x13）は用意していない。値の意味が分からず，送ると通信できなくなる恐れがある。
 * \~
 * @{
 */

/**
 * \~english
 * @brief Restart a device.
 *
 * The device loses its ID, so find it again with mbot2_dev_probe().
 *
 * @param[in] dev Device found by mbot2_dev_probe() or mbot2_dev_scan().
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false The device has not been found.
 * \~japanese
 * @brief 装置を再起動する
 *
 * ID は割り当て直しになるので， mbot2_dev_probe() で探し直すこと。
 *
 * @param[in] dev mbot2_dev_probe() か mbot2_dev_scan() で見つけた装置
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 装置が見つかっていない。
 * \~
 * @hwtested
 */
extern bool	mbot2_dev_reset(const mbot2_dev_t *dev);

/**
 * \~english
 * @brief Read the version of a device.
 *
 * The reply is stored as it is. The sensors return 4 bytes and the Shield 6 bytes.
 *
 * @param[in] dev  Device found by mbot2_dev_probe() or mbot2_dev_scan().
 * @param[out] buf  Version.
 * @param[in] size Size of @p buf (bytes). Anything longer is cut off.
 * @return Number of bytes stored. Negative if there is no reply.
 * \~japanese
 * @brief 装置の版数を読む
 *
 * 応答をそのまま入れる。センサーは 4 バイト，Shield は 6 バイトだった。
 *
 * @param[in] dev  mbot2_dev_probe() か mbot2_dev_scan() で見つけた装置
 * @param[out] buf  版数
 * @param[in] size @p buf の大きさ（バイト）。入りきらない分は捨てる
 * @return 入れたバイト数。応答が無ければ負
 * \~
 * @hwtested
 */
extern int	mbot2_dev_version(const mbot2_dev_t *dev, uint8_t *buf, int size);

/**
 * \~english
 * @brief Test the communication.
 *
 * The Shield returns each byte increased by 5.
 *
 * @param[in] dev   Device found by mbot2_dev_probe() or mbot2_dev_scan().
 * @param[in] data  5 bytes to send. The upper bit is cut off.
 * @param[out] reply 5 bytes returned.
 * @retval true  A reply arrived.
 * @retval false No reply.
 *
 * @hwlimited Only the Shield replied. The two sensors did not.
 * \~japanese
 * @brief 通信を試験する
 *
 * Shield は，どのバイトも 5 大きくして返す。
 *
 * @param[in] dev   mbot2_dev_probe() か mbot2_dev_scan() で見つけた装置
 * @param[in] data  送る 5 バイト。最上位のビットは切り捨てる
 * @param[out] reply 返ってきた 5 バイト
 * @retval true  応答が届いた。
 * @retval false 応答が無い。
 *
 * @hwlimited 応答したのは Shield だけで，センサー 2 台は応答しなかった。
 */
extern bool	mbot2_dev_test(const mbot2_dev_t *dev, const uint8_t data[5], uint8_t reply[5]);

/**
 * \~english
 * @brief Set the LED of a device.
 *
 * @param[in] dev Device found by mbot2_dev_probe() or mbot2_dev_scan().
 * @param[in] r   Red, 0 to 255.
 * @param[in] g   Green, 0 to 255.
 * @param[in] b   Blue, 0 to 255.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false The device has not been found.
 * \~japanese
 * @brief 装置の LED を設定する
 *
 * @param[in] dev mbot2_dev_probe() か mbot2_dev_scan() で見つけた装置
 * @param[in] r   赤（0〜255）
 * @param[in] g   緑（0〜255）
 * @param[in] b   青（0〜255）
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 装置が見つかっていない。
 * \~
 * @untested
 */
extern bool	mbot2_dev_led(const mbot2_dev_t *dev, uint8_t r, uint8_t g, uint8_t b);

/**
 * \~english
 * @brief Set the way of replying to commands (`set_command_response`).
 *
 * @param[in] dev  Device found by mbot2_dev_probe() or mbot2_dev_scan().
 * @param[in] mode 0 to 127. The meaning of the values is unknown.
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false Nothing was sent: an argument is out of range, or the device has not been found.
 * \~japanese
 * @brief 命令への応答のしかたを設定する（`set_command_response`）
 *
 * @param[in] dev  mbot2_dev_probe() か mbot2_dev_scan() で見つけた装置
 * @param[in] mode 0〜127。値の意味は不明
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 何も送らなかった。引数が範囲外か，装置が見つかっていない。
 * \~
 * @untested
 */
extern bool	mbot2_dev_ack(const mbot2_dev_t *dev, int mode);

/**
 * \~english
 * @brief Send the handshake command.
 *
 * What it does is unknown.
 *
 * @param[in] dev Device found by mbot2_dev_probe() or mbot2_dev_scan().
 * @retval true  The command was sent. This does not mean that the device accepted it.
 * @retval false The device has not been found.
 * \~japanese
 * @brief ハンドシェイクの命令を送る
 *
 * 働きは不明。
 *
 * @param[in] dev mbot2_dev_probe() か mbot2_dev_scan() で見つけた装置
 * @retval true  命令を送った。装置が受け付けたかどうかは分からない。
 * @retval false 装置が見つかっていない。
 * \~
 * @untested
 */
extern bool	mbot2_dev_handshake(const mbot2_dev_t *dev);

/** @} */

#endif /* MBOT2_DEV_H */
