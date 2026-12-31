/*
 *  spike-rt の sample_cpp5（ライントレース）を CyberPi + mBot2 に移植したもの。
 *
 *  元: https://github.com/ETrobocon/spike-rt-RasPike-ART/tree/main/sdk/workspace/sample_cpp5
 *      （コミット 15deb481156d51a4877d92b304b9261a0e172778）
 *  Copyright (c) 2022-2023 Embedded and Real-Time Systems Laboratory,
 *              Graduate School of Information Science, Nagoya Univ., JAPAN
 *  MIT License（LICENSE）
 *
 *  使い方: 白地の黒線をセンサーの真ん中に合わせて置き，ジョイスティックを押し込んで離すと走り出す。
 *  もう一度押し込むと止まる。線から外れたときなどは，自分で止まる。止まっている間は，線からのずれ（%）
 *  を画面に出す。線が見えなければ「-」を出し，押しても走らない。
 *
 *  元との違い:
 *    - 線の追い方を esp/cyberpi_api/line_follow.c に替えた。元は 1 個のセンサーの反射光としきい値で線の
 *      縁を追うが，これは Quad RGB の 4 個から求めた線からのずれで，線の真ん中を追う。モータには，
 *      パワーではなく速度を指令する。周期は，この制御を試した 20ms にした（元は 100ms）。
 *    - 力センサーは mBot2 に無いので，ジョイスティックの押込みで始める。元は止まらないが，同じボタンと，
 *      線から外れたときなどに止まるようにした。止まった後は，また始められる。
 *    - 止めるときに tracer_task の終わりを待つ。待たないと，途中だった tracer_task が，止めた後の
 *      モータをまた回すことがある。
 *    - 固まったら再起動するように，ウォッチドッグを使う。モータは再起動したときの起動処理が止める。
 *    - SPIKE の C 言語 API（pup_motor_* など）の代わりに C++ API のクラスを，printf の代わりに syslog を使う。
 */
#include "kernel_cfg.h"
#include "app.h"
#include <t_syslog.h>
#include "LineTracer.h"

#include "Button.h"
#include "Display.h"
#include "cyberpi.h"
extern "C" {
#include "demo_restart_esp32.h"
}

using namespace cyberpi_api;

/* ポートの定義 */
static const EPort
  color_sensor_port    = EPort::PORT_MBUILD2,
  left_motor_port      = EPort::PORT_EM1,
  right_motor_port     = EPort::PORT_EM2;

/* ボタンなどを調べる周期 */
#define POLL_PERIOD    (50 * 1000)

static Button button;
static Display display;

/* 1 周期待つ */
static void wait_poll(void) {
  demo_wdt_feed();
  dly_tsk(POLL_PERIOD);
}

/* 線からのずれを表示しながら，線の上でボタンが押されるまで待つ */
static void wait_start(void) {
  while (true) {
    int32_t offset;
    const bool ready = LineTracer_IsOnLine(&offset);

    if (ready) {
      display.showNumber(offset);
    }
    else {
      display.showChar('-');
    }
    if (ready && button.isCenterPressed()) {
      return;
    }
    wait_poll();
  }
}

/* ボタンが離されるまで待つ */
static void wait_release(void) {
  while (button.isCenterPressed()) {
    wait_poll();
  }
}

/* メインタスク */
void main_task(EXINF unused) {
  STAT stat;

  (void) unused;
  demo_wdt_start(2*1000);

  /* LineTracerに構成を渡す */
  if (!LineTracer_Configure(left_motor_port, right_motor_port, color_sensor_port)) {
    syslog(LOG_ERROR, "mBot2 Shield or Quad RGB sensor not found");
  }

  while (true) {
    syslog(LOG_NOTICE, "+---------------------------------+");
    syslog(LOG_NOTICE, "|   Press the joystick to start   |");
    syslog(LOG_NOTICE, "+---------------------------------+");
    wait_start();
    wait_release();

    LineTracer_Reset();
    syslog(LOG_NOTICE, "Start Line Trace!!");

    /* ライントレースタスクの起動 */
    sta_cyc(LINE_TRACER_TASK_CYC);

    /* ボタンが押されるか，自分で止まるまで待つ */
    while (!button.isCenterPressed() && !LineTracer_IsStopped()) {
      wait_poll();
    }

    /* ライントレースタスクの終わりを待って，モータを止める */
    stp_cyc(LINE_TRACER_TASK_CYC);
    while (get_tst(LINE_TRACER_TASK, &stat) == E_OK && stat != TTS_DMT) {
      dly_tsk(1000);
    }
    LineTracer_Stop();
    syslog(LOG_NOTICE, "Stopped. communication errors %u", (uint_t) cyberpi::getErrorCount());
    wait_release();
  }
}
