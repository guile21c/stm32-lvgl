#include "main.h"
#include "lvgl.h"
#include "lvgl_port.h"
#include <string.h>

extern SPI_HandleTypeDef hspi5;
extern I2C_HandleTypeDef hi2c3;

#define LCD_W     240
#define LCD_H     320
#define LCD_FB    ((uint16_t *)0xD0000000)
#define TS_ADDR   0x82

/* ---------- ILI9341 ---------- */
static void lcd_write(GPIO_PinState dc, const uint8_t *d, uint16_t n)
{
  HAL_GPIO_WritePin(WRX_DCX_GPIO_Port, WRX_DCX_Pin, dc);
  HAL_GPIO_WritePin(CSX_GPIO_Port, CSX_Pin, GPIO_PIN_RESET);
  if (HAL_SPI_Transmit(&hspi5, (uint8_t *)d, n, 100) != HAL_OK) Error_Handler();
  HAL_GPIO_WritePin(CSX_GPIO_Port, CSX_Pin, GPIO_PIN_SET);
}

/* 형식: 명령, 데이터 개수, 데이터... */
static const uint8_t init_seq[] = {
  0xCA, 3, 0xC3, 0x08, 0x50,
  0xCF, 3, 0x00, 0xC1, 0x30,
  0xED, 4, 0x64, 0x03, 0x12, 0x81,
  0xE8, 3, 0x85, 0x00, 0x78,
  0xCB, 5, 0x39, 0x2C, 0x00, 0x34, 0x02,
  0xF7, 1, 0x20,
  0xEA, 2, 0x00, 0x00,
  0xB1, 2, 0x00, 0x1B,
  0xC0, 1, 0x10,
  0xC1, 1, 0x10,
  0xC5, 2, 0x45, 0x15,
  0xC7, 1, 0x90,
  0x36, 1, 0xC8,
  0xF2, 1, 0x00,
  0xB0, 1, 0xC2,
  0xB6, 4, 0x0A, 0xA7, 0x27, 0x04,
  0x2A, 4, 0x00, 0x00, 0x00, 0xEF,
  0x2B, 4, 0x00, 0x00, 0x01, 0x3F,
  0xF6, 3, 0x01, 0x00, 0x06,
  0x26, 1, 0x01,
  0xE0, 15, 0x0F,0x29,0x24,0x0C,0x0E,0x09,0x4E,0x78,0x3C,0x09,0x13,0x05,0x17,0x11,0x00,
  0xE1, 15, 0x00,0x16,0x1B,0x04,0x11,0x07,0x31,0x33,0x42,0x05,0x0C,0x0A,0x28,0x2F,0x0F,
};

void lcd_panel_init(void)
{
  /* 자이로가 SPI5를 공유하므로 두 CS를 모두 비활성화한다 */
  HAL_GPIO_WritePin(NCS_MEMS_SPI_GPIO_Port, NCS_MEMS_SPI_Pin, GPIO_PIN_SET);
  HAL_GPIO_WritePin(CSX_GPIO_Port, CSX_Pin, GPIO_PIN_SET);
  HAL_GPIO_WritePin(RDX_GPIO_Port, RDX_Pin, GPIO_PIN_SET);

  memset(LCD_FB, 0, LCD_W * LCD_H * 2);
  HAL_Delay(120);

  for (size_t i = 0; i < sizeof(init_seq); ) {
    uint8_t n = init_seq[i + 1];
    lcd_write(GPIO_PIN_RESET, &init_seq[i], 1);
    lcd_write(GPIO_PIN_SET, &init_seq[i + 2], n);
    i += 2U + n;
  }

  uint8_t c = 0x11;
  lcd_write(GPIO_PIN_RESET, &c, 1);
  HAL_Delay(200);
  c = 0x29;
  lcd_write(GPIO_PIN_RESET, &c, 1);
  c = 0x2C;
  lcd_write(GPIO_PIN_RESET, &c, 1);
}

/* ---------- STMPE811 터치 ---------- */
static void ts_wr(uint8_t reg, uint8_t v)
{
  HAL_I2C_Mem_Write(&hi2c3, TS_ADDR, reg, I2C_MEMADD_SIZE_8BIT, &v, 1, 10);
}

static HAL_StatusTypeDef ts_rd(uint8_t reg, uint8_t *d, uint16_t n)
{
  return HAL_I2C_Mem_Read(&hi2c3, TS_ADDR, reg, I2C_MEMADD_SIZE_8BIT, d, n, 10);
}

static void ts_init(void)
{
  ts_wr(0x03, 0x02); HAL_Delay(10);
  ts_wr(0x03, 0x00); HAL_Delay(2);
  ts_wr(0x04, 0x00);
  ts_wr(0x17, 0x00);
  ts_wr(0x20, 0x49); HAL_Delay(2);
  ts_wr(0x21, 0x01);
  ts_wr(0x41, 0x9A);
  ts_wr(0x4A, 0x01);
  ts_wr(0x4B, 0x01);
  ts_wr(0x4B, 0x00);
  ts_wr(0x56, 0x01);
  ts_wr(0x58, 0x01);
  ts_wr(0x40, 0x01);
  ts_wr(0x0B, 0xFF);
}

static void touch_read_cb(lv_indev_t *indev, lv_indev_data_t *data)
{
  static int32_t lx, ly;
  uint8_t st = 0, cnt = 0, d[3];
  (void)indev;

  data->state = LV_INDEV_STATE_RELEASED;
  if (ts_rd(0x40, &st, 1) == HAL_OK && (st & 0x80)) {
    data->state = LV_INDEV_STATE_PRESSED;
    if (ts_rd(0x4C, &cnt, 1) == HAL_OK && cnt > 0 && ts_rd(0xD7, d, 3) == HAL_OK) {
      int32_t x = (d[0] << 4) | (d[1] >> 4);
      int32_t y = ((d[1] & 0x0F) << 8) | d[2];
      x = ((x <= 3000 ? 3870 : 3800) - x) / 15;
      y = (y - 360) / 11;
      lx = LV_CLAMP(0, x, LCD_W - 1);
      ly = LCD_H - 1 - LV_CLAMP(0, y, LCD_H - 1);
    }
  }
  ts_wr(0x4B, 0x01);
  ts_wr(0x4B, 0x00);
  data->point.x = lx;
  data->point.y = ly;
}

/* ---------- LVGL ---------- */
static uint8_t draw_buf[LCD_W * 32 * 2] __attribute__((aligned(4)));

static void flush_cb(lv_display_t *disp, const lv_area_t *a, uint8_t *px)
{
  uint32_t bytes = (uint32_t)lv_area_get_width(a) * 2U;
  for (int32_t y = a->y1; y <= a->y2; y++) {
    memcpy(&LCD_FB[y * LCD_W + a->x1], px, bytes);
    px += bytes;
  }
  lv_display_flush_ready(disp);
}

void lvgl_port_init(void)
{
  lv_init();
  lv_tick_set_cb(HAL_GetTick);

  lv_display_t *disp = lv_display_create(LCD_W, LCD_H);
  lv_display_set_color_format(disp, LV_COLOR_FORMAT_RGB565);
  lv_display_set_flush_cb(disp, flush_cb);
  lv_display_set_buffers(disp, draw_buf, NULL, sizeof(draw_buf),
                         LV_DISPLAY_RENDER_MODE_PARTIAL);

  ts_init();
  lv_indev_t *indev = lv_indev_create();
  lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(indev, touch_read_cb);
}
