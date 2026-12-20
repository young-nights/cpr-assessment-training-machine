/**
 * @file    remote_sys.h
 * @brief   Remote board bare-metal system config (STM32F103RFT6)
 *
 * Board:  STM32F103RFT6 (LQFP-64), 768KB Flash / 96KB RAM, HSE 8MHz -> 72MHz
 * Role:   Trainer remote — LCD + touch + keys + nRF24 + battery
 *
 * Change Logs:
 * Date           Author      Notes
 * 2026-12-20     coder       bare-metal refactor from RT-Thread
 */
#ifndef __REMOTE_SYS_H__
#define __REMOTE_SYS_H__

#include <stdint.h>
#include <stdarg.h>
#include "stm32f1xx_hal.h"
#include "main.h"

/* ====== Clock ====== */
#define SYSCLK_FREQ_HZ      72000000UL

/* ====== Tick / Delay ====== */
void SystemClock_Config(void);
void SysTick_Init(void);
uint32_t SysTick_GetTick(void);
void Delay_ms(uint32_t ms);
void Delay_us(uint32_t us);

/* ====== Debug UART (USART1 PA9/PA10) ====== */
void UART_Init(void);
void UART_Putc(char c);
void UART_Print(const char *s);
void UART_Printf(const char *fmt, ...);

/* ====== Early boot UART (pre-clock, 8MHz HSI) ====== */
void EarlyUART_Init(void);
void EarlyUART_Puts(const char *s);

/* ====== Board bring-up ====== */
void MX_GPIO_Init(void);
void MX_USART1_UART_Init(void);
void MX_SPI1_Init(void);
void MX_SPI3_Init(void);
void MX_ADC1_Init(void);

extern ADC_HandleTypeDef hadc1;
extern SPI_HandleTypeDef hspi1;
extern SPI_HandleTypeDef hspi3;
extern UART_HandleTypeDef huart1;

/* ====== Main loop services ====== */
void Remote_Loop1ms(void);
void Remote_Loop10ms(void);
void Remote_Loop100ms(void);
void Error_Handler(void);

#endif /* __REMOTE_SYS_H__ */

/* I2C1 + touch */
void MX_I2C1_Init(void);
void Touch_Reset(void);
void Touch_LVGL_Init(void);
extern I2C_HandleTypeDef hi2c1;

/* Keys */
void Key_Init(void);
void Key_Scan(void);
void Key_SetCallback(void (*cb)(char key, uint8_t pressed));

/* Battery TP5400 */
void Battery_EnableCharge(void);
void Battery_DisableCharge(void);
uint8_t Battery_IsCharging(void);
uint8_t Battery_IsFull(void);
int Battery_CurrentMa(void);
int Battery_VoltageMv(void);
void Battery_Report(void);
void battery_recharge_enable(void);
void battery_recharge_disable(void);
