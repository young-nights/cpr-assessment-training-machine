/**
 * @file    st7789_hal.c
 * @brief   ST7789 240x320 SPI LCD — bare-metal HAL driver
 *
 * Init sequence copied from working RT-Thread vendor driver (lcd_driver.c).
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

void ST7789_SetWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    lcd_write_cmd(0x2A);
    lcd_write_data(x0 >> 8);
    lcd_write_data(x0 & 0xFF);
    lcd_write_data(x1 >> 8);
    lcd_write_data(x1 & 0xFF);
    lcd_write_cmd(0x2B);
    lcd_write_data(y0 >> 8);
    lcd_write_data(y0 & 0xFF);
    lcd_write_data(y1 >> 8);
    lcd_write_data(y1 & 0xFF);
    lcd_write_cmd(0x2C);
}

void ST7789_FlushArea(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, const uint16_t *color)
{
    uint32_t n = ((uint32_t)(x1 - x0 + 1)) * ((uint32_t)(y1 - y0 + 1));
    ST7789_SetWindow(x0, y0, x1, y1);
    LCD_DC_HIGH();
    LCD_CS_LOW();
    /* LV_COLOR_16_SWAP=1 already emits big-endian for ST7789 */
    HAL_SPI_Transmit(&hspi1, (uint8_t *)color, (uint16_t)(n * 2U), 1000);
    LCD_CS_HIGH();
}

void ST7789_Init(void)
{
    LCD_RST_LOW();
    Delay_ms(200);
    LCD_RST_HIGH();
    Delay_ms(200);

    /* Memory Data Access Control */
    lcd_write_cmd(0x36);
    lcd_write_data(0x00);
    /* RGB 5-6-5-bit */
    lcd_write_cmd(0x3A);
    lcd_write_data(0x65);
    /* Porch Setting */
    lcd_write_cmd(0xB2);
    lcd_write_data(0x0C);
    lcd_write_data(0x0C);
    lcd_write_data(0x00);
    lcd_write_data(0x33);
    lcd_write_data(0x33);
    /* Gate Control */
    lcd_write_cmd(0xB7);
    lcd_write_data(0x35);
    /* VCOM Setting */
    lcd_write_cmd(0xBB);
    lcd_write_data(0x19);
    /* LCM Control */
    lcd_write_cmd(0xC0);
    lcd_write_data(0x2C);
    /* VDV and VRH Command Enable */
    lcd_write_cmd(0xC2);
    lcd_write_data(0x01);
    /* VRH Set */
    lcd_write_cmd(0xC3);
    lcd_write_data(0x12);
    /* VDV Set */
    lcd_write_cmd(0xC4);
    lcd_write_data(0x20);
    /* Frame Rate Control in Normal Mode */
    lcd_write_cmd(0xC6);
    lcd_write_data(0x0F);
    /* Power Control 1 */
    lcd_write_cmd(0xD0);
    lcd_write_data(0xA4);
    lcd_write_data(0xA1);
    /* Positive Voltage Gamma Control */
    lcd_write_cmd(0xE0);
    lcd_write_data(0xD0);
    lcd_write_data(0x04);
    lcd_write_data(0x0D);
    lcd_write_data(0x11);
    lcd_write_data(0x13);
    lcd_write_data(0x2B);
    lcd_write_data(0x3F);
    lcd_write_data(0x54);
    lcd_write_data(0x4C);
    lcd_write_data(0x18);
    lcd_write_data(0x0D);
    lcd_write_data(0x0B);
    lcd_write_data(0x1F);
    lcd_write_data(0x23);
    /* Negative Voltage Gamma Control */
    lcd_write_cmd(0xE1);
    lcd_write_data(0xD0);
    lcd_write_data(0x04);
    lcd_write_data(0x0C);
    lcd_write_data(0x11);
    lcd_write_data(0x13);
    lcd_write_data(0x2C);
    lcd_write_data(0x3F);
    lcd_write_data(0x44);
    lcd_write_data(0x51);
    lcd_write_data(0x2F);
    lcd_write_data(0x1F);
    lcd_write_data(0x1F);
    lcd_write_data(0x20);
    lcd_write_data(0x23);
    /* Display Inversion On */
    lcd_write_cmd(0x21);
    /* Sleep Out */
    lcd_write_cmd(0x11);
    Delay_ms(120);
    /* Display On */
    LCD_BLK(1);
    lcd_write_cmd(0x29);

    ST7789_Fill(0x0000);
}

void ST7789_Fill(uint16_t color)
{
    ST7789_SetWindow(0, 0, ST7789_W - 1, ST7789_H - 1);
    LCD_DC_HIGH();
    LCD_CS_LOW();
    uint8_t pair[2] = { (uint8_t)(color >> 8), (uint8_t)(color & 0xFF) };
    for (uint32_t i = 0; i < (uint32_t)ST7789_W * ST7789_H; i++) {
        HAL_SPI_Transmit(&hspi1, pair, 2, 10);
    }
    LCD_CS_HIGH();
}
