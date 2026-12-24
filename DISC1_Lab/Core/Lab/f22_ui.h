/* F22 화면. 모든 함수는 GUI 태스크에서만 부른다(LVGL은 스레드 안전하지 않다). */
#ifndef F22_UI_H
#define F22_UI_H
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    void (*on_start)(void);            /* START LOAD 터치 */
    void (*on_reset)(void);            /* RESET 터치 */
} F22UiCallbacks;

typedef struct {
    uint32_t tick_max_ms;      /* tick 한 번의 최대 실행 시간 */
    uint32_t batch_max;        /* 한 tick이 처리한 최대 개수 */
    uint32_t backlog_peak;     /* 큐 백로그 최댓값 */
    uint32_t late_frames;      /* 제때 그리지 못한 프레임 수 */
    uint32_t last_tick_ms;     /* 마지막 tick의 실행 시간 */
    uint32_t queue_now;        /* 지금 큐에 남은 수 */
    bool     started;          /* 부하를 한 번이라도 시작했는가 */
} F22UiView;

void f22_ui_create(bool fix, const F22UiCallbacks *cb);
void f22_ui_set_view(const F22UiView *v);
#endif
