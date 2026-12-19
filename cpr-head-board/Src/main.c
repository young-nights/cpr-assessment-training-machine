/**
 * @file    main.c
 * @brief   Head board main entry - OLED + WS2812B standalone self-test
 *
 * Standalone hardware bring-up mode (Sensor 5Pin not connected):
 *   Cycles through OLED and RGB states so both can be verified by eye.
 *   Does NOT depend on Sensor GPIO (PA2/PA3/PA4).
 *
 * Self-test sequence:
 *   1. EYE_DYING   : RGB 3% white  + OLED black          (2s)
 *   2. EYE_NORMAL  : RGB 100% white + OLED white+circle  (2s)
 *   3. RGB red     : 100% red                           (1s)
 *   4. RGB green   : 100% green                         (1s)
 *   5. RGB blue    : 100% blue                          (1s)
 *   6. OLED white  : full white screen                  (1s)
 *   7. OLED black  : full black screen                  (1s)
 *   8. OLED circle : white + black pupil circle         (1s)
 *   ... loop
 *
 * Change Logs:
 * Date           Author      Notes
 * 2026-09-27     coder       the first version (Sensor-driven)
 * 2026-12-20     coder       standalone OLED/RGB self-test (no Sensor link)
 */
#include "head_sys.h"

/**
 * @brief  Log a self-test step banner
 */
static void test_step(const char *name)
{
    UART_Printf("\r\n[TEST] >>> %s\r\n", name);
}

/**
 * @brief  Main entry point
 */
int main(void)
{
    /* 1. System clock: HSE 8MHz -> 72MHz */
    SystemClock_Config();

    /* 2. SysTick 1ms tick */
    SysTick_Init();

    /* 3. GPIO (OLED pins + LED pin + UART pins) */
    Head_GPIO_Init();

    /* 4. Debug UART */
    UART_Init();
    UART_Print("\r\n========================================\r\n");
    UART_Print("[HEAD] CPR Head Board v1.0 - SELF-TEST\r\n");
    UART_Print("[HEAD] MCU: STM32F103C6T6 @ 72MHz\r\n");
    UART_Print("[HEAD] WS2812B: PA11 (TIM1_CH4 PWM+DMA)\r\n");
    UART_Print("[HEAD] OLED: PB6(SCL)/PB7(SDA) soft I2C\r\n");
    UART_Print("[HEAD] Debug LED: PB3 @ 500ms\r\n");
    UART_Print("[HEAD] Mode: standalone (Sensor GPIO ignored)\r\n");
    UART_Print("========================================\r\n");

    /* 5. WS2812B RGB LED */
    WS2812B_Init();
    UART_Print("[HEAD] WS2812B initialized\r\n");

    /* 6. OLED eye display */
    UART_Print("[HEAD] Probing OLED I2C...\r\n");
    int ack = OLED_Probe(UART_Printf);
    if (ack != 0) {
        UART_Print("[HEAD] OLED NACK/stuck — check wiring/pull-ups\r\n");
    }
    OLED_Init();
    UART_Print("[HEAD] OLED ST7315 init done (64x48)\r\n");

    UART_Print("[HEAD] Entering self-test loop...\r\n");

    /* ====== Self-test loop: cycle OLED + RGB states ====== */
    while (1) {
        /* --- Step 1: EYE_DYING (clinical default) --- */
        test_step("EYE_DYING: RGB 3% white + OLED black");
        WS2812B_SetEyeState(EYE_DYING);
        OLED_SetEyeState(EYE_DYING);
        Delay_ms(2000);

        /* --- Step 2: EYE_NORMAL (resuscitated) --- */
        test_step("EYE_NORMAL: RGB 100% white + OLED white/black circle");
        WS2812B_SetEyeState(EYE_NORMAL);
        OLED_SetEyeState(EYE_NORMAL);
        Delay_ms(2000);

        /* --- Step 3: RGB red --- */
        test_step("RGB RED 100%");
        WS2812B_SetColor(255, 0, 0, 100);
        Delay_ms(1000);

        /* --- Step 4: RGB green --- */
        test_step("RGB GREEN 100%");
        WS2812B_SetColor(0, 255, 0, 100);
        Delay_ms(1000);

        /* --- Step 5: RGB blue --- */
        test_step("RGB BLUE 100%");
        WS2812B_SetColor(0, 0, 255, 100);
        Delay_ms(1000);

        /* --- Step 6: OLED full white --- */
        test_step("OLED FULL WHITE");
        OLED_FillWhite();
        OLED_Flush();
        Delay_ms(1000);

        /* --- Step 7: OLED full black --- */
        test_step("OLED FULL BLACK");
        OLED_Clear();
        OLED_Flush();
        Delay_ms(1000);

        /* --- Step 8: OLED white + black pupil circle --- */
        test_step("OLED WHITE + BLACK CIRCLE");
        OLED_FillWhite();
        OLED_DrawCircle(OLED_WIDTH / 2, OLED_HEIGHT / 2, 12, 0);
        OLED_Flush();
        Delay_ms(1000);

        UART_Print("[TEST] --- cycle complete, restarting ---\r\n");
    }

    /* Never reached */
    return 0;
}
