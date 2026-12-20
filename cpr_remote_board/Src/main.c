/**
 * @file    main.c
 * @brief   Remote board bare-metal entry + cooperative scheduler
 */
#include "remote_sys.h"
#include "lvgl.h"
#include "lv_port_disp.h"
#include "lv_port_indev.h"
#include "lvgl_gui.h"

ADC_HandleTypeDef hadc1;
I2C_HandleTypeDef hi2c1;
SPI_HandleTypeDef hspi1;
SPI_HandleTypeDef hspi3;

static uint32_t s_tick_10ms;
static uint32_t s_tick_100ms;

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    SysTick_Init();

    EarlyUART_Init();
    EarlyUART_Puts("\r\n[REMOTE] bare-metal boot\r\n");

    MX_GPIO_Init();
    UART_Init();
    UART_Print("[REMOTE] UART ready\r\n");

    MX_SPI1_Init();
    MX_SPI3_Init();
    MX_ADC1_Init();
    MX_I2C1_Init();
    UART_Print("[REMOTE] peripherals init done\r\n");

    lv_init();
    lv_port_disp_init();
    Touch_Reset();
    Touch_LVGL_Init();
    Key_Init();
    Battery_EnableCharge();
    UART_Print("[REMOTE] LVGL init done\r\n");

    /* Color bars: R G B W K — 2s to verify panel */
    {
        extern void ST7789_Fill(uint16_t c);
        extern void Delay_ms(uint32_t ms);
        ST7789_Fill(0xF800); UART_Print("[LCD] RED\r\n");   Delay_ms(600);
        ST7789_Fill(0x07E0); UART_Print("[LCD] GREEN\r\n"); Delay_ms(600);
        ST7789_Fill(0x001F); UART_Print("[LCD] BLUE\r\n");  Delay_ms(600);
        ST7789_Fill(0xFFFF); UART_Print("[LCD] WHITE\r\n"); Delay_ms(600);
        ST7789_Fill(0x0000); UART_Print("[LCD] BLACK\r\n"); Delay_ms(300);
    }

    lv_user_gui_init();
    UART_Print("[REMOTE] GUI loaded\r\n");

    UART_Print("[REMOTE] enter main loop\r\n");

    while (1) {
        uint32_t now = SysTick_GetTick();

        if (now - s_tick_10ms >= 10U) {
            s_tick_10ms = now;
            Remote_Loop10ms();
        }
        if (now - s_tick_100ms >= 100U) {
            s_tick_100ms = now;
            Remote_Loop100ms();
        }

        /* LVGL tick + handler (~5ms period via handler delay) */
        lv_tick_inc(5);
        lv_timer_handler();
        Delay_ms(5);
    }
}

void Remote_Loop10ms(void)
{
    Key_Scan();
}

void Remote_Loop100ms(void)
{
    static int n;
    if ((++n % 10) == 0) {   /* every ~1s */
        Battery_Report();
    }
}

/* ---- CubeMX-style peripheral init (subset) ---- */

void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef gpio = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_AFIO_CLK_ENABLE();

    /* BAT_EN PC3 high (TP5400 charge on) */
    HAL_GPIO_WritePin(GPIOC, BAT_EN_Pin | Matrixkey_Column1_Pin |
                      Matrixkey_Column2_Pin | Matrixkey_Column3_Pin, GPIO_PIN_SET);
    gpio.Pin = BAT_EN_Pin;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(BAT_EN_GPIO_Port, &gpio);

    /* LED green PC0 */
    gpio.Pin = LED_GREEN_Pin;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    HAL_GPIO_Init(LED_GREEN_GPIO_Port, &gpio);

    /* BAT_STDBY PC2 input pull-up */
    gpio.Pin = BAT_STDBY_Pin;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(BAT_STDBY_GPIO_Port, &gpio);

    /* BAT_CHARG PA3 input pull-up (open-drain from TP5400) */
    gpio.Pin = BAT_CHARG_Pin;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(BAT_CHARG_GPIO_Port, &gpio);

    /* Matrix columns PC6/7/8 output */
    gpio.Pin = Matrixkey_Column1_Pin | Matrixkey_Column2_Pin | Matrixkey_Column3_Pin;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOC, &gpio);

    /* Matrix rows PB12/13/14 input pull-up */
    gpio.Pin = Matrixkey_Row1_Pin | Matrixkey_Row2_Pin | Matrixkey_Row3_Pin;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOB, &gpio);

    /* LCD CS PB0, DC PC4, RST PC5, BLK PB15 */
    HAL_GPIO_WritePin(GPIOB, LCD_CS_Pin | LCD_BLK_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOC, LCD_DC_Pin | LCD_RST_Pin, GPIO_PIN_RESET);
    gpio.Pin = LCD_CS_Pin | LCD_BLK_Pin;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &gpio);
    gpio.Pin = LCD_DC_Pin | LCD_RST_Pin;
    HAL_GPIO_Init(GPIOC, &gpio);

    /* Touch INT PA6 falling, RST PA4 */
    gpio.Pin = TOUCH_RST_Pin;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOA, &gpio);
    gpio.Pin = TOUCH_INT_Pin;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOA, &gpio);

    /* nRF24 CE PB11, CSN PA15 — PA15 needs JTAG off */
    AFIO->MAPR = (AFIO->MAPR & ~AFIO_MAPR_SWJ_CFG) | AFIO_MAPR_SWJ_CFG_JTAGDISABLE;
    HAL_GPIO_WritePin(GPIOB, nRF24_CE_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOA, nRF24_CSN_Pin, GPIO_PIN_SET);
    gpio.Pin = nRF24_CE_Pin;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &gpio);
    gpio.Pin = nRF24_CSN_Pin;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    HAL_GPIO_Init(GPIOA, &gpio);
}

void MX_SPI1_Init(void)
{
    hspi1.Instance = SPI1;
    hspi1.Init.Mode = SPI_MODE_MASTER;
    hspi1.Init.Direction = SPI_DIRECTION_2LINES;
    hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
    hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
    hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
    hspi1.Init.NSS = SPI_NSS_SOFT;
    hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_4;
    hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
    hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
    hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
    if (HAL_SPI_Init(&hspi1) != HAL_OK) {
        Error_Handler();
    }
}

void HAL_SPI_MspInit(SPI_HandleTypeDef *hspi)
{
    GPIO_InitTypeDef gpio = {0};
    if (hspi->Instance == SPI1) {
        __HAL_RCC_SPI1_CLK_ENABLE();
        __HAL_RCC_GPIOA_CLK_ENABLE();
        gpio.Mode = GPIO_MODE_AF_PP;
        gpio.Speed = GPIO_SPEED_FREQ_HIGH;
        gpio.Pin = GPIO_PIN_5 | GPIO_PIN_7;
        HAL_GPIO_Init(GPIOA, &gpio);
    } else if (hspi->Instance == SPI3) {
        __HAL_RCC_SPI3_CLK_ENABLE();
        __HAL_RCC_GPIOB_CLK_ENABLE();
        gpio.Mode = GPIO_MODE_AF_PP;
        gpio.Speed = GPIO_SPEED_FREQ_HIGH;
        gpio.Pin = GPIO_PIN_3 | GPIO_PIN_5;
        HAL_GPIO_Init(GPIOB, &gpio);
        gpio.Pin = GPIO_PIN_4;
        gpio.Mode = GPIO_MODE_INPUT;
        gpio.Pull = GPIO_NOPULL;
        HAL_GPIO_Init(GPIOB, &gpio);
    }
}

void MX_SPI3_Init(void)
{
    hspi3.Instance = SPI3;
    hspi3.Init.Mode = SPI_MODE_MASTER;
    hspi3.Init.Direction = SPI_DIRECTION_2LINES;
    hspi3.Init.DataSize = SPI_DATASIZE_8BIT;
    hspi3.Init.CLKPolarity = SPI_POLARITY_LOW;
    hspi3.Init.CLKPhase = SPI_PHASE_1EDGE;
    hspi3.Init.NSS = SPI_NSS_SOFT;
    hspi3.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_2;
    hspi3.Init.FirstBit = SPI_FIRSTBIT_MSB;
    hspi3.Init.TIMode = SPI_TIMODE_DISABLE;
    hspi3.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
    if (HAL_SPI_Init(&hspi3) != HAL_OK) {
        Error_Handler();
    }
}

void MX_ADC1_Init(void)
{
    ADC_ChannelConfTypeDef s = {0};
    __HAL_RCC_ADC1_CLK_ENABLE();
    hadc1.Instance = ADC1;
    hadc1.Init.ScanConvMode = ADC_SCAN_ENABLE;
    hadc1.Init.ContinuousConvMode = ENABLE;
    hadc1.Init.DiscontinuousConvMode = DISABLE;
    hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
    hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    hadc1.Init.NbrOfConversion = 2;
    if (HAL_ADC_Init(&hadc1) != HAL_OK) {
        Error_Handler();
    }
    s.Channel = ADC_CHANNEL_0;
    s.Rank = ADC_REGULAR_RANK_1;
    s.SamplingTime = ADC_SAMPLETIME_239CYCLES_5;
    HAL_ADC_ConfigChannel(&hadc1, &s);
    s.Channel = ADC_CHANNEL_1;
    s.Rank = ADC_REGULAR_RANK_2;
    HAL_ADC_ConfigChannel(&hadc1, &s);
}

void HAL_ADC_MspInit(ADC_HandleTypeDef *hadc)
{
    GPIO_InitTypeDef gpio = {0};
    if (hadc->Instance == ADC1) {
        __HAL_RCC_ADC1_CLK_ENABLE();
        __HAL_RCC_GPIOA_CLK_ENABLE();
        gpio.Pin = BAT_PROG_Pin | BAT_VOL_Pin;
        gpio.Mode = GPIO_MODE_ANALOG;
        HAL_GPIO_Init(GPIOA, &gpio);
    }
}

void Error_Handler(void)
{
    __disable_irq();
    while (1) {
    }
}
