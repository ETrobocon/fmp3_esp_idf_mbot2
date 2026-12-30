/**
 * @file
 * \~english
 * @brief Control for following a black line on a white floor.
 *
 * It does not touch the hardware. The host test is esp/console/test/test_line_follow.c.
 * \~japanese
 * @brief 白地の黒線を追う制御
 *
 * ハードウェアに触らない。ホストの試験は esp/console/test/test_line_follow.c。
 */
#ifndef LINE_FOLLOW_H
#define LINE_FOLLOW_H

#include <stdint.h>

/**
 * \~english  @defgroup line_follow Line following
 * \~japanese @defgroup line_follow ライントレース
 * \~
 * @ingroup cyberpi_parts
 * \~english
 * The speeds of the left and right wheels differ in proportion to the offset from the Quad RGB sensor.
 * The ratio is the same as in the official example for a black line on white (output 30 -/+ 0.6 x offset in percent). The official example sets the motor output, while this one sets the speed (rpm).
 *
 * @code
 * line_follow_t lf;
 * mbot2_quad_t  q;
 * int           left, right;
 *
 * line_follow_init(&lf);
 * while (mbot2_quad_read(&quad, &q)) {
 * uint32_t white = q.white[0] | q.white[1] << 1 | q.white[2] << 2 | q.white[3] << 3;
 *
 * if (line_follow_step(&lf, white, q.offset, 10U, &left, &right) != LINE_RUN) {
 * break;
 * }
 * (void) mbot2_drive(&shield, left, right, 300U);
 * mbot2_uart_wait_ms(10U);
 * }
 * mbot2_motor_stop(&shield);
 * @endcode
 * \~japanese
 * Quad RGB センサーの offset に比例した速度差を左右に付ける。
 * 比率は純正の「白地に黒線」の例（出力 30 ∓ 0.6 × offset[%]）と同じ。ただし純正はモータの出力，ここは速度（rpm）を指令する。
 *
 * @code
 * line_follow_t lf;
 * mbot2_quad_t  q;
 * int           left, right;
 *
 * line_follow_init(&lf);
 * while (mbot2_quad_read(&quad, &q)) {
 * uint32_t white = q.white[0] | q.white[1] << 1 | q.white[2] << 2 | q.white[3] << 3;
 *
 * if (line_follow_step(&lf, white, q.offset, 10U, &left, &right) != LINE_RUN) {
 * break;
 * }
 * (void) mbot2_drive(&shield, left, right, 300U);
 * mbot2_uart_wait_ms(10U);
 * }
 * mbot2_motor_stop(&shield);
 * @endcode
 * \~
 * @{
 */

/** \~english  @brief Speed on a straight line (rpm).
 *  \~japanese @brief まっすぐ走るときの速度（rpm） */
#define LINE_BASE_RPM		30
/** \~english  @brief Largest wheel speed (rpm): the range confirmed in driving tests.
 *  \~japanese @brief 車輪の速度の上限（rpm）。走行試験で確かめた範囲 */
#define LINE_MAX_RPM		60
/** \~english  @brief Offset that the official driver treats as 100 percent.
 *  \~japanese @brief 純正ドライバが 100% とする offset の値 */
#define LINE_OFFSET_FULL	512
/** \~english  @brief Value of `white` when all four sensors see white.
 *  \~japanese @brief 4 個とも白のときの `white` */
#define LINE_ALL_WHITE		0x0FU
/** \~english  @brief Value of `white` when all four sensors see black.
 *  \~japanese @brief 4 個とも黒のときの `white` */
#define LINE_ALL_BLACK		0x00U
/** \~english  @brief Longest time to keep running without seeing an edge of the line (ms).
 *  \~japanese @brief 線の端が見えないまま走り続けてよい時間（ms） */
#define LINE_LOST_MS		500U

/** \~english  @brief Result of line_follow_step().
 *  \~japanese @brief line_follow_step() の結果 */
typedef enum {
	/** \~english  @brief Keep running.
	 *  \~japanese @brief 走り続ける */
	LINE_RUN,
	/** \~english  @brief All white for too long: the line has been lost.
	 *  \~japanese @brief 4 個とも白のまま: 線から外れた */
	LINE_LOST,
	/** \~english  @brief All black for too long: a wide crossing line, or the car has been lifted.
	 *  \~japanese @brief 4 個とも黒のまま: 太い横線か，持ち上げられた */
	LINE_BLACK
} line_result_t;

/** \~english  @brief State of the control.
 *  \~japanese @brief 制御の状態 */
typedef struct {
	/** \~english  @brief Offset when the line was last seen.
	 *  \~japanese @brief 最後に線が見えていたときの offset */
	int32_t		offset;
	/** \~english  @brief How long all four have been white (ms).
	 *  \~japanese @brief 4 個とも白が続いている時間（ms） */
	uint32_t	white_ms;
	/** \~english  @brief How long all four have been black (ms).
	 *  \~japanese @brief 4 個とも黒が続いている時間（ms） */
	uint32_t	black_ms;
} line_follow_t;

/**
 * \~english
 * @brief Initialize the state.
 *
 * @param[out] lf State to initialize.
 * \~japanese
 * @brief 状態を初期化する
 *
 * @param[out] lf 初期化する状態
 * \~
 * @hwtested
 */
extern void	line_follow_init(line_follow_t *lf);

/**
 * \~english
 * @brief Decide the wheel speeds from one reading of the sensor.
 *
 * While all four are white, the car keeps turning toward the side where the line was last seen. While all four are black, it goes straight.
 *
 * @param[in,out] lf        State of the control.
 * @param[in] white     Four bits, one for each sensor (1: white). The order does not matter.
 * @param[in] offset    `offset` of #mbot2_quad_t.
 * @param[in] dt_ms     Time since the previous call (ms).
 * @param[out] left_rpm  Speed of the left wheel for mbot2_drive(). 0 unless the result is #LINE_RUN.
 * @param[out] right_rpm Speed of the right wheel for mbot2_drive(). 0 unless the result is #LINE_RUN.
 * @return Whether to keep running.
 * \~japanese
 * @brief センサーの 1 回分の値から車輪の速度を決める
 *
 * 4 個とも白の間は，最後に線が見えていた側へ曲がり続ける。4 個とも黒の間は，まっすぐ進む。
 *
 * @param[in,out] lf        制御の状態
 * @param[in] white     4 個の白黒（1=白）を並べた 4 ビット。並べる順は問わない
 * @param[in] offset    #mbot2_quad_t の `offset`
 * @param[in] dt_ms     前回からの時間（ms）
 * @param[out] left_rpm  mbot2_drive() に渡す左車輪の速度。 #LINE_RUN 以外では 0
 * @param[out] right_rpm mbot2_drive() に渡す右車輪の速度。 #LINE_RUN 以外では 0
 * @return 走り続けてよいか
 * \~
 * @hwtested
 */
extern line_result_t	line_follow_step(line_follow_t *lf, uint32_t white, int32_t offset,
										uint32_t dt_ms, int *left_rpm, int *right_rpm);

/** @} */

#endif /* LINE_FOLLOW_H */
