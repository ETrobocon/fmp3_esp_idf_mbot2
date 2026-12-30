/**
 * @file
 * \~english
 * @brief RGB LEDs of CyberPi.
 * \~japanese
 * @brief CyberPi の RGB LED
 */
#ifndef CYBERPI_CPP_API_LIGHT_H_
#define CYBERPI_CPP_API_LIGHT_H_

#include <cstdint>

namespace cyberpi_api {
/**
 * \~english
 * @brief Status light.
 *
 * All five LEDs of CyberPi show the same color. To set them one by one, use cyberpi_led() of the C API.
 * \~japanese
 * @brief ステータスライト
 *
 * CyberPi の LED 5 個を全部同じ色にする。1 個ずつ変えるときは C 言語 API の cyberpi_led() を使う。
 */
class Light
{
public:
	/** \~english  @brief Colors.
	 *  \~japanese @brief ライト用カラー */
	enum class EColor {
		/** \~english  @brief Off. \~japanese @brief 消灯 */
		NONE,
		/** \~english  @brief Black (faintly lit, as with SPIKE). \~japanese @brief 黒（SPIKE と同じく，かすかに点く） */
		BLACK,
		/** \~english  @brief Gray. \~japanese @brief 灰 */
		GRAY,
		/** \~english  @brief White. \~japanese @brief 白 */
		WHITE,
		/** \~english  @brief Red. \~japanese @brief 赤 */
		RED,
		/** \~english  @brief Brown. \~japanese @brief 茶 */
		BROWN,
		/** \~english  @brief Orange. \~japanese @brief 橙 */
		ORANGE,
		/** \~english  @brief Yellow. \~japanese @brief 黄 */
		YELLOW,
		/** \~english  @brief Green. \~japanese @brief 緑 */
		GREEN,
		/** \~english  @brief Spring green. \~japanese @brief 青緑 */
		SPRING_GREEN,
		/** \~english  @brief Cyan. \~japanese @brief シアン */
		CYAN,
		/** \~english  @brief Blue. \~japanese @brief 青 */
		BLUE,
		/** \~english  @brief Violet. \~japanese @brief 紫 */
		VIOLET,
		/** \~english  @brief Magenta. \~japanese @brief マゼンタ */
		MAGENTA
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

	/** \~english  @brief Constructor.
	 *  \~japanese @brief コンストラクタ */
	Light(void) = default;

	/**
	 * \~english
	 * @brief Light with a color given by HSV.
	 * @param[in] colorHSV Color.
	 * \~japanese
	 * @brief 指定された HSV でライトを点灯させる
	 * @param[in] colorHSV 色
	 * \~
	 * @hosttested
	 */
	void turnOnHSV(Light::HSV &colorHSV);

	/**
	 * \~english
	 * @brief Light with a named color.
	 * @param[in] color Color.
	 * \~japanese
	 * @brief 指定された色でライトを点灯させる
	 * @param[in] color 色
	 * \~
	 * @hwlimited
	 * \~english  Red, green and blue were confirmed.
	 * \~japanese 赤・緑・青を確かめた。
	 */
	void turnOnColor(Light::EColor color);

	/** \~english  @brief Turn off the light.
	 *  \~japanese @brief ライトを消灯させる
	 *  \~
	 *  @hwlimited
	 *  \~english  Only that it was sent without an error was confirmed. The light has not been looked at.
	 *  \~japanese エラーなく送れたことだけを確かめた。光は見ていない。
	 */
	void turnOff() const;

	/**
	 * \~english
	 * @brief Check whether the object could be created.
	 * @retval true  The main unit could not be initialized (SPIKE always returns false).
	 * @retval false No error.
	 * \~japanese
	 * @brief インスタンスを正常に作れなかったか調べる
	 * @retval true  本体を初期化できなかった（SPIKE ではいつも false）。
	 * @retval false 正常である。
	 * \~
	 * @hwtested
	 */
	bool hasError() const;
}; // class Light
}  // namespace cyberpi_api

#endif // !CYBERPI_CPP_API_LIGHT_H_
