/*
 *  元: spike-rt の sample_cpp5（../app.cpp の先頭を参照）
 *  Copyright (c) 2022-2023 Embedded and Real-Time Systems Laboratory,
 *              Graduate School of Information Science, Nagoya Univ., JAPAN
 *  MIT License（../LICENSE）
 */
#include "app.h"
#include "LineTracer.h"
#include <t_syslog.h>

#include "Motor.h"
#include "ColorSensor.h"
#include "cyberpi.h"

using namespace cyberpi_api;

/* 1rpm = 6 度/秒 */
#define DPS_PER_RPM       (6)

/* 関数プロトタイプ宣言 */
static bool color_sensor_read(uint32_t *white, int32_t *offset);
static line_result_t steering_amount_calculation(uint32_t white, int32_t offset, int *left_rpm, int *right_rpm);
static void motor_drive_control(int left_rpm, int right_rpm);
static void stop_by_itself(const char *reason);

static Motor *fg_left_motor;
static Motor *fg_right_motor;
static ColorSensor *fg_color_sensor;

static line_follow_t fg_line;       /* 線を追う制御の状態 */
static int fg_read_errors;          /* センサーが続けて応答しなかった回数 */
static volatile bool fg_stopped;    /* 自分で止まった */

bool LineTracer_Configure(EPort left_motor_port, EPort right_motor_port, EPort color_sensor_port)
{
    fg_color_sensor = new ColorSensor(color_sensor_port, ColorSensor::EChannel::ALL);
    fg_left_motor   = new Motor(left_motor_port, Motor::EDirection::COUNTERCLOCKWISE, true);
    fg_right_motor  = new Motor(right_motor_port, Motor::EDirection::CLOCKWISE, true);

    LineTracer_Reset();
    return !fg_color_sensor->hasError() && !fg_left_motor->hasError() && !fg_right_motor->hasError();
}

void LineTracer_Reset(void)
{
    line_follow_init(&fg_line);
    fg_read_errors = 0;
    fg_stopped = false;
}

void LineTracer_Stop(void)
{
    fg_left_motor->stop();
    fg_right_motor->stop();
}

bool LineTracer_IsOnLine(int32_t *offset)
{
    uint32_t white;

    if (!color_sensor_read(&white, offset)) {
        return false;
    }
    *offset = *offset * 100 / LINE_OFFSET_FULL;
    return white != LINE_ALL_WHITE && white != LINE_ALL_BLACK;
}

bool LineTracer_IsStopped(void)
{
    return fg_stopped;
}

/* ライントレースタスク(20msec周期で関数コールされる) */
void tracer_task(EXINF unused) {

    uint32_t white;          /* 4 個の白黒 */
    int32_t  offset;         /* 線からのずれ */
    int left_rpm, right_rpm; /* 左右の車輪の速度 */

    (void) unused;
    if (fg_stopped) {
        /* 自分で止まった後は，何もしない */
    }
    else if (!color_sensor_read(&white, &offset)) {
        /* 1，2 回読めないだけなら，今の速度のまま続ける */
        if (++fg_read_errors >= MAX_READ_ERRORS) {
            stop_by_itself("no reply from the sensor");
        }
    }
    else {
        fg_read_errors = 0;

        /* 左右の車輪の速度の計算 */
        line_result_t result = steering_amount_calculation(white, offset, &left_rpm, &right_rpm);

        if (result == LINE_RUN) {
            /* 走行モータ制御 */
            motor_drive_control(left_rpm, right_rpm);
        }
        else {
            stop_by_itself((result == LINE_LOST) ? "line lost" : "all black");
        }
    }

    /* タスク終了 */
    ext_tsk();
}

/* カラーセンサ値の取得。4 個の白黒を 1 ビットずつ並べ（1 が白），線からのずれと一緒に返す */
static bool color_sensor_read(uint32_t *white, int32_t *offset) {

    const uint32_t errors = cyberpi::getErrorCount();
    ColorSensor::Values values;

    if (fg_color_sensor->hasError()) {
        return false;
    }
    fg_color_sensor->getValues(values);
    *white = 0;
    for (int i = 0; i < ColorSensor::NUM_CHANNELS; i++) {
        *white |= values.white[i] ? 1U << i : 0U;
    }
    *offset = values.offset;
    return cyberpi::getErrorCount() == errors;  /* 読めなければ，値は前回のもの */
}

/* 左右の車輪の速度の計算。線からのずれに比例した差を付ける（esp/cyberpi_api/line_follow.c） */
static line_result_t steering_amount_calculation(uint32_t white, int32_t offset, int *left_rpm, int *right_rpm) {

    return line_follow_step(&fg_line, white, offset, LINE_TRACER_PERIOD / 1000, left_rpm, right_rpm);
}

/* 走行モータ制御 */
static void motor_drive_control(int left_rpm, int right_rpm) {

    fg_left_motor->setSpeed(left_rpm * DPS_PER_RPM);
    fg_right_motor->setSpeed(right_rpm * DPS_PER_RPM);
}

static void stop_by_itself(const char *reason) {

    LineTracer_Stop();
    fg_stopped = true;
    syslog(LOG_NOTICE, "Stopped by itself: %s", reason);
}
