/*
 *  元: spike-rt の sample_cpp5（../app.cpp の先頭を参照）
 *  Copyright (c) 2022-2023 Embedded and Real-Time Systems Laboratory,
 *              Graduate School of Information Science, Nagoya Univ., JAPAN
 *  MIT License（../LICENSE）
 *
 *  走行基準スピードなどは，線を追う制御 esp/cyberpi_api/line_follow.h にある（LINE_BASE_RPM など）。
 */
#ifndef LINETRACER_H
#define LINETRACER_H

#include <cstdint>
#include "Port.h"

/* センサーが続けて応答しなければ止まる回数 */
#define MAX_READ_ERRORS   (3)

/* 使うポートを設定する。最初に 1 回だけ呼ぶ。見つからない装置があれば false */
extern bool LineTracer_Configure(EPort left_motor_port, EPort right_motor_port, EPort color_sensor_port);

/* 走り出す前の状態に戻す。ライントレースタスクを起動する前に呼ぶ */
extern void LineTracer_Reset(void);

/* モータを止める。ライントレースタスクが終わってから呼ぶ */
extern void LineTracer_Stop(void);

/* 線が見えていれば true を返し，線からのずれ（%。負なら車体が線の左，正なら右）を offset に入れる */
extern bool LineTracer_IsOnLine(int32_t *offset);

/* 線から外れるなどして，自分で止まったか */
extern bool LineTracer_IsStopped(void);

#endif /* LINETRACER_H */
