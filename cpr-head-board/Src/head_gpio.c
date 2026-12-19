/**
 * @file    head_gpio.c
 * @brief   GPIO initialization and pupil state input reading
 *
 * Pupil state encoding (3-bit from Sensor board PC10/PC11/PC12):
 *   PA2 = P1 (LSB), PA3 = P2, PA4 = P3 (MSB)
 *   state = (PA4<<2)|(PA3<<1)|PA2
 *
 * Pin map (as-built):
 *   PB3  = Debug LED (was JTDO; JTAG freed via SWJ_CFG)
 *   PB6  = OLED SCL (open-drain)
 *   PB7  = OLED SDA (open-drain)
 *
 * Change Logs:
 * Date           Author      Notes
 * 2026-09-27     coder       the first version
 * 2026-12-20     coder       move OLED to PB6/PB7, debug LED to PB3
 */
#include "head_sys.h"

/**
 * @brief  Initialize all GPIO pins
 */
void Head_GPIO_Init(void)
{
    /* Enable GPIOA/GPIOB clocks + AFIO */
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN;
    RCC->APB2ENR |= RCC_APB2ENR_AFIOEN;

    /* Free JTAG (keep SWD): releases PA15/JTDI, PB3/JTDO, PB4/NJTRST */
    AFIO->MAPR = (AFIO->MAPR & ~AFIO_MAPR_SWJ_CFG_MASK) | AFIO_MAPR_SWJ_CFG_SWD;

    /* ---- PA2/PA3/PA4: Pupil state input (pull-up) ---- */
    /* CRL: CNF=10 MODE=00 -> 0x8; PA2 bits 11:8, PA3 15:12, PA4 19:16 */
    GPIOA->CRL &= ~(0xFFFUL << 8);
    GPIOA->CRL |=  (0x888UL << 8);
    GPIOA->BSRR = (1UL << 2) | (1UL << 3) | (1UL << 4);

    /* ---- PA11: WS2812B TIM1_CH4 PWM (AF push-pull 50MHz -> 0xB) ---- */
    GPIOA->CRH &= ~(0xFUL << 12);
    GPIOA->CRH |=  (0xBUL << 12);

    /* ---- PA9: USART1 TX (AF push-pull -> 0xB) ---- */
    GPIOA->CRH &= ~(0xFUL << 4);
    GPIOA->CRH |=  (0xBUL << 4);

    /* ---- PA10: USART1 RX (input floating -> 0x4) ---- */
    GPIOA->CRH &= ~(0xFUL << 8);
    GPIOA->CRH |=  (0x4UL << 8);

    /* ---- PB3: Debug LED (output push-pull 50MHz -> 0x3, CRL bits 15:12) ---- */
    GPIOB->CRL &= ~(0xFUL << 12);
    GPIOB->CRL |=  (0x3UL << 12);
    GPIOB->BSRR = (1UL << DEBUG_LED_PIN);   /* Start LED off (active-high assumed) */

    /* ---- PB6: OLED SCL (open-drain 50MHz -> 0x7, CRL bits 27:24) ---- */
    GPIOB->CRL &= ~(0xFUL << 24);
    GPIOB->CRL |=  (0x7UL << 24);
    GPIOB->BSRR = (1UL << OLED_SCL_PIN);    /* Release SCL high */

    /* ---- PB7: OLED SDA (open-drain 50MHz -> 0x7, CRL bits 31:28) ---- */
    GPIOB->CRL &= ~(0xFUL << 28);
    GPIOB->CRL |=  (0x7UL << 28);
    GPIOB->BSRR = (1UL << OLED_SDA_PIN);    /* Release SDA high */
}

/**
 * @brief  Read pupil state from 3 GPIO inputs
 * @retval 3-bit state value (0~7)
 */
uint8_t Pupil_GetState(void)
{
    uint8_t state = 0;
    if (GPIOA->IDR & (1UL << PUPIL_P1_PIN)) state |= 0x01;
    if (GPIOA->IDR & (1UL << PUPIL_P2_PIN)) state |= 0x02;
    if (GPIOA->IDR & (1UL << PUPIL_P3_PIN)) state |= 0x04;
    return state;
}

/**
 * @brief  Toggle the PB3 debug LED (called from SysTick every 500ms)
 */
void DebugLED_Toggle(void)
{
    DEBUG_LED_PORT->ODR ^= (1UL << DEBUG_LED_PIN);
}
