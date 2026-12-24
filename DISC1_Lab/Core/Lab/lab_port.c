/* LVGL을 STM32F429I-DISC1에 붙이는 부분: 화면 내보내기, 터치 읽기, GUI 태스크 */
#include "lab.h"
#include "lab_config.h"
#include <string.h>
#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "lvgl.h"
#include "stm32f429i_discovery_lcd.h"
#include "stm32f429i_discovery_ts.h"

#define LCD_W 240
#define LCD_H 320
#define DRAW_LINES 20

static uint32_t draw_buf[LCD_W * DRAW_LINES];

static void flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px)
{
    const uint32_t *src = (const uint32_t *)px;
    uint32_t *fb = (uint32_t *)LCD_FRAME_BUFFER;
    int32_t w = lv_area_get_width(area);

    for (int32_t y = area->y1; y <= area->y2; y++) {
        uint32_t *dst = fb + y * LCD_W + area->x1;
        for (int32_t x = 0; x < w; x++)
            *dst++ = *src++ | 0xFF000000u;      /* 레이어 알파를 불투명으로 */
    }
    lv_display_flush_ready(disp);
}

static uint8_t ts_ready;

/* 플래시 직후 리셋이 터치 칩(I2C3)과 통신하던 도중에 걸리면 칩이 SDA를 붙잡은 채 남는다.
 * 그러면 전원을 다시 넣기 전까지 터치 초기화가 계속 실패한다. SCL을 손으로 흔들어 풀어 준다. */
static void i2c3_unstick(void)
{
    GPIO_InitTypeDef g = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    g.Pin = GPIO_PIN_8; g.Mode = GPIO_MODE_OUTPUT_OD; g.Pull = GPIO_PULLUP; g.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_SET);
    HAL_GPIO_Init(GPIOA, &g);                       /* SCL = PA8 */
    g.Pin = GPIO_PIN_9;
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, GPIO_PIN_SET);
    HAL_GPIO_Init(GPIOC, &g);                       /* SDA = PC9 */
    for (int i = 0; i < 18; i++) {                  /* 클럭 9번 */
        HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_8);
        for (volatile int d = 0; d < 400; d++) {}
    }
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, GPIO_PIN_RESET);   /* STOP: SCL 높을 때 SDA 올림 */
    for (volatile int d = 0; d < 400; d++) {}
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, GPIO_PIN_SET);
    for (volatile int d = 0; d < 400; d++) {}
    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_8);
    HAL_GPIO_DeInit(GPIOC, GPIO_PIN_9);
}


#ifdef LAB_VTOUCH
/* 촬영 전 무인 점검 전용(빌드 도구가 LAB_VTOUCH를 켤 때만 들어간다). 수강생 빌드에는 없다.
 * 호스트가 ST-LINK로 g_vt에 글자나 좌표를 써 넣고 req를 올리면, GUI 태스크가 그 글자를 찾아 손가락처럼 누른다. */
typedef struct {
    volatile uint32_t magic;        /* 0x56544348 'VTCH' */
    volatile uint32_t req, ack;     /* req != ack 이면 할 일이 있다 */
    volatile char     label[40];    /* 누를 글자. 비어 있으면 x, y 좌표를 누른다 */
    volatile int16_t  x, y;
    volatile uint16_t taps;         /* 누를 횟수 */
    volatile uint8_t  found;        /* 1: 찾아서 눌렀다, 2: 못 찾았다 */
    volatile uint8_t  phase;
    volatile uint32_t loop_ms_max, render_ms_max, poll_ms_max, loops, over50;   /* GUI 루프 시간 */
    volatile uint32_t lab, fix;      /* 지금 돌고 있는 빌드 (점검기가 올바른 펌웨어인지 확인한다) */
} LabVTouch;
volatile LabVTouch g_vt = { .magic = 0x56544348u, .lab = LAB, .fix = LAB_FIX };

static int vt_match(lv_obj_t *o, const char *want, lv_area_t *out, size_t *best)
{
    int hit = 0;
    if (lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN)) return 0;
    if (lv_obj_check_type(o, &lv_label_class)) {
        const char *t = lv_label_get_text(o);
        if (t && strstr(t, want)) {
            /* 점수가 낮을수록 먼저: 이벤트 콜백이 붙은 객체(버튼, 토글)의 라벨, 글자가 정확히 같은 라벨, 짧은 라벨 순 */
            lv_obj_t *p = o;
            while (p && p != lv_screen_active() && lv_obj_get_event_count(p) == 0) p = lv_obj_get_parent(p);
            int clickable = (p != NULL && p != lv_screen_active());
            size_t score = strlen(t) + (clickable ? 0 : 1000) + (strcmp(t, want) == 0 ? 0 : 100);
            if (score < *best) { *best = score; lv_obj_get_coords(clickable ? p : o, out); hit = 1; }
        }
    }
    uint32_t cnt = lv_obj_get_child_count(o);
    for (uint32_t i = 0; i < cnt; i++) hit |= vt_match(lv_obj_get_child(o, (int32_t)i), want, out, best);
    return hit;
}

/* 눌렀으면 1 (data를 채움), 할 일이 없으면 0 */
static int vt_step(lv_indev_data_t *data)
{
    static int32_t px, py; static uint16_t left; static uint8_t cnt;
    if (g_vt.req == g_vt.ack) return 0;
    if (g_vt.phase == 0) {
        char want[41]; size_t i;
        for (i = 0; i < 40 && g_vt.label[i]; i++) want[i] = g_vt.label[i];
        want[i] = 0;
        if (want[0]) {
            lv_area_t a; size_t best = (size_t)-1;
            lv_obj_update_layout(lv_screen_active());
            if (!vt_match(lv_screen_active(), want, &a, &best)) { g_vt.found = 2; g_vt.ack = g_vt.req; return 0; }
            px = (a.x1 + a.x2) / 2; py = (a.y1 + a.y2) / 2;
        } else { px = g_vt.x; py = g_vt.y; }
        g_vt.x = (int16_t)px; g_vt.y = (int16_t)py;
        left = g_vt.taps ? g_vt.taps : 1; cnt = 0; g_vt.phase = 1;
    }
    data->point.x = px; data->point.y = py;
    if (g_vt.phase == 1) {                      /* 누름 4번 읽기 */
        data->state = LV_INDEV_STATE_PRESSED;
        if (++cnt >= 4) { cnt = 0; g_vt.phase = 2; }
    } else {                                    /* 뗌 4번 읽기 */
        data->state = LV_INDEV_STATE_RELEASED;
        if (++cnt >= 4) {
            cnt = 0;
            if (--left == 0) { g_vt.phase = 0; g_vt.found = 1; g_vt.ack = g_vt.req; }
            else g_vt.phase = 1;
        }
    }
    return 1;
}
#endif

static void touch_cb(lv_indev_t *indev, lv_indev_data_t *data)
{
    static int32_t x, y;
    TS_StateTypeDef ts;
    (void)indev;
#ifdef LAB_VTOUCH
    if (vt_step(data)) return;
#endif

    /* 터치 칩 초기화가 실패하면 드라이버 포인터가 비어 있다. 그대로 읽으면 멈추므로 다시 시도한다. */
    if (!ts_ready) {
        static uint32_t tries;
        if ((tries++ & 63u) == 0u) ts_ready = (BSP_TS_Init(LCD_W, LCD_H) == TS_OK);
        if (!ts_ready) { data->state = LV_INDEV_STATE_RELEASED; data->point.x = x; data->point.y = y; return; }
    }
    BSP_TS_GetState(&ts);
    if (ts.TouchDetected) {
        x = ts.X;
        y = ts.Y;
        data->state = LV_INDEV_STATE_PRESSED;
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }
    data->point.x = x;
    data->point.y = y;
}

static uint32_t tick_cb(void) { return (uint32_t)xTaskGetTickCount(); }

static void gui_task(void *arg)
{
    (void)arg;
    lv_init();
    lv_tick_set_cb(tick_cb);

    lv_display_t *disp = lv_display_create(LCD_W, LCD_H);
    lv_display_set_buffers(disp, draw_buf, NULL, sizeof draw_buf, LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(disp, flush_cb);

    lv_indev_t *touch = lv_indev_create();
    lv_indev_set_type(touch, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(touch, touch_cb);

    lab_ui_create();
    for (;;) {
#ifdef LAB_VTOUCH
        static TickType_t prev;
        TickType_t t0 = xTaskGetTickCount();
        if (prev) { uint32_t d = (uint32_t)(t0 - prev) * portTICK_PERIOD_MS; if (d > g_vt.loop_ms_max) g_vt.loop_ms_max = d; if (d > 50u) g_vt.over50++; }
        prev = t0; g_vt.loops++;
#endif
        lab_ui_poll();
#ifdef LAB_VTOUCH
        TickType_t t1 = xTaskGetTickCount();
        if ((uint32_t)(t1 - t0) > g_vt.poll_ms_max) g_vt.poll_ms_max = (uint32_t)(t1 - t0);
#endif
        lv_timer_handler();
#ifdef LAB_VTOUCH
        TickType_t t2 = xTaskGetTickCount();
        if ((uint32_t)(t2 - t1) > g_vt.render_ms_max) g_vt.render_ms_max = (uint32_t)(t2 - t1);
#endif
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

void lab_board_init(void)
{
    RCC_PeriphCLKInitTypeDef lcd_clk = {0};

    BSP_LCD_Init();

    /* LCD 클럭을 6MHz로 다시 맞춘다. BSP는 PLL 입력 1MHz(PLLM=8)를 가정하지만
     * CubeMX가 만든 클럭은 2MHz(PLLM=4)이고, HAL_LTDC_MspInit()이 값을 또 바꿔 놓는다.
     * 2MHz x 96 = 192MHz, /4 = 48MHz, /8 = 6MHz */
    lcd_clk.PeriphClockSelection = RCC_PERIPHCLK_LTDC;
    lcd_clk.PLLSAI.PLLSAIN = 96;
    lcd_clk.PLLSAI.PLLSAIR = 4;
    lcd_clk.PLLSAIDivR = RCC_PLLSAIDIVR_8;
    HAL_RCCEx_PeriphCLKConfig(&lcd_clk);

    BSP_LCD_LayerDefaultInit(0, LCD_FRAME_BUFFER);
    BSP_LCD_SelectLayer(0);
    BSP_LCD_Clear(LCD_COLOR_BLACK);
    BSP_LCD_DisplayOn();
    i2c3_unstick();
    ts_ready = (BSP_TS_Init(LCD_W, LCD_H) == TS_OK);
}

void lab_start(void)
{
    lab_init();
    xTaskCreate(gui_task, "gui", 3072, NULL, 1, NULL);
}

void lab_button_irq_enable(uint32_t preempt_priority)
{
    GPIO_InitTypeDef pin = { .Pin = GPIO_PIN_0, .Mode = GPIO_MODE_IT_RISING, .Pull = GPIO_NOPULL };
    HAL_GPIO_Init(GPIOA, &pin);
    HAL_NVIC_SetPriority(EXTI0_IRQn, preempt_priority, 0);
    HAL_NVIC_EnableIRQ(EXTI0_IRQn);
}

/* 정적 할당이 켜져 있으면 타이머 태스크의 메모리를 응용 쪽에서 내줘야 한다 */
void vApplicationGetTimerTaskMemory(StaticTask_t **tcb, StackType_t **stack, uint32_t *stack_words)
{
    static StaticTask_t timer_tcb;
    static StackType_t timer_stack[configTIMER_TASK_STACK_DEPTH];
    *tcb = &timer_tcb;
    *stack = timer_stack;
    *stack_words = configTIMER_TASK_STACK_DEPTH;
}
