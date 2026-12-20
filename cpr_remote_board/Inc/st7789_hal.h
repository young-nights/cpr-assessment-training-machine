#ifndef __ST7789_HAL_H__
#define __ST7789_HAL_H__

#include <stdint.h>

#define ST7789_W  240
#define ST7789_H  320

void ST7789_Init(void);
void ST7789_Fill(uint16_t color);
void ST7789_SetWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);
void ST7789_FlushArea(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, const uint16_t *color);

#endif
