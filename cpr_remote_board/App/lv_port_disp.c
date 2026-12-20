/**
 * @file    lv_port_disp.c
 * @brief   LVGL display port — ST7789 240x320 via st7789_hal
 */
#include "lv_port_disp.h"
#include "lvgl.h"
#include "st7789_hal.h"
#include "remote_sys.h"

#define MY_DISP_HOR_RES  ST7789_W
#define MY_DISP_VER_RES  ST7789_H

static lv_disp_draw_buf_t draw_buf;
static lv_color_t buf_1[MY_DISP_HOR_RES * 20];

static void disp_flush(lv_disp_drv_t *disp_drv, const lv_area_t *area, lv_color_t *color_p)
{
    ST7789_FlushArea(area->x1, area->y1, area->x2, area->y2, (const uint16_t *)color_p);
    lv_disp_flush_ready(disp_drv);
}

void lv_port_disp_init(void)
{
    ST7789_Init();

    lv_disp_draw_buf_init(&draw_buf, buf_1, NULL, MY_DISP_HOR_RES * 20);

    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    disp_drv.hor_res = MY_DISP_HOR_RES;
    disp_drv.ver_res = MY_DISP_VER_RES;
    disp_drv.flush_cb = disp_flush;
    disp_drv.draw_buf = &draw_buf;
    lv_disp_drv_register(&disp_drv);
}
