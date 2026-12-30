/**
 * @file
 * \~english
 * @brief C API for CyberPi and mBot2: include this header to use everything.
 *
 * | Header | Contents |
 * |---|---|
 * | cyberpi_port.h | Initialization and waiting |
 * | cyberpi_board.h | Buttons and joystick, RGB LEDs, amplifier |
 * | cyberpi_lcd.h | LCD: fill, image, text |
 * | cyberpi_imu.h | Acceleration, angular velocity, tilt, heading (yaw) |
 * | cyberpi_light.h | Light sensor |
 * | cyberpi_audio.h | Speaker and microphone |
 * | audio_dsp.h | Sound generation and analysis |
 * | mbot2_uart.h | UART to the mBot2: initialization and waiting |
 * | mbot2_shield.h | Wheels, motors, servos, LED strips, multifunction ports, power |
 * | mbot2_sensor.h | Ultrasonic sensor and Quad RGB sensor |
 * | mbot2_dev.h | Finding devices, receiving automatic reports, other commands |
 * | line_follow.h | Control for following a black line on white (does not touch the hardware) |
 * | arm_jog.h | Moving a servo little by little with keys (does not touch the hardware) |
 *
 * Rules:
 * - No interrupts and no locking are used. Call everything from one task.
 * - No floating point is used. Values with a fraction are passed as integers, for example multiplied by 1000. See each function.
 * \~japanese
 * @brief CyberPi + mBot2 の C 言語 API。これを 1 つ読み込めば全部使える
 *
 * | ヘッダ | 内容 |
 * |---|---|
 * | cyberpi_port.h | 初期化と待ち |
 * | cyberpi_board.h | ボタン・ジョイスティック，RGB LED，アンプ |
 * | cyberpi_lcd.h | 液晶（塗りつぶし，画像，文字） |
 * | cyberpi_imu.h | 加速度，角速度，傾き，向き（yaw） |
 * | cyberpi_light.h | 光センサー |
 * | cyberpi_audio.h | スピーカー，マイク |
 * | audio_dsp.h | 音の生成と分析 |
 * | mbot2_uart.h | mBot2 とつなぐ UART の初期化と待ち |
 * | mbot2_shield.h | 車輪，モータ，サーボ，LED テープ，多機能ポート，電源 |
 * | mbot2_sensor.h | 超音波センサー，Quad RGB センサー |
 * | mbot2_dev.h | 装置の検出，自動送信の受信，そのほかの命令 |
 * | line_follow.h | 白地の黒線を追う制御（ハードウェアに触らない） |
 * | arm_jog.h | サーボをキーで少しずつ動かす（ハードウェアに触らない） |
 *
 * 決まり:
 * - 割込みを使わず，排他もしない。すべて 1 つのタスクから呼ぶこと。
 * - 浮動小数点を使わない。小数のある値は 1000 倍などの整数で渡す（各関数の説明を参照）。
 */
#ifndef CYBERPI_API_H
#define CYBERPI_API_H

#ifdef __cplusplus
extern "C" {
#endif

#include "arm_jog.h"
#include "audio_dsp.h"
#include "cyberpi_audio.h"
#include "cyberpi_board.h"
#include "cyberpi_imu.h"
#include "cyberpi_lcd.h"
#include "cyberpi_light.h"
#include "cyberpi_port.h"
#include "line_follow.h"
#include "mbot2_dev.h"
#include "mbot2_sensor.h"
#include "mbot2_shield.h"
#include "mbot2_uart.h"

#ifdef __cplusplus
}
#endif

#endif /* CYBERPI_API_H */
