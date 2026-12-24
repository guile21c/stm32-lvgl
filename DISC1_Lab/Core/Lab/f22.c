#include "f22.h"
#include "task.h"
#include "queue.h"

#if defined(__has_include)
#if __has_include("lab_config.h")
#include "lab_config.h"                 /* 보드 프로젝트: LAB_FIX로 고장/수정을 고른다 */
#endif
#endif
#ifndef F22_FIX
#define F22_FIX 0
#endif

#define PRODUCE_TICKS (pdMS_TO_TICKS(F22_PRODUCE_MS) ? pdMS_TO_TICKS(F22_PRODUCE_MS) : 1)

static F22Stats stats;
static QueueHandle_t dataQ;
static TaskHandle_t producer;
static volatile uint32_t burst_left;
static volatile uint16_t model_value;   /* 화면에 반영될 모델 상태 */

const F22Stats *f22_stats(void) { return &stats; }
uint32_t f22_burst_left(void) { return burst_left; }

/* 기본 시계는 틱 해상도(1ms)다. 보드는 DWT 사이클 계수기로 다시 정의한다. */
__attribute__((weak)) uint32_t f22_now_us(void)
{
    return (uint32_t)xTaskGetTickCount() * (1000000u / configTICK_RATE_HZ);
}

static void busy_wait_us(uint32_t us)
{
    uint32_t t = f22_now_us();
    while ((uint32_t)(f22_now_us() - t) < us) { }
}

/* 샘플 한 건을 모델에 반영한다. 계산과 화면 상태 갱신을 흉내 내서 2ms가 걸린다. */
static void apply(uint16_t d)
{
    model_value = d;
    busy_wait_us(F22_APPLY_US);
    stats.applied++;
}

static void note_backlog(void)
{
    uint32_t n = (uint32_t)uxQueueMessagesWaiting(dataQ);
    if (n > stats.backlog_peak) stats.backlog_peak = n;
}

static void finish_tick(uint32_t t0, uint32_t n)
{
    uint32_t us = (uint32_t)(f22_now_us() - t0);
    stats.ticks++;
    stats.backlog_now = (uint32_t)uxQueueMessagesWaiting(dataQ);
    if (n == 0) return;                         /* 일이 없던 tick은 기록하지 않는다 */
    stats.tick_us_last = us;
    stats.batch_last = n;
    if (us > stats.tick_us_max) stats.tick_us_max = us;
    if (n > stats.batch_max) stats.batch_max = n;
}

#if F22_FIX == 0
/* ---------- 고장 코드: 큐가 빌 때까지 꺼낸다 ---------- */
void f22_model_tick(void)
{
    uint16_t d;
    uint32_t t0 = f22_now_us(), n = 0;

    note_backlog();
    while (xQueueReceive(dataQ, &d, 0) == pdTRUE) {   /* 언제 끝날지 보장이 없다 */
        apply(d);
        n++;
        note_backlog();
    }
    finish_tick(t0, n);
}
#else
/* ---------- 수정 코드: 최신값 병합과 건수/시간 예산 ---------- */
void f22_model_tick(void)
{
    uint16_t d;
    uint32_t t0 = f22_now_us(), n = 0;

    note_backlog();
    /* 1) 최신값 병합: 많이 밀렸으면 오래된 샘플은 반영하지 않고 건너뛴다 */
    while (uxQueueMessagesWaiting(dataQ) > F22_KEEP_LATEST &&
           xQueueReceive(dataQ, &d, 0) == pdTRUE)
        stats.merged++;

    /* 2) 건수와 시간 예산 안에서만 반영한다. 남은 것은 다음 tick이 이어받는다 */
    while (n < F22_BUDGET_COUNT &&
           (uint32_t)(f22_now_us() - t0) < F22_BUDGET_US &&
           xQueueReceive(dataQ, &d, 0) == pdTRUE) {
        apply(d);
        n++;
    }
    finish_tick(t0, n);
}
#endif

/* 생산자: 시작 신호를 받으면 샘플을 1ms마다 하나씩 큐에 넣는다. GUI보다 우선순위가 높다. */
static void producer_task(void *arg)
{
    (void)arg;
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        while (burst_left > 0) {
            uint16_t sample = (uint16_t)stats.produced;
            stats.produced++;
            if (xQueueSend(dataQ, &sample, 0) != pdTRUE)
                stats.dropped++;
            burst_left--;
            vTaskDelay(PRODUCE_TICKS);
        }
    }
}

BaseType_t f22_init(UBaseType_t producer_priority)
{
    dataQ = xQueueCreate(F22_QUEUE_LEN, sizeof(uint16_t));
    if (dataQ == NULL) return pdFAIL;
    return xTaskCreate(producer_task, "producer", configMINIMAL_STACK_SIZE * 2,
                       NULL, producer_priority, &producer);
}

void f22_start_burst(void)
{
    if (burst_left == 0 && producer != NULL) {
        burst_left = F22_BURST_COUNT;
        xTaskNotifyGive(producer);
    }
}

void f22_reset(void)
{
    burst_left = 0;
    vTaskDelay(pdMS_TO_TICKS(5));               /* 생산자가 루프를 빠져나갈 시간 */
    xQueueReset(dataQ);
    stats = (F22Stats){0};
}
