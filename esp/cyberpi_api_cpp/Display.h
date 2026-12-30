/**
 * @file
 * \~english
 * @brief LCD of CyberPi.
 * \~japanese
 * @brief CyberPi の液晶
 */
#ifndef CYBERPI_CPP_API_DISPLAY_H_
#define CYBERPI_CPP_API_DISPLAY_H_

#include <cstdint>

namespace cyberpi_api {
/**
 * \~english
 * @brief Display.
 *
 * The 5 x 5 matrix of the SPIKE hub is drawn as squares on the 128 x 128 LCD. Characters are drawn large with a 5 x 7 font, so they look different from those of SPIKE.
 *
 * fillRect(), drawImage() and drawText() draw anywhere on the LCD in color (not in the SPIKE API). They follow setOrientation().
 * The other methods, which show the matrix or large characters, clear the whole LCD first if something was drawn with these three.
 * \~japanese
 * @brief ディスプレイ
 *
 * SPIKE のハブの 5×5 の画素を，128×128 の液晶に四角で描く。文字は 5×7 のフォントで大きく描くので，見た目は SPIKE と違う。
 *
 * fillRect()， drawImage()， drawText() は，液晶の好きな位置に色付きで描く（SPIKE の API には無い）。 setOrientation() の向きに従う。
 * この 3 つで描いた後に，画素や大きな文字を出すほかのメソッドを呼ぶと，はじめに液晶全体を消す。
 */
class Display
{
public:
	/** \~english  @brief Side of the LCD that is up.
	 *  \~japanese @brief 液晶のどの辺を上にするか */
	enum class EOrientation {
		/** \~english  @brief Top side (normal).
		 *  \~japanese @brief 上の辺（ふつうの向き） */
		TOP,
		/** \~english  @brief Left side.
		 *  \~japanese @brief 左の辺 */
		LEFT,
		/** \~english  @brief Right side.
		 *  \~japanese @brief 右の辺 */
		RIGHT,
		/** \~english  @brief Bottom side.
		 *  \~japanese @brief 下の辺 */
		BOTTOM
	};

	/** \~english  @brief Width of the LCD in pixels (not in the SPIKE API).
	 *  \~japanese @brief 液晶の幅（画素。SPIKE の API には無い） */
	static constexpr int WIDTH = 128;
	/** \~english  @brief Height of the LCD in pixels (not in the SPIKE API).
	 *  \~japanese @brief 液晶の高さ（画素。SPIKE の API には無い） */
	static constexpr int HEIGHT = 128;
	/** \~english  @brief Width of a character of drawText() in pixels, including the space.
	 *  \~japanese @brief drawText() の 1 文字の幅（画素。すき間を含む） */
	static constexpr int CHAR_WIDTH = 6;
	/** \~english  @brief Height of a character of drawText() in pixels.
	 *  \~japanese @brief drawText() の 1 文字の高さ（画素） */
	static constexpr int CHAR_HEIGHT = 8;

	/** \~english  @brief Constructor.
	 *  \~japanese @brief コンストラクタ */
	Display(void) = default;

	/**
	 * \~english
	 * @brief Set the orientation. It takes effect from the next drawing.
	 * @param[in] up Side that is up.
	 * \~japanese
	 * @brief 表示方向を設定する。次に描くときから効く
	 * @param[in] up 上にする辺
	 * \~
	 * @hwlimited
	 * \~english  Only that it was sent without an error was confirmed. The display has not been looked at.
	 * \~japanese エラーなく送れたことだけを確かめた。画面は見ていない。
	 */
	void setOrientation(EOrientation up);

	/** \~english  @brief Clear the display.
	 *  \~japanese @brief 表示を消す
	 *  \~
	 *  @hwlimited
	 *  \~english  Only that it was sent without an error was confirmed. The display has not been looked at.
	 *  \~japanese エラーなく送れたことだけを確かめた。画面は見ていない。
	 */
	void off();

	/**
	 * \~english
	 * @brief Light one pixel of the 5 x 5 matrix.
	 * @param[in] row        Row, 0 (top) to 4.
	 * @param[in] column     Column, 0 (left) to 4.
	 * @param[in] brightness Brightness, 0 to 100 %.
	 * \~japanese
	 * @brief 5×5 の画素を 1 個点灯する
	 * @param[in] row        行（0〜4。0 が上）
	 * @param[in] column     列（0〜4。0 が左）
	 * @param[in] brightness 明るさ（0〜100%）
	 * \~
	 * @hwlimited
	 * \~english  Only that it was sent without an error was confirmed. The display has not been looked at.
	 * \~japanese エラーなく送れたことだけを確かめた。画面は見ていない。
	 */
	void setOnePixel(uint8_t row, uint8_t column, uint8_t brightness);

	/**
	 * \~english
	 * @brief Show a 5 x 5 image.
	 * @param[in] image 25 brightness values (0 to 100 %), row by row from the top left.
	 * \~japanese
	 * @brief 5×5 のイメージを表示する
	 * @param[in] image 明るさ（0〜100%）25 個。左上から行ごとに並べる
	 * \~
	 * @hwtested
	 */
	void setImage(uint8_t *image);

	/**
	 * \~english
	 * @brief Show a number.
	 * @param[in] num -99 to 99. Larger values are shown as ">" and smaller ones as "<". A minus sign is drawn, unlike SPIKE.
	 * \~japanese
	 * @brief 数字を表示する
	 * @param[in] num -99〜99。大きければ「>」，小さければ「<」を表示する。SPIKE と違い，負の数にはマイナスを描く
	 * \~
	 * @hwtested
	 */
	void showNumber(const int8_t num);

	/**
	 * \~english
	 * @brief Show one character.
	 * @param[in] c ASCII character.
	 * \~japanese
	 * @brief 1 文字を表示する
	 * @param[in] c ASCII の文字
	 * \~
	 * @hwtested
	 */
	void showChar(const char c);

	/**
	 * \~english
	 * @brief Show a string one character at a time. Returns after the last character.
	 * @param[in] text String.
	 * @param[in] on   Time to show each character (ms).
	 * @param[in] off  Time between characters (ms).
	 * \~japanese
	 * @brief 文字列を 1 文字ずつ表示する。最後の文字まで終わってから戻る
	 * @param[in] text 文字列
	 * @param[in] on   表示する時間（ms）
	 * @param[in] off  消す時間（ms）
	 * \~
	 * @hwtested
	 */
	void showText(const char *text, uint32_t on, uint32_t off);

	/**
	 * \~english
	 * @brief Scroll a string. Returns after the string has gone.
	 * @param[in] text  String.
	 * @param[in] delay Time per column (ms).
	 * \~japanese
	 * @brief 文字列をスクロールして表示する。流れ終わってから戻る
	 * @param[in] text  文字列
	 * @param[in] delay 1 列ずらす間隔（ms）
	 * \~
	 * @hwtested
	 */
	void scrollText(const char *text, uint32_t delay);

	/**
	 * \~english
	 * @brief Make a color for fillRect(), drawImage() and drawText() (not in the SPIKE API).
	 * @param[in] r Red, 0 to 255.
	 * @param[in] g Green, 0 to 255.
	 * @param[in] b Blue, 0 to 255.
	 * @return Color in RGB565.
	 * \~japanese
	 * @brief fillRect()， drawImage()， drawText() に渡す色を作る（SPIKE の API には無い）
	 * @param[in] r 赤（0〜255）
	 * @param[in] g 緑（0〜255）
	 * @param[in] b 青（0〜255）
	 * @return 色（RGB565）
	 * \~
	 * @hwtested
	 */
	static constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b)
	{
		return static_cast<uint16_t>(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
	}

	/**
	 * \~english
	 * @brief Fill a rectangle with one color (not in the SPIKE API).
	 * @param[in] x     Left edge, 0 to 127.
	 * @param[in] y     Top edge, 0 to 127.
	 * @param[in] w     Width in pixels.
	 * @param[in] h     Height in pixels.
	 * @param[in] color Color made by rgb().
	 * @retval true  Success.
	 * @retval false The rectangle does not fit on the LCD (nothing is drawn), or the LCD could not be accessed.
	 * \~japanese
	 * @brief 矩形を 1 色で塗る（SPIKE の API には無い）
	 * @param[in] x     左端（0〜127）
	 * @param[in] y     上端（0〜127）
	 * @param[in] w     幅（画素）
	 * @param[in] h     高さ（画素）
	 * @param[in] color rgb() で作った色
	 * @retval true  成功した。
	 * @retval false 矩形が液晶からはみ出すか（何も描かない），液晶に送れなかった。
	 * \~
	 * @hwtested
	 */
	bool fillRect(int x, int y, int w, int h, uint16_t color);

	/**
	 * \~english
	 * @brief Draw an image (not in the SPIKE API).
	 * @param[in] x      Left edge, 0 to 127.
	 * @param[in] y      Top edge, 0 to 127.
	 * @param[in] w      Width in pixels.
	 * @param[in] h      Height in pixels.
	 * @param[in] pixels @p w x @p h colors made by rgb(), row by row from the top left.
	 * @retval true  Success.
	 * @retval false The image does not fit on the LCD (nothing is drawn), or the LCD could not be accessed.
	 * \~japanese
	 * @brief 画像を描く（SPIKE の API には無い）
	 * @param[in] x      左端（0〜127）
	 * @param[in] y      上端（0〜127）
	 * @param[in] w      幅（画素）
	 * @param[in] h      高さ（画素）
	 * @param[in] pixels rgb() で作った色を @p w x @p h 個。左上から 1 行ずつ並べる
	 * @retval true  成功した。
	 * @retval false 画像が液晶からはみ出すか（何も描かない），液晶に送れなかった。
	 * \~
	 * @hwtested
	 */
	bool drawImage(int x, int y, int w, int h, const uint16_t *pixels);

	/**
	 * \~english
	 * @brief Draw one line of small characters (not in the SPIKE API).
	 * @param[in] x    Left edge, 0 to 127.
	 * @param[in] y    Top edge, 0 to 127.
	 * @param[in] text ASCII string. Up to 21 characters fit in a line.
	 * @param[in] fg   Color of the characters made by rgb(). White if omitted.
	 * @param[in] bg   Color of the background made by rgb(). Black if omitted.
	 * @retval true  Success.
	 * @retval false The string does not fit on the LCD (nothing is drawn), or the LCD could not be accessed.
	 * \~japanese
	 * @brief 小さい文字を 1 行描く（SPIKE の API には無い）
	 * @param[in] x    左端（0〜127）
	 * @param[in] y    上端（0〜127）
	 * @param[in] text ASCII の文字列。1 行に 21 文字まで入る
	 * @param[in] fg   rgb() で作った文字の色。省略すると白
	 * @param[in] bg   rgb() で作った背景の色。省略すると黒
	 * @retval true  成功した。
	 * @retval false 文字列が液晶からはみ出すか（何も描かない），液晶に送れなかった。
	 * \~
	 * @hwtested
	 */
	bool drawText(int x, int y, const char *text, uint16_t fg = rgb(255, 255, 255), uint16_t bg = rgb(0, 0, 0));

	/**
	 * \~english
	 * @brief Draw a grid of small characters at once (not in the SPIKE API).
	 * @param[in] x     Left edge, 0 to 127.
	 * @param[in] y     Top edge, 0 to 127.
	 * @param[in] cells @p cols x @p rows ASCII characters, row by row. No terminating NUL is needed.
	 * @param[in] cols  Number of characters in a row.
	 * @param[in] rows  Number of rows.
	 * @param[in] fg    Color of the characters made by rgb().
	 * @param[in] bg    Color of the background made by rgb().
	 * @retval true  Success.
	 * @retval false The grid does not fit on the LCD (nothing is drawn), or the LCD could not be accessed.
	 * \~japanese
	 * @brief 小さい文字を格子に並べて一度に描く（SPIKE の API には無い）
	 * @param[in] x     左端（0〜127）
	 * @param[in] y     上端（0〜127）
	 * @param[in] cells @p cols x @p rows 個の ASCII 文字。1 行ずつ並べる。終端の NUL は要らない
	 * @param[in] cols  1 行の文字数
	 * @param[in] rows  行数
	 * @param[in] fg    rgb() で作った文字の色
	 * @param[in] bg    rgb() で作った背景の色
	 * @retval true  成功した。
	 * @retval false 格子が液晶からはみ出すか（何も描かない），液晶に送れなかった。
	 * \~
	 * @hwtested
	 */
	bool drawText(int x, int y, const char *cells, int cols, int rows, uint16_t fg, uint16_t bg);

	/**
	 * \~english
	 * @brief Check whether the display can be used (not in the SPIKE API).
	 * @retval true  The LCD could not be initialized.
	 * @retval false No error.
	 * \~japanese
	 * @brief ディスプレイを使えない状態か調べる（SPIKE の API には無い）
	 * @retval true  液晶を初期化できなかった。
	 * @retval false 正常である。
	 * \~
	 * @hwtested
	 */
	bool hasError() const;
}; // class Display
}  // namespace cyberpi_api

#endif // !CYBERPI_CPP_API_DISPLAY_H_
