/**
 * @file    st7789_hal.c
 * @brief   ST7789 240x320 SPI LCD — bare-metal HAL driver
 *
 * Pins: SPI1 SCK=PA5 MOSI=PA7, CS=PB0, DC=PC4, RST=PC5, BLK=PB15
 */
#include "remote_sys.h"
#include "st7789_hal.h"

#define LCD_CS_HIGH()   HAL_GPIO_WritePin(LCD_CS_GPIO_Port, LCD_CS_Pin, GPIO_PIN_SET)
#define LCD_CS_LOW()    HAL_GPIO_WritePin(LCD_CS_GPIO_Port, LCD_CS_Pin, GPIO_PIN_RESET)
#define LCD_DC_HIGH()   HAL_GPIO_WritePin(LCD_DC_GPIO_Port, LCD_DC_Pin, GPIO_PIN_SET)
#define LCD_DC_LOW()    HAL_GPIO_WritePin(LCD_DC_GPIO_Port, LCD_DC_Pin, GPIO_PIN_RESET)
#define LCD_RST_HIGH()  HAL_GPIO_WritePin(LCD_RST_GPIO_Port, LCD_RST_Pin, GPIO_PIN_SET)
#define LCD_RST_LOW()   HAL_GPIO_WritePin(LCD_RST_GPIO_Port, LCD_RST_Pin, GPIO_PIN_RESET)
#define LCD_BLK(x)      HAL_GPIO_WritePin(LCD_BLK_GPIO_Port, LCD_BLK_Pin, (x) ? GPIO_PIN_SET : GPIO_PIN_RESET)

extern SPI_HandleTypeDef hspi1;

static void lcd_write_cmd(uint8_t cmd)
{
    LCD_DC_LOW();
    LCD_CS_LOW();
    HAL_SPI_Transmit(&hspi1, &cmd, 1, 100);
    LCD_CS_HIGH();
}

static void lcd_write_data(uint8_t data)
{
    LCD_DC_HIGH();
    LCD_CS_LOW();
    HAL_SPI_Transmit(&hspi1, &data, 1, 100);
    LCD_CS_HIGH();
}

static void lcd_write_data16(uint16_t d)
{
    uint8_t buf[2] = { (uint8_t)(d >> 8), (uint8_t)(d & 0xFF) };
    LCD_DC_HIGH();
    LCD_CS_LOW();
    HAL_SPI_Transmit(&hspi1, buf, 2, 100);
    LCD_CS_HIGH();
}

void ST7789_SetWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    lcd_write_cmd(0x2A);
    lcd_write_data16(x0);
    lcd_write_data16(x1);
    lcd_write_cmd(0x2B);
    lcd_write_data16(y0);
    lcd_write_data16(y1);
    lcd_write_cmd(0x2C);
}

void ST7789_FlushArea(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, const uint16_t *color)
{
    uint32_t n = ((uint32_t)(x1 - x0 + 1)) * ((uint32_t)(y1 - y0 + 1));
    ST7789_SetWindow(x0, y0, x1, y1);
    LCD_DC_HIGH();
    LCD_CS_LOW();
    /* send as bytes big-endian RGB565 */
    HAL_SPI_Transmit(&hspi1, (uint8_t *)color, (uint16_t)(n * 2), 1000);
    LCD_CS_HIGH();
}

void ST7789_Init(void)
{
    LCD_RST_LOW();
    Delay_ms(20);
    LCD_RST_HIGH();
    Delay_ms(120);

    lcd_write_cmd(0x01);  /* SWRESET */
    Delay_ms(150);
    lcd_write_cmd(0x11);  /* SLPOUT */
    Delay_ms(120);
    lcd_write_cmd(0x3A);  /* COLMOD */
    lcd_write_data(0x55); /* RGB565 */
    lcd_write_cmd(0x36);  /* MADCTL */
    lcd_write_data(0x00); /* portrait */
    lcd_write_cmd(0x21);  /* INVON (many IPS modules need this) */
    lcd_write_cmd(0x29);  /* DISPON */
    Delay_ms(20);

    LCD_BLK(1);
    ST7789_Fill(0x0000);
}

void ST7789_Fill(uint16_t color)
{
    ST7789_SetWindow(0, 0, ST7789_W - 1, ST7789_H - 1);
    LCD_DC_HIGH();
    LCD_CS_LOW();
    uint8_t hi = (uint8_t)(color >> 8);
    uint8_t lo = (uint8_t)(color & 0xFF);
    uint8_t pair[2] = { hi, lo };
    for (uint32_t i = 0; i < (uint32_t)ST7789_W * ST7789_H; i++) {
        HAL_SPI_Transmit(&hspi1, pair, 2, 10);
    }
    LCD_CS_HIGH();
}
