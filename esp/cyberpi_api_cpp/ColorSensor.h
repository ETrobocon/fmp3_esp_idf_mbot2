/**
 * @file
 * \~english
 * @brief Color sensor (one of the four sensors of the Quad RGB sensor).
 * \~japanese
 * @brief カラーセンサ（Quad RGB センサーの 4 個のうちの 1 個）
 */
#ifndef CYBERPI_CPP_API_COLOR_SENSOR_H_
#define CYBERPI_CPP_API_COLOR_SENSOR_H_

#include <cstdint>
#include "Port.h"

/** \~english  @brief Color for cyberpi_api::ColorSensor::setDetectableColors(), named as in the SPIKE C API.
 *  \~japanese @brief cyberpi_api::ColorSensor::setDetectableColors() に渡す色。名前は SPIKE の C API と同じ */
typedef struct {
	/** \~english  @brief Hue, 0 to 359 degrees.
	 *  \~japanese @brief 色相（0〜359 度） */
	uint16_t	h;
	/** \~english  @brief Saturation, 0 to 100 %.
	 *  \~japanese @brief 彩度（0〜100%） */
	uint8_t		s;
	/** \~english  @brief Value, 0 to 100 %.
	 *  \~japanese @brief 明度（0〜100%） */
	uint8_t		v;
} pup_color_hsv_t;

namespace cyberpi_api {
/**
 * \~english
 * @brief Color sensor.
 *
 * The scale is different from that of the SPIKE sensor, so the thresholds of a program must be adjusted again.
 * If a value cannot be read, the previous one is returned.
 *
 * To use all four sensors of the Quad RGB, pass an array of #NUM_CHANNELS elements. The four values are read at the same time.
 * With EChannel::ALL, the methods that return one value use the average of the four.
 *
 * The sensor also judges black/white and the color, and calculates the offset from a line by itself. See getValues() and getLineOffset().
 * @code{.cpp}
 * ColorSensor      quad(EPort::PORT_MBUILD2, ColorSensor::EChannel::ALL);
 * ColorSensor::RGB rgb[ColorSensor::NUM_CHANNELS];
 *
 * quad.getRGB(rgb);                       // rgb[0] = R2, rgb[1] = R1, rgb[2] = L1, rgb[3] = L2
 * int32_t average = quad.getReflection(); // average of the four
 * @endcode
 * \~japanese
 * @brief カラーセンサ
 *
 * 値の大きさは SPIKE のセンサーと違うので，プログラムのしきい値は決め直すこと。
 * 読めなかったときは前回の値を返す。
 *
 * Quad RGB の 4 個をすべて使うときは，要素が #NUM_CHANNELS 個の配列を渡す。4 個の値を同時に読む。
 * EChannel::ALL を指定すると，1 つの値を返すメソッドは 4 個の平均を使う。
 *
 * センサー自身も，白黒と色を判定し，線からのずれを計算する。 getValues() と getLineOffset() を参照。
 * @code{.cpp}
 * ColorSensor      quad(EPort::PORT_MBUILD2, ColorSensor::EChannel::ALL);
 * ColorSensor::RGB rgb[ColorSensor::NUM_CHANNELS];
 *
 * quad.getRGB(rgb);                       // rgb[0]=R2，rgb[1]=R1，rgb[2]=L1，rgb[3]=L2
 * int32_t average = quad.getReflection(); // 4 個の平均
 * @endcode
 */
class ColorSensor
{
public:
	/** \~english  @brief RGB value.
	 *  \~japanese @brief RGB 値 */
	struct RGB {
		/** \~english  @brief Red.
		 *  \~japanese @brief 赤 */
		uint16_t r;
		/** \~english  @brief Green.
		 *  \~japanese @brief 緑 */
		uint16_t g;
		/** \~english  @brief Blue.
		 *  \~japanese @brief 青 */
		uint16_t b;
	};

	/** \~english  @brief HSV value.
	 *  \~japanese @brief HSV 値 */
	struct HSV {
		/** \~english  @brief Hue, 0 to 359 degrees.
		 *  \~japanese @brief 色相（0〜359 度） */
		uint16_t h;
		/** \~english  @brief Saturation, 0 to 100 %.
		 *  \~japanese @brief 彩度（0〜100%） */
		uint8_t  s;
		/** \~english  @brief Value, 0 to 100 %.
		 *  \~japanese @brief 明度（0〜100%） */
		uint8_t  v;
	};

	/** \~english  @brief Which of the four sensors to use, named by the position seen from above (not in the SPIKE API).
	 *  \~japanese @brief 4 個のうちどれを使うか。上から見た位置で表す（SPIKE の API には無い） */
	enum class EChannel {
		/** \~english  @brief Rightmost.
		 *  \~japanese @brief 右の外側 */
		R2,
		/** \~english  @brief Right of the center.
		 *  \~japanese @brief 右の内側 */
		R1,
		/** \~english  @brief Left of the center.
		 *  \~japanese @brief 左の内側 */
		L1,
		/** \~english  @brief Leftmost.
		 *  \~japanese @brief 左の外側 */
		L2,
		/** \~english  @brief All four. The methods that return one value use the average of the four RGB values.
		 *  \~japanese @brief 4 個すべて。1 つの値を返すメソッドは，4 個の RGB 値の平均を使う */
		ALL
	};

	/** \~english  @brief Number of sensors (not in the SPIKE API).
	 *  \~japanese @brief センサーの数（SPIKE の API には無い） */
	static constexpr int NUM_CHANNELS = 4;

	/** \~english  @brief Color judged by the sensor itself (not in the SPIKE API).
	 *  \~japanese @brief センサー自身が判定した色（SPIKE の API には無い） */
	enum class EColor : uint8_t {
		/** \~english  @brief White.
		 *  \~japanese @brief 白 */
		WHITE,
		/** \~english  @brief Purple.
		 *  \~japanese @brief 紫 */
		PURPLE,
		/** \~english  @brief Red.
		 *  \~japanese @brief 赤 */
		RED,
		/** \~english  @brief Orange.
		 *  \~japanese @brief 橙 */
		ORANGE,
		/** \~english  @brief Yellow.
		 *  \~japanese @brief 黄 */
		YELLOW,
		/** \~english  @brief Green.
		 *  \~japanese @brief 緑 */
		GREEN,
		/** \~english  @brief Cyan.
		 *  \~japanese @brief シアン */
		CYAN,
		/** \~english  @brief Blue.
		 *  \~japanese @brief 青 */
		BLUE,
		/** \~english  @brief Pink.
		 *  \~japanese @brief 桃 */
		PINK,
		/** \~english  @brief Black.
		 *  \~japanese @brief 黒 */
		BLACK,
		/** \~english  @brief Not read yet, or not the same for the four sensors.
		 *  \~japanese @brief まだ読んでいないか，4 個で違う */
		UNKNOWN = 255
	};

	/** \~english  @brief Values read at once (not in the SPIKE API). The arrays are in the order of #EChannel.
	 *  \~japanese @brief 一度に読む値（SPIKE の API には無い）。配列は #EChannel の順 */
	struct Values {
		/** \~english  @brief Brightness.
		 *  \~japanese @brief 明るさ */
		int32_t intensity[NUM_CHANNELS];
		/** \~english  @brief true: white, false: black.
		 *  \~japanese @brief true: 白，false: 黒 */
		bool white[NUM_CHANNELS];
		/** \~english  @brief Color.
		 *  \~japanese @brief 色 */
		EColor color[NUM_CHANNELS];
		/** \~english  @brief Offset from the line. See getLineOffset().
		 *  \~japanese @brief 線からのずれ。 getLineOffset() を参照 */
		int32_t offset;
	};

	/** \~english  @brief Item sent automatically (not in the SPIKE API).
	 *  \~japanese @brief 自動で送らせる項目（SPIKE の API には無い） */
	enum class EReport {
		/** \~english  @brief All items of ColorSensor::Values.
		 *  \~japanese @brief ColorSensor::Values の全項目 */
		VALUES,
		/** \~english  @brief Color.
		 *  \~japanese @brief 色 */
		COLOR,
		/** \~english  @brief Offset from the line.
		 *  \~japanese @brief 線からのずれ */
		LINE_OFFSET,
		/** \~english  @brief Black or white.
		 *  \~japanese @brief 白黒 */
		WHITE,
		/** \~english  @brief Brightness.
		 *  \~japanese @brief 明るさ */
		INTENSITY
	};

	/** \~english  @brief When to send automatically (not in the SPIKE API).
	 *  \~japanese @brief いつ自動で送らせるか（SPIKE の API には無い） */
	enum class EReportMode {
		/** \~english  @brief Never.
		 *  \~japanese @brief 送らない */
		OFF,
		/** \~english  @brief When the value changes (not confirmed on hardware).
		 *  \~japanese @brief 値が変わったとき（実機では確かめていない） */
		CHANGE,
		/** \~english  @brief At a fixed interval.
		 *  \~japanese @brief 一定の間隔ごと */
		PERIOD
	};

	/**
	 * \~english
	 * @brief Constructor.
	 * @param[in] port    EPort::PORT_MBUILD2.
	 * @param[in] channel Sensor to use (not in the SPIKE API).
	 * \~japanese
	 * @brief コンストラクタ
	 * @param[in] port    EPort::PORT_MBUILD2
	 * @param[in] channel 使うセンサー（SPIKE の API には無い）
	 * \~
	 * @hwtested
	 */
	ColorSensor(EPort port, EChannel channel = EChannel::R1);

	/**
	 * \~english
	 * @brief Get the RGB value.
	 * @param[out] rgb 0 to 255 for each color.
	 * \~japanese
	 * @brief RGB 値を取得する
	 * @param[out] rgb 各色 0〜255
	 * \~
	 * @hwtested
	 */
	void getRGB(RGB &rgb) const;

	/**
	 * \~english
	 * @brief Get the nearest one of the detectable colors.
	 *
	 * The default detectable colors are red, yellow, green, blue, white and none, as with SPIKE.
	 *
	 * @param[out] hsv     Nearest color.
	 * @param[in]  surface Not used. The light of the sensor cannot be turned off, so the color of the surface is always measured.
	 * \~japanese
	 * @brief 検出する色のうち，いちばん近い色を取得する
	 *
	 * 検出する色は，SPIKE と同じく，はじめは赤・黄・緑・青・白・無しである。
	 *
	 * @param[out] hsv     いちばん近い色
	 * @param[in]  surface 使わない。センサーの照明を消せないので，いつも表面の色を測る
	 * \~
	 * @hwlimited
	 * \~english  Only the reading was confirmed. The judgment of colors was confirmed by host unit tests.
	 * \~japanese 確かめたのは読取りだけ。色の判定はホスト単体テストで確かめた。
	 */
	void getColor(HSV &hsv, bool surface = true) const;

	/**
	 * \~english
	 * @brief Get the color as measured.
	 * @param[out] hsv     Measured color.
	 * @param[in]  surface Not used. See getColor().
	 * \~japanese
	 * @brief 測った色をそのまま取得する
	 * @param[out] hsv     測った色
	 * @param[in]  surface 使わない。 getColor() を参照
	 * \~
	 * @hwtested
	 */
	void getHSV(HSV &hsv, bool surface = true) const;

	/**
	 * \~english
	 * @brief Get the reflection.
	 * @return Average of R, G and B in %.
	 * \~japanese
	 * @brief 反射の強さを取得する
	 * @return R・G・B の平均（%）
	 * \~
	 * @hwtested
	 */
	int32_t getReflection() const;

	/**
	 * \~english
	 * @brief Get the RGB values of all four sensors in one reading (not in the SPIKE API).
	 * @param[out] rgb 0 to 255 for each color in the order of #EChannel (R2, R1, L1, L2).
	 * \~japanese
	 * @brief 4 個のセンサーの RGB 値を 1 回の読取りで取得する（SPIKE の API には無い）
	 * @param[out] rgb 各色 0〜255。 #EChannel の順（R2・R1・L1・L2）
	 * \~
	 * @hwtested
	 */
	void getRGB(RGB (&rgb)[NUM_CHANNELS]) const;

	/**
	 * \~english
	 * @brief Get the colors as measured of all four sensors in one reading (not in the SPIKE API).
	 * @param[out] hsv Measured colors in the order of #EChannel (R2, R1, L1, L2).
	 * \~japanese
	 * @brief 4 個のセンサーの測った色を 1 回の読取りで取得する（SPIKE の API には無い）
	 * @param[out] hsv 測った色。 #EChannel の順（R2・R1・L1・L2）
	 * \~
	 * @hwtested
	 */
	void getHSV(HSV (&hsv)[NUM_CHANNELS]) const;

	/**
	 * \~english
	 * @brief Get the nearest detectable color of all four sensors in one reading (not in the SPIKE API).
	 * @param[out] hsv Nearest colors in the order of #EChannel (R2, R1, L1, L2).
	 * \~japanese
	 * @brief 4 個のセンサーのいちばん近い色を 1 回の読取りで取得する（SPIKE の API には無い）
	 * @param[out] hsv いちばん近い色。 #EChannel の順（R2・R1・L1・L2）
	 * \~
	 * @hwlimited
	 * \~english  Only the reading was confirmed. The judgment of colors was confirmed by host unit tests.
	 * \~japanese 確かめたのは読取りだけ。色の判定はホスト単体テストで確かめた。
	 */
	void getColor(HSV (&hsv)[NUM_CHANNELS]) const;

	/**
	 * \~english
	 * @brief Get the reflection of all four sensors in one reading (not in the SPIKE API).
	 * @param[out] reflection Average of R, G and B in % in the order of #EChannel (R2, R1, L1, L2).
	 * \~japanese
	 * @brief 4 個のセンサーの反射の強さを 1 回の読取りで取得する（SPIKE の API には無い）
	 * @param[out] reflection R・G・B の平均（%）。 #EChannel の順（R2・R1・L1・L2）
	 * \~
	 * @hwtested
	 */
	void getReflection(int32_t (&reflection)[NUM_CHANNELS]) const;

	/**
	 * \~english
	 * @brief Read the brightness, black/white, color and line offset of all four sensors at once (not in the SPIKE API).
	 * @param[out] values Values read. If they cannot be read, the previous ones.
	 * \~japanese
	 * @brief 4 個の明るさ・白黒・色と，線からのずれを一度に読む（SPIKE の API には無い）
	 * @param[out] values 読んだ値。読めなければ前回の値
	 * \~
	 * @hwlimited
	 * \~english  Read on white paper with a black line. Only white and black were seen as colors.
	 * \~japanese 白い紙の黒線の上で読んだ。色は白と黒だけを見た。
	 */
	void getValues(Values &values) const;

	/**
	 * \~english
	 * @brief Get the brightness (not in the SPIKE API).
	 * @return Brightness. With EChannel::ALL, the average of the four.
	 * \~japanese
	 * @brief 明るさを取得する（SPIKE の API には無い）
	 * @return 明るさ。EChannel::ALL なら 4 個の平均
	 * \~
	 * @hwtested
	 */
	int32_t getIntensity() const;

	/**
	 * \~english
	 * @brief Get the brightness of all four sensors (not in the SPIKE API).
	 * @param[out] intensity Brightness in the order of #EChannel (R2, R1, L1, L2).
	 * \~japanese
	 * @brief 4 個の明るさを取得する（SPIKE の API には無い）
	 * @param[out] intensity 明るさ。 #EChannel の順（R2・R1・L1・L2）
	 * \~
	 * @hwtested
	 */
	void getIntensity(int32_t (&intensity)[NUM_CHANNELS]) const;

	/**
	 * \~english
	 * @brief Check whether the sensor judges the surface to be white (not in the SPIKE API).
	 * @retval true  White. With EChannel::ALL, all four are white.
	 * @retval false Black. With EChannel::ALL, at least one is black.
	 * \~japanese
	 * @brief センサーが白と判定したか調べる（SPIKE の API には無い）
	 * @retval true  白。EChannel::ALL なら 4 個とも白
	 * @retval false 黒。EChannel::ALL なら 1 個以上が黒
	 * \~
	 * @hwtested
	 */
	bool isWhite() const;

	/**
	 * \~english
	 * @brief Get the black/white judgment of all four sensors (not in the SPIKE API).
	 * @param[out] white true: white, false: black, in the order of #EChannel (R2, R1, L1, L2).
	 * \~japanese
	 * @brief 4 個の白黒の判定を取得する（SPIKE の API には無い）
	 * @param[out] white true: 白，false: 黒。 #EChannel の順（R2・R1・L1・L2）
	 * \~
	 * @hwtested
	 */
	void isWhite(bool (&white)[NUM_CHANNELS]) const;

	/**
	 * \~english
	 * @brief Get the color judged by the sensor itself (not in the SPIKE API).
	 *
	 * getColor() chooses the nearest one of the detectable colors from the RGB value instead.
	 *
	 * @return Color. With EChannel::ALL, EColor::UNKNOWN unless all four are the same.
	 * \~japanese
	 * @brief センサー自身が判定した色を取得する（SPIKE の API には無い）
	 *
	 * getColor() は，RGB 値から，検出する色のうちいちばん近いものを選ぶ。
	 *
	 * @return 色。EChannel::ALL なら，4 個とも同じときだけその色で，違えば EColor::UNKNOWN
	 * \~
	 * @hwlimited
	 * \~english  Read on white paper with a black line. Only white and black were seen as colors.
	 * \~japanese 白い紙の黒線の上で読んだ。色は白と黒だけを見た。
	 */
	EColor detectColor() const;

	/**
	 * \~english
	 * @brief Get the colors judged by all four sensors (not in the SPIKE API).
	 * @param[out] color Colors in the order of #EChannel (R2, R1, L1, L2).
	 * \~japanese
	 * @brief 4 個のセンサーが判定した色を取得する（SPIKE の API には無い）
	 * @param[out] color 色。 #EChannel の順（R2・R1・L1・L2）
	 * \~
	 * @hwlimited
	 * \~english  Read on white paper with a black line. Only white and black were seen as colors.
	 * \~japanese 白い紙の黒線の上で読んだ。色は白と黒だけを見た。
	 */
	void detectColor(EColor (&color)[NUM_CHANNELS]) const;

	/**
	 * \~english
	 * @brief Get the short name of a color (not in the SPIKE API).
	 * @param[in] color Color.
	 * @return Name of three letters such as "red". "???" for EColor::UNKNOWN.
	 * \~japanese
	 * @brief 色の短い名前を得る（SPIKE の API には無い）
	 * @param[in] color 色
	 * @return "red" のような 3 文字の名前。EColor::UNKNOWN なら "???"
	 * \~
	 * @hwtested
	 */
	static const char *getColorName(EColor color);

	/**
	 * \~english
	 * @brief Get the offset of the robot from a black line on white (not in the SPIKE API).
	 *
	 * It is calculated by the sensor from all four sensors, so it does not depend on the channel.
	 *
	 * @return Negative: the robot is to the left of the line. Positive: to the right. It was 0 while both L1 and R1 were judged to be black.
	 * \~japanese
	 * @brief 白地の黒線からの車体のずれを取得する（SPIKE の API には無い）
	 *
	 * センサーが 4 個の値から計算するので，どのチャンネルのオブジェクトでも同じである。
	 *
	 * @return 負: 車体が線の左にある。正: 右にある。L1 と R1 の両方が黒と判定されている間は 0 だった
	 * \~
	 * @hwtested
	 */
	int32_t getLineOffset() const;

	/**
	 * \~english
	 * @brief Read the values of `get_evm_value` of the official driver (not in the SPIKE API).
	 *
	 * The meaning is unknown.
	 *
	 * @warning For up to about 0.5 s after this call, the other values can be read much smaller than they are, and white as black. Do not use it while tracing a line.
	 *
	 * @param[out] value Values in the order of #EChannel (R2, R1, L1, L2). 0 if they cannot be read.
	 * \~japanese
	 * @brief 純正ドライバの `get_evm_value` の値を読む（SPIKE の API には無い）
	 *
	 * 意味は不明である。
	 *
	 * @warning 呼んだ後の約 0.5 秒までの間，ほかの値が実際よりずっと小さく，白が黒と読めることがある。ライントレースの途中では使わないこと。
	 *
	 * @param[out] value 値。 #EChannel の順（R2・R1・L1・L2）。読めなければ 0
	 * \~
	 * @hwlimited
	 * \~english  Only the response was checked.
	 * \~japanese 応答だけを確かめた。
	 */
	void getEvmValue(int32_t (&value)[NUM_CHANNELS]) const;

	/**
	 * \~english
	 * @brief Read the values of `get_reflect_value` of the official driver (not in the SPIKE API).
	 *
	 * The meaning is unknown. Different from getReflection().
	 *
	 * @warning For up to about 0.5 s after this call, the other values can be read much smaller than they are, and white as black. Do not use it while tracing a line.
	 *
	 * @param[out] value Values in the order of #EChannel (R2, R1, L1, L2). 0 if they cannot be read.
	 * \~japanese
	 * @brief 純正ドライバの `get_reflect_value` の値を読む（SPIKE の API には無い）
	 *
	 * 意味は不明である。 getReflection() とは別のものである。
	 *
	 * @warning 呼んだ後の約 0.5 秒までの間，ほかの値が実際よりずっと小さく，白が黒と読めることがある。ライントレースの途中では使わないこと。
	 *
	 * @param[out] value 値。 #EChannel の順（R2・R1・L1・L2）。読めなければ 0
	 * \~
	 * @hwlimited
	 * \~english  Only the response was checked.
	 * \~japanese 応答だけを確かめた。
	 */
	void getReflectValue(int32_t (&value)[NUM_CHANNELS]) const;

	/**
	 * \~english
	 * @brief Calibrate the sensor on white (not in the SPIKE API).
	 *
	 * @warning This rewrites the reference values the sensor uses for its decisions. No command to restore them has been found. Call it with all four sensors over white paper.
	 * \~japanese
	 * @brief 白でセンサーを校正する（SPIKE の API には無い）
	 *
	 * @warning センサーの判定の基準を書き換える。元に戻す命令は見つかっていない。4 個とも白い紙の上にある状態で呼ぶこと。
	 * \~
	 * @hosttested
	 */
	void calibrate() const;

	/**
	 * \~english
	 * @brief Let the sensor learn the line and the background, as far as the analysis shows (not in the SPIKE API).
	 *
	 * @warning This seems to rewrite the reference values the sensor uses for its decisions. No command to restore them has been found.
	 * \~japanese
	 * @brief 線と背景をセンサーに学習させる（解析からの推定。SPIKE の API には無い）
	 *
	 * @warning センサーの判定の基準を書き換えるとみられる。元に戻す命令は見つかっていない。
	 * \~
	 * @untested
	 */
	void study() const;

	/**
	 * \~english
	 * @brief Set the lighting with command 0x10 (not in the SPIKE API).
	 * @param[in] value 0 to 127. Limited if out of range. The meaning of the values is unknown.
	 * \~japanese
	 * @brief 命令 0x10 で照明を設定する（SPIKE の API には無い）
	 * @param[in] value 0〜127。範囲外は制限する。値の意味は不明
	 * \~
	 * @untested
	 */
	void setLightColor(int value) const;

	/**
	 * \~english
	 * @brief Set the lighting used for reading RGB with command 0x11 (not in the SPIKE API).
	 * @param[in] value 0 to 127. Limited if out of range. The meaning of the values is unknown.
	 * \~japanese
	 * @brief 命令 0x11 で RGB の読取りに使う照明を設定する（SPIKE の API には無い）
	 * @param[in] value 0〜127。範囲外は制限する。値の意味は不明
	 * \~
	 * @untested
	 */
	void setRGBLightColor(int value) const;

	/**
	 * \~english
	 * @brief Let the sensor send an item automatically (not in the SPIKE API).
	 *
	 * Receive the values with receiveReport(). The setting remains in the sensor even if CyberPi is reset, so set EReportMode::OFF at the end.
	 *
	 * @param[in] item      Item to send.
	 * @param[in] mode      When to send it.
	 * @param[in] period_ms Interval in ms, 10 to 3600000. Limited if out of range. Not used with EReportMode::OFF.
	 * \~japanese
	 * @brief 項目を自動で送らせる（SPIKE の API には無い）
	 *
	 * 届いた値は receiveReport() で受け取る。CyberPi をリセットしても設定はセンサーに残るので，終わりに EReportMode::OFF を設定すること。
	 *
	 * @param[in] item      送らせる項目
	 * @param[in] mode      いつ送らせるか
	 * @param[in] period_ms 間隔（ms。10〜3600000）。範囲外は制限する。EReportMode::OFF では使わない
	 * \~
	 * @hwlimited
	 * \~english  Only EReportMode::PERIOD at 100 ms and EReportMode::OFF were checked, for all items.
	 * \~japanese 全項目で，100ms ごとの EReportMode::PERIOD と EReportMode::OFF だけを確かめた。
	 */
	void setReport(EReport item, EReportMode mode, uint32_t period_ms = 100) const;

	/**
	 * \~english
	 * @brief Receive values sent automatically (not in the SPIKE API).
	 *
	 * Reports that arrive while any class of this API reads a value from the Shield or a sensor are lost, and so are reports of other devices that arrive during this call.
	 * If you read other values at the same time, use getValues() instead of reports.
	 *
	 * @param[out] values     Values. Items that have not arrived keep the values read before.
	 * @param[in]  timeout_ms Longest time to wait in ms.
	 * @retval true  Values arrived.
	 * @retval false Nothing arrived. @p values is left unchanged.
	 * \~japanese
	 * @brief 自動で送られた値を受け取る（SPIKE の API には無い）
	 *
	 * この API のどれかのクラスが Shield やセンサーから値を読んでいる間に届いた分は失われる。この呼出しの間に届いた，ほかの装置の自動送信も失われる。
	 * ほかの値も同時に読むなら，自動送信ではなく getValues() を使うこと。
	 *
	 * @param[out] values     値。届いていない項目は，前に読んだ値のままになる
	 * @param[in]  timeout_ms 待つ時間の上限（ms）
	 * @retval true  値が届いた。
	 * @retval false 届かなかった。@p values は書き換えない。
	 * \~
	 * @hwtested
	 */
	bool receiveReport(Values &values, uint32_t timeout_ms) const;

	/**
	 * \~english
	 * @brief Get the ambient light (not supported).
	 * @return Always 0. The light of the sensor cannot be turned off, so it cannot be measured.
	 * \~japanese
	 * @brief 周囲の光の強さを取得する（使えない）
	 * @return いつも 0。センサーの照明を消せないので測れない
	 */
	int32_t getAmbient() const { return 0; }

	/**
	 * \~english
	 * @brief Set the light (not supported). Does nothing.
	 * @param[in] bv1 Not used.
	 * @param[in] bv2 Not used.
	 * @param[in] bv3 Not used.
	 * \~japanese
	 * @brief ライトを設定する（使えない）。何もしない
	 * @param[in] bv1 使わない
	 * @param[in] bv2 使わない
	 * @param[in] bv3 使わない
	 */
	void setLight(int32_t bv1, int32_t bv2, int32_t bv3) const { (void) bv1; (void) bv2; (void) bv3; }

	/** \~english  @brief Turn on the light (not supported). Does nothing; the light is always on.
	 *  \~japanese @brief ライトを点灯する（使えない）。何もしない。ライトはいつも点いている */
	void lightOn() const { }

	/** \~english  @brief Turn off the light (not supported). Does nothing.
	 *  \~japanese @brief ライトを消灯する（使えない）。何もしない */
	void lightOff() const { }

	/**
	 * \~english
	 * @brief Set the colors detected by getColor(). They are common to all objects.
	 * @param[in] size   Number of colors, 1 to 30. Ignored if out of range.
	 * @param[in] colors Colors. They are copied.
	 * \~japanese
	 * @brief getColor() で検出する色を設定する。全部のオブジェクトに共通
	 * @param[in] size   色の数（1〜30）。範囲外なら何もしない
	 * @param[in] colors 色。写し取る
	 * \~
	 * @hosttested
	 */
	void setDetectableColors(int32_t size, pup_color_hsv_t *colors) const;

	/**
	 * \~english
	 * @brief Check whether the object could be created.
	 * @retval true  The port is not EPort::PORT_MBUILD2, or the Quad RGB sensor was not found.
	 * @retval false No error.
	 * \~japanese
	 * @brief インスタンスを正常に作れなかったか調べる
	 * @retval true  ポートが EPort::PORT_MBUILD2 でないか，Quad RGB センサーが見つからない。
	 * @retval false 正常である。
	 * \~
	 * @hwtested
	 */
	bool hasError() const { return mHasError; }

private:
	void read(RGB (&rgb)[NUM_CHANNELS]) const;

	uint8_t	mChannel;
	bool	mHasError;
}; // class ColorSensor
}  // namespace cyberpi_api

#endif // !CYBERPI_CPP_API_COLOR_SENSOR_H_
