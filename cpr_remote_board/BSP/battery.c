/**
 * @file    battery.c
 * @brief   TP5400 battery monitor — diagnostics for charge bring-up
 */
#include "remote_sys.h"
#include "rt_compat.h"

#define REF_MV     3300
#define ADC_MAX    4095
#define RPROG_K    2
#define CURR_FACT  1100

extern ADC_HandleTypeDef hadc1;

void Battery_EnableCharge(void)
{
    HAL_GPIO_WritePin(BAT_EN_GPIO_Port, BAT_EN_Pin, GPIO_PIN_SET);
}

void Battery_DisableCharge(void)
{
    HAL_GPIO_WritePin(BAT_EN_GPIO_Port, BAT_EN_Pin, GPIO_PIN_RESET);
}

uint8_t Battery_IsCharging(void)
{
    return (HAL_GPIO_ReadPin(BAT_CHARG_GPIO_Port, BAT_CHARG_Pin) == GPIO_PIN_RESET) ? 1 : 0;
}

uint8_t Battery_IsFull(void)
{
    return (HAL_GPIO_ReadPin(BAT_STDBY_GPIO_Port, BAT_STDBY_Pin) == GPIO_PIN_RESET) ? 1 : 0;
}

static uint8_t Battery_EnIsHigh(void)
{
    return (HAL_GPIO_ReadPin(BAT_EN_GPIO_Port, BAT_EN_Pin) == GPIO_PIN_SET) ? 1 : 0;
}

static uint32_t adc_read_raw(uint32_t channel, int n)
{
    ADC_ChannelConfTypeDef s = {0};
    uint32_t sum = 0;
    s.Channel = channel;
    s.Rank = ADC_REGULAR_RANK_1;
    s.SamplingTime = ADC_SAMPLETIME_239CYCLES_5;
    HAL_ADC_ConfigChannel(&hadc1, &s);
    HAL_ADC_Start(&hadc1);
    for (int i = 0; i < n; i++) {
        if (HAL_ADC_PollForConversion(&hadc1, 20) == HAL_OK) {
            sum += HAL_ADC_GetValue(&hadc1);
        }
    }
    HAL_ADC_Stop(&hadc1);
    return sum / (uint32_t)n;
}

int Battery_CurrentMa(void)
{
    uint32_t raw = adc_read_raw(ADC_CHANNEL_0, 8);
    uint32_t vprog_mv = (raw * REF_MV) / ADC_MAX;
    return (int)((vprog_mv * CURR_FACT) / (RPROG_K * 1000U));
}

int Battery_VoltageMv(void)
{
    uint32_t raw = adc_read_raw(ADC_CHANNEL_1, 8);
    uint32_t vout_mv = (raw * REF_MV) / ADC_MAX;
    int vin = (int)(vout_mv * 6) - (REF_MV * 3);
    return (vin < 0) ? 0 : vin;
}

void Battery_Report(void)
{
    uint32_t raw_prog = adc_read_raw(ADC_CHANNEL_0, 4);
    uint32_t raw_vbat = adc_read_raw(ADC_CHANNEL_1, 4);
    uint32_t vprog_mv = (raw_prog * REF_MV) / ADC_MAX;
    uint32_t vout_mv  = (raw_vbat * REF_MV) / ADC_MAX;
    int ichg = (int)((vprog_mv * CURR_FACT) / (RPROG_K * 1000U));
    int vbat = (int)(vout_mv * 6) - (REF_MV * 3);

    uint8_t en   = Battery_EnIsHigh();
    uint8_t chg  = Battery_IsCharging();
    uint8_t full = Battery_IsFull();

    UART_Printf("[BAT] EN=%d CHARG=%d STDBY=%d | VPROG=%umV I~%dmA | VBAT=%dmV\r\n",
                en, chg, full, (unsigned)vprog_mv, ichg, (vbat < 0) ? 0 : vbat);
    UART_Printf("     raw[PROG]=%u raw[VBAT]=%u  => %s\r\n",
                (unsigned)raw_prog, (unsigned)raw_vbat,
                (!en) ? "EN low (charge path OFF)" :
                (chg ? (full ? "FULL" : "CHARGING") : "EN high but CHARG idle (no input?)"));

    /* Keep legacy line for any existing tooling */
    UART_Printf("[BAT] Ichg=%d mA  Vbat=%d mV  CHARG=%s  STDBY=%s\r\n",
                ichg, (vbat < 0) ? 0 : vbat,
                chg ? "charging" : "idle",
                full ? "FULL" : "not-full");
}
