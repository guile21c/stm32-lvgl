/* F22: Model tick이 계속 들어오는 큐를 끝까지 비운다 */
#include "lab_config.h"
#if LAB == 22
#include "lab.h"
#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "f22.h"
#include "f22_ui.h"
#include <string.h>

#define PRODUCER_PRIORITY 3      /* GUI 태스크(1)보다 높다: 큐 비우는 중에도 샘플이 들어온다 */
#define FRAME_MS 50              /* 이 간격보다 늦게 돌아오면 그 프레임들을 못 그린 것으로 센다 */

static uint32_t late_frames;

/* 마이크로초 시계: DWT 사이클 계수기. GUI 태스크에서만 부르고, 23초 안에 한 번은 불러야 한다 */
uint32_t f22_now_us(void)
{
    static uint32_t last;
    static uint64_t cycles;
    uint32_t c = DWT->CYCCNT;
    cycles += (uint32_t)(c - last);
    last = c;
    return (uint32_t)(cycles / (SystemCoreClock / 1000000u));
}

static volatile bool start_pending;
/* 버튼은 신호만 남긴다. 생산은 다음 tick 직전에 시작해서, 화면 그리기에 걸린 시간과 상관없이 매번 같은 조건으로 잰다 */
static void on_start(void) { start_pending = true; }

static void on_reset(void)
{
    start_pending = false;
    f22_reset();
    late_frames = 0;
}

void lab_init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    f22_init(PRODUCER_PRIORITY);
}

void lab_ui_create(void)
{
    static const F22UiCallbacks cb = { on_start, on_reset };
    f22_ui_create(LAB_FIX, &cb);
}

/* GUI 태스크가 프레임마다 부른다. 여기서 부르는 f22_model_tick()이 Model tick이다. */
void lab_ui_poll(void)
{
    static F22UiView shown;
    F22UiView v;
    const F22Stats *s = f22_stats();
    uint32_t t0, us;

    memset(&v, 0, sizeof v);
    if (start_pending) { start_pending = false; f22_start_burst(); }

    /* Model tick이 한 프레임(50ms)보다 오래 걸리면, 그동안 그리지 못한 프레임 수를 더한다 */
    t0 = f22_now_us();
    f22_model_tick();
    us = f22_now_us() - t0;
    if (us > FRAME_MS * 1000u)
        late_frames += us / (FRAME_MS * 1000u);

    v.tick_max_ms   = (s->tick_us_max + 500u) / 1000u;
    v.batch_max     = s->batch_max;
    v.backlog_peak  = s->backlog_peak;
    v.late_frames   = late_frames;
    v.last_tick_ms  = (s->tick_us_last + 500u) / 1000u;
    v.queue_now     = s->backlog_now;
    v.started       = (s->produced != 0);
    if (memcmp(&v, &shown, sizeof v) != 0) {
        shown = v;
        f22_ui_set_view(&v);
    }
}
#endif
