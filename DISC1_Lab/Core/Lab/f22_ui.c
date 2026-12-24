#include "f22_ui.h"
#include "lvgl.h"

#define C_BG    0x0f172a
#define C_PANEL 0x1e293b
#define C_TEXT  0xe5e7eb
#define C_MUTED 0x94a3b8
#define C_RED   0xf87171
#define C_GREEN 0x4ade80
#define C_BLUE  0x38bdf8

/* 색 판정 기준: 한 프레임을 16ms로 본다 */
#define OK_TICK_MS   16
#define OK_BATCH     16
#define OK_BACKLOG   64

static lv_obj_t *num[4], *status_label;
static F22UiCallbacks cbs;

static lv_obj_t *box(lv_obj_t *parent, int x, int y, int w, int h, uint32_t color, int radius)
{
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_set_style_bg_color(o, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(o, radius, 0);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    return o;
}

static lv_obj_t *text(lv_obj_t *parent, const char *s, const lv_font_t *font, uint32_t color)
{
    lv_obj_t *l = lv_label_create(parent);
    lv_label_set_text(l, s);
    lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
    return l;
}

static void start_clicked(lv_event_t *e) { (void)e; if (cbs.on_start) cbs.on_start(); }
static void reset_clicked(lv_event_t *e) { (void)e; if (cbs.on_reset) cbs.on_reset(); }

static void button(lv_obj_t *scr, int x, int y, int w, int h, uint32_t bg, uint32_t fg,
                   const char *label, lv_event_cb_t cb)
{
    lv_obj_t *b = box(scr, x, y, w, h, bg, 4);
    lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_opa(b, LV_OPA_70, LV_STATE_PRESSED);
    lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, NULL);
    lv_obj_center(text(b, label, &lv_font_montserrat_12, fg));
}

static void heartbeat_x(void *obj, int32_t x) { lv_obj_set_x(obj, x); }

void f22_ui_create(bool fix, const F22UiCallbacks *cb)
{
    static const char *names[4] = { "TICK MAX (ms)", "BATCH MAX", "BACKLOG PEAK", "LATE FRAMES" };
    lv_obj_t *scr = lv_screen_active();
    if (cb) cbs = *cb;

    lv_obj_set_style_bg_color(scr, lv_color_hex(C_BG), 0);
    lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    /* 제목 줄 */
    lv_obj_t *bar = box(scr, 0, 0, 240, 26, C_PANEL, 0);
    lv_obj_align(text(bar, "F22 MODEL TICK", &lv_font_montserrat_12, C_TEXT), LV_ALIGN_LEFT_MID, 8, 0);
    lv_obj_t *tag = box(bar, 0, 0, 34, 16, fix ? 0x15803d : 0xb91c1c, 3);
    lv_obj_align(tag, LV_ALIGN_RIGHT_MID, -8, 0);
    lv_obj_center(text(tag, fix ? "FIX" : "BUG", &lv_font_montserrat_10, 0xffffff));

    /* 계수기 넷 (2 x 2) */
    for (int i = 0; i < 4; i++) {
        lv_obj_t *cell = box(scr, 10 + (i % 2) * 114, 34 + (i / 2) * 60, 106, 54, C_PANEL, 4);
        num[i] = text(cell, "0", &lv_font_montserrat_28, C_TEXT);
        lv_obj_align(num[i], LV_ALIGN_TOP_MID, 0, 4);
        lv_obj_align(text(cell, names[i], &lv_font_montserrat_10, C_MUTED), LV_ALIGN_BOTTOM_MID, 0, -4);
    }

    /* 마지막 tick과 지금 큐 */
    lv_obj_t *st = box(scr, 10, 156, 220, 26, C_PANEL, 4);
    status_label = text(st, "LAST 0 ms   QUEUE 0", &lv_font_montserrat_12, C_MUTED);
    lv_obj_center(status_label);

    /* 시험 조건과 정책 */
    lv_obj_set_pos(text(scr, "IN / OUT", &lv_font_montserrat_12, C_MUTED), 10, 190);
    lv_obj_align(text(scr, "1/ms vs 0.5/ms", &lv_font_montserrat_14, C_TEXT), LV_ALIGN_TOP_RIGHT, -10, 188);
    lv_obj_set_pos(text(scr, "Tick policy", &lv_font_montserrat_12, C_MUTED), 10, 210);
    lv_obj_align(text(scr, fix ? "budget 4 + latest" : "drain until empty", &lv_font_montserrat_14, C_TEXT),
                 LV_ALIGN_TOP_RIGHT, -10, 208);

    /* 동작 표시: lv_timer_handler()가 도는 동안만 움직인다. tick이 길어지면 멈춘다 */
    lv_obj_set_pos(text(scr, "GUI task alive", &lv_font_montserrat_10, C_MUTED), 10, 232);
    lv_obj_t *track = box(scr, 10, 246, 220, 14, C_PANEL, 7);
    lv_obj_t *knob = box(track, 0, 0, 66, 14, C_BLUE, 7);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, knob);
    lv_anim_set_exec_cb(&a, heartbeat_x);
    lv_anim_set_values(&a, 0, 220 - 66);
    lv_anim_set_duration(&a, 900);
    lv_anim_set_playback_duration(&a, 900);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_start(&a);

    button(scr, 10, 268, 150, 42, C_BLUE, C_BG, "START LOAD", start_clicked);
    button(scr, 166, 268, 64, 42, 0x334155, C_TEXT, "RESET", reset_clicked);
}

static void put(int i, uint32_t value, bool bad, bool started)
{
    lv_label_set_text_fmt(num[i], "%lu", (unsigned long)value);
    lv_obj_set_style_text_color(num[i], lv_color_hex(!started ? C_TEXT : bad ? C_RED : C_GREEN), 0);
}

void f22_ui_set_view(const F22UiView *v)
{
    put(0, v->tick_max_ms, v->tick_max_ms > OK_TICK_MS, v->started);
    put(1, v->batch_max, v->batch_max > OK_BATCH, v->started);
    put(2, v->backlog_peak, v->backlog_peak > OK_BACKLOG, v->started);
    put(3, v->late_frames, v->late_frames > 0, v->started);
    lv_label_set_text_fmt(status_label, "LAST %lu ms   QUEUE %lu",
                          (unsigned long)v->last_tick_ms, (unsigned long)v->queue_now);
}
