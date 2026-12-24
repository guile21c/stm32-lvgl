#include "main.h"
#include "lvgl.h"
#include "lvgl_port.h"

static void sw_cb(lv_event_t *e)
{
  lv_obj_t *sw = lv_event_get_target_obj(e);
  HAL_GPIO_WritePin(LD3_GPIO_Port, LD3_Pin,
      lv_obj_has_state(sw, LV_STATE_CHECKED) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static void slider_cb(lv_event_t *e)
{
  lv_obj_t *label = lv_event_get_user_data(e);
  lv_label_set_text_fmt(label, "Value: %d",
      (int)lv_slider_get_value(lv_event_get_target_obj(e)));
}

void app_ui_create(void)
{
  lv_obj_t *scr = lv_screen_active();

  lv_obj_t *title = lv_label_create(scr);
  lv_label_set_text(title, "LED Control");
  lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 30);

  lv_obj_t *sw = lv_switch_create(scr);
  lv_obj_set_size(sw, 90, 45);
  lv_obj_align(sw, LV_ALIGN_CENTER, 0, -40);
  lv_obj_add_event_cb(sw, sw_cb, LV_EVENT_VALUE_CHANGED, NULL);

  lv_obj_t *label = lv_label_create(scr);
  lv_label_set_text(label, "Value: 0");
  lv_obj_align(label, LV_ALIGN_CENTER, 0, 30);

  lv_obj_t *slider = lv_slider_create(scr);
  lv_obj_set_width(slider, 170);
  lv_obj_align(slider, LV_ALIGN_CENTER, 0, 70);
  lv_obj_add_event_cb(slider, slider_cb, LV_EVENT_VALUE_CHANGED, label);
}
