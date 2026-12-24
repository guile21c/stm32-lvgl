/* F22: Model tick이 큐를 끝까지 비우는 고장과 그 수정.
 * 이 모듈은 HAL 없이 FreeRTOS API만 쓴다.
 * F22_FIX=0 이면 고장 코드, F22_FIX=1 이면 수정 코드로 빌드된다. */
#ifndef F22_H
#define F22_H
#include <stdint.h>
#include "FreeRTOS.h"

/* 시험 조건. 생산이 소비보다 빠르다: 1ms에 1건 들어오고, 1건 처리에 2ms가 든다. */
#define F22_QUEUE_LEN     256      /* 데이터 큐 길이 */
#define F22_BURST_COUNT   400      /* 한 번 시작하면 보내는 샘플 수 */
#define F22_PRODUCE_MS    1        /* 샘플 간격 */
#define F22_APPLY_US      2000     /* apply() 한 건의 처리 시간 */

/* 수정 빌드의 정책 */
#define F22_BUDGET_COUNT  4        /* 한 tick이 처리할 최대 건수 */
#define F22_BUDGET_US     10000    /* 한 tick이 쓸 최대 시간 */
#define F22_KEEP_LATEST   8        /* 이보다 밀리면 오래된 것은 건너뛴다 */

typedef struct {
    uint32_t produced;       /* 생산자가 만든 샘플 수 */
    uint32_t dropped;        /* 큐가 가득 차서 넣지 못한 수 */
    uint32_t applied;        /* tick이 apply()한 수 */
    uint32_t merged;         /* 최신값 병합으로 건너뛴 수 */
    uint32_t ticks;          /* tick 호출 횟수 */
    uint32_t tick_us_last;   /* 일을 한 마지막 tick의 실행 시간 */
    uint32_t tick_us_max;    /* tick 실행 시간의 최댓값 */
    uint32_t batch_last;     /* 일을 한 마지막 tick이 처리한 개수 */
    uint32_t batch_max;      /* 한 tick이 처리한 개수의 최댓값 */
    uint32_t backlog_now;    /* 마지막 tick이 끝난 뒤 큐에 남은 수 */
    uint32_t backlog_peak;   /* tick이 본 큐 백로그의 최댓값 */
} F22Stats;

/* 큐와 생산자 태스크를 만든다. 스케줄러 시작 전에 부른다. */
BaseType_t f22_init(UBaseType_t producer_priority);

/* 생산자에게 샘플 F22_BURST_COUNT개를 빠르게 보내라고 한다. 이미 보내는 중이면 무시한다. */
void f22_start_burst(void);

/* Model tick. GUI 태스크가 프레임마다 한 번 부른다. */
void f22_model_tick(void);

const F22Stats *f22_stats(void);

/* 남은 샘플 수 */
uint32_t f22_burst_left(void);

/* 계수기를 0으로 만들고 큐를 비운다. GUI 태스크에서 부른다. */
void f22_reset(void);

/* 마이크로초 시계. 기본은 틱 해상도이고, 보드 코드가 같은 이름으로 다시 정의한다. */
uint32_t f22_now_us(void);
#endif
