/**
 * @file
 * \~english
 * @brief Ports.
 * \~japanese
 * @brief ポート
 */
#ifndef CYBERPI_CPP_API_PORT_H_
#define CYBERPI_CPP_API_PORT_H_

/**
 * \~english  @defgroup cpp_port Ports
 * \~japanese @defgroup cpp_port ポート
 * \~
 * @{
 */

/**
 * \~english
 * @brief Ports of the mBot2 Shield (the SPIKE API has PORT_A to PORT_F instead).
 *
 * The sensors on the mBuild port are daisy-chained and found by their type, so the same port is given to all of them.
 * \~japanese
 * @brief mBot2 Shield のポート（SPIKE の API では PORT_A〜PORT_F）
 *
 * mBuild ポートのセンサーは数珠つなぎで，種類で見分ける。どのセンサーにも同じポートを指定する。
 */
enum class EPort
{
	/** \~english  @brief Encoder motor port EM1 (left wheel).
	 *  \~japanese @brief エンコーダモータのポート EM1（左車輪） */
	PORT_EM1,
	/** \~english  @brief Encoder motor port EM2 (right wheel).
	 *  \~japanese @brief エンコーダモータのポート EM2（右車輪） */
	PORT_EM2,
	/** \~english  @brief mBuild port (sensors).
	 *  \~japanese @brief mBuild ポート（センサー） */
	PORT_MBUILD2,
	/** \~english  @brief Servo port S1.
	 *  \~japanese @brief サーボのポート S1 */
	PORT_S1,
	/** \~english  @brief Servo port S2.
	 *  \~japanese @brief サーボのポート S2 */
	PORT_S2,
	/** \~english  @brief Servo port S3.
	 *  \~japanese @brief サーボのポート S3 */
	PORT_S3,
	/** \~english  @brief Servo port S4.
	 *  \~japanese @brief サーボのポート S4 */
	PORT_S4
};

/** \~english  @brief Number of sensor ports.
 *  \~japanese @brief センサポート数 */
#define NUM_PORT_S (1)

/** \~english  @brief Number of motor ports.
 *  \~japanese @brief モータポート数 */
#define NUM_PORT_M (2)

/** @} */

#endif // ! CYBERPI_CPP_API_PORT_H_
