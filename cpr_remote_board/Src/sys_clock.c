/**
 * @file    sys_clock.c
 * @brief   System clock + SysTick + busy-wait delays
 */
#include "remote_sys.h"

static volatile uint32_t s_tick_ms = 0;

void SystemClock_Config(void)
{
    /* Prefer HSE 8MHz * 9 = 72MHz; fall back to HSI/2*16 = 64MHz */
    RCC_OscInitTypeDef osc = {0};
    RCC_ClkInitTypeDef clk = {0};

    osc.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    osc.HSEState = RCC_HSE_ON;
    osc.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
    osc.HSIState = RCC_HSI_ON;
    osc.PLL.PLLState = RCC_PLL_ON;
    osc.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    osc.PLL.PLLMUL = RCC_PLL_MUL9;
    if (HAL_RCC_OscConfig(&osc) != HAL_OK) {
        osc.PLL.PLLSource = RCC_PLLSOURCE_HSI_DIV2;
        osc.PLL.PLLMUL = RCC_PLL_MUL16;
        if (HAL_RCC_OscConfig(&osc) != HAL_OK) {
            Error_Handler();
        }
    }

    clk.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                    RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV2;
    clk.APB2CLKDivider = RCC_HCLK_DIV1;
    if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_2) != HAL_OK) {
        Error_Handler();
    }
}

void SysTick_Init(void)
{
    s_tick_ms = 0;
    HAL_SYSTICK_Config(SystemCoreClock / 1000U);
}

void SysTick_Handler(void)
{
    HAL_IncTick();
    s_tick_ms++;
}

uint32_t SysTick_GetTick(void)
{
    return s_tick_ms;
}

void Delay_ms(uint32_t ms)
{
    uint32_t start = s_tick_ms;
    while ((s_tick_ms - start) < ms) {
        __NOP();
    }
}

void Delay_us(uint32_t us)
{
    uint32_t cycles = us * (SystemCoreClock / 1000000U) / 5U;
    while (cycles--) {
        __NOP();
    }
}
