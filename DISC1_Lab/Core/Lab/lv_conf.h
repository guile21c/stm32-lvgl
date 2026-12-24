/* 보드(STM32F429I-DISC1)용 LVGL 설정. 여기 없는 항목은 LVGL 기본값을 쓴다. */
#ifndef LV_CONF_H
#define LV_CONF_H
#define LV_COLOR_DEPTH 32            /* BSP가 LTDC 레이어를 ARGB8888로 잡는다 */
#define LV_MEM_SIZE (48 * 1024U)
#define LV_USE_OS LV_OS_NONE         /* LVGL 호출은 GUI 태스크 하나에서만 한다 */
#define LV_FONT_MONTSERRAT_10 1
#define LV_FONT_MONTSERRAT_12 1
#define LV_FONT_MONTSERRAT_14 1
#define LV_FONT_MONTSERRAT_16 1
#define LV_FONT_MONTSERRAT_28 1
#define LV_FONT_MONTSERRAT_36 1
#define LV_FONT_DEFAULT &lv_font_montserrat_12
#define LV_USE_LOG 0
#define LV_BUILD_EXAMPLES 0
#endif
