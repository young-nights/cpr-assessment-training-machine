/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-07-29     18452       the first version
 */
#include "bsp_sys.h"




#define ADC1_DEVICE_NAME    "adc1"  /* 设备名称 */
#define ADC_CH0_CHANNEL     0       /* 充电电流监测通道数据ADC输出通道 */
#define ADC_CH1_CHANNEL     1       /* 电池电压数据ADC输出通道 */



/**
  * @brief  Used to initialize ADC devices and channels
  * @retval None
  */
typedef struct {
    char adc_dev1_name[16];             /* adc设备名称 */
    int  adc_channel_0;                 /* adc输出通道0 */
    int  adc_channel_1;                 /* adc输出通道1 */

    struct rt_device_adc *adc_dev;
}_adc_init;



/**
  * @brief  ADC1 Initialization
  * @retval None
  */
static _adc_init adc_dev1   = {
        .adc_dev1_name      =   ADC1_DEVICE_NAME,
        .adc_channel_0      =   ADC_CH0_CHANNEL,
        .adc_channel_1      =   ADC_CH1_CHANNEL,
};



/**
  * @brief  adc Device Initialization
  * @retval int
  */
int ADC_Init(void)
{

    adc_dev1.adc_dev = (struct rt_device_adc*)rt_device_find(adc_dev1.adc_dev1_name);
    if(adc_dev1.adc_dev != RT_NULL){
        rt_kprintf("PRINTF:%d. adc1 device is created !! \r\n",Record.kprintf_cnt++);
    }
    else {
        rt_kprintf("PRINTF:%d. adc1 device created failed !! \r\n",Record.kprintf_cnt++);
        return RT_ERROR;
    }

    rt_adc_enable((rt_adc_device_t)adc_dev1.adc_dev, adc_dev1.adc_channel_0);
    rt_adc_enable((rt_adc_device_t)adc_dev1.adc_dev, adc_dev1.adc_channel_1);

    return RT_EOK;
}





void adc_thread_entry(void* parameter)
{
    char buffer[256];
    rt_uint32_t prog_sum = 0;
    rt_uint32_t bat_sum = 0;
    rt_uint32_t check_power_tick = 0;
    int tp5400_prog_current = 0;
    int tp5400_battery_vol = 0;
    rt_uint8_t charge_flag = 0;
    rt_uint8_t full_flag = 0;

    /* Enable TP5400 charge path (PC3 high) */
    battery_recharge_enable();
    rt_kprintf("[BAT] TP5400 charge ENABLE (PC3=1)\r\n");

    while (1)
    {
        prog_sum = 0;
        bat_sum = 0;
        for (int i = 0; i < SAMPLE_NUM; i++) {
            prog_sum += rt_adc_read((rt_adc_device_t)adc_dev1.adc_dev, adc_dev1.adc_channel_0);
            bat_sum  += rt_adc_read((rt_adc_device_t)adc_dev1.adc_dev, adc_dev1.adc_channel_1);
            rt_thread_mdelay(5);
        }

        /* Average samples before convert */
        tp5400_prog_current = battery_get_current_ma(prog_sum / SAMPLE_NUM);
        tp5400_battery_vol  = battery_get_vol_mv(bat_sum / SAMPLE_NUM);

        charge_flag = battery_check_if_recharging();
        full_flag   = battery_check_if_power_full();

        rt_snprintf(buffer, sizeof(buffer),
                    "[BAT] Ichg=%d mA  Vbat=%d mV  CHARG=%s  STDBY=%s\r\n",
                    tp5400_prog_current,
                    tp5400_battery_vol,
                    charge_flag ? "charging" : "idle",
                    full_flag   ? "FULL" : "not-full");
        rt_kprintf("%s", buffer);

        /* Full only meaningful while charging path active */
        if (charge_flag && full_flag) {
            rt_kprintf("[BAT] Battery power is FULL\r\n");
        }

        /* Heartbeat every ~5s for status (300 * 10ms + sample time) */
        check_power_tick++;
        if (check_power_tick >= 300) {
            check_power_tick = 0;
        }

        rt_thread_mdelay(500);
    }
}






/**
  * @brief  初始化数据解码函数
  * @retval int
  */
rt_thread_t ADC_Thread_Handle;
int ADC_Thread_Init(void)
{
    ADC_Thread_Handle = rt_thread_create("adc_thread_entry", adc_thread_entry, RT_NULL, 1024, 11, 300);
    if(ADC_Thread_Handle != RT_NULL){
        rt_kprintf("PRINTF:%d. ADC Thread is created!!\r\n",Record.kprintf_cnt++);
        ADC_Init();
        rt_thread_startup(ADC_Thread_Handle);
    }
    else {
        rt_kprintf("PRINTF:%d. ADC Thread is not created!!\r\n",Record.kprintf_cnt++);
    }

    return RT_EOK;
}
INIT_APP_EXPORT(ADC_Thread_Init);


