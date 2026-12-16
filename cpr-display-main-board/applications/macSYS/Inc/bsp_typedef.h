/*
 * Copyright (c) 2006-2021, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-05-15     teati       the first version
 */
#ifndef APPLICATIONS_MACSYS_INC_BSP_TYPEDEF_H_
#define APPLICATIONS_MACSYS_INC_BSP_TYPEDEF_H_

#include "bsp_sys.h"


/* nRF24L01 Event Group */
extern rt_event_t nrf24l01_events;
#define EVENT_NRF24_ACK_MODE_DATA_IN    (1 << 0)
#define EVENT_NRF24_ACK_MODE_DATA_OUT   (1 << 1)



// 以下为移植时必须需要的结构体等的初始化---------------------------------------------------------------------------------------------------------
typedef struct {
    rt_uint8_t   Empty;                          // 空值
    rt_uint16_t  kprintf_cnt;                    // 用于打印序列
    rt_uint16_t  ulog_cnt;                       // 用于日志序列
    //------------------------------------------------------------
    rt_uint8_t  mode_data_in;                    // 数据模式(0：未进行数据传输   1：考核模式   2：竞赛模式    3：训练模式)
    rt_uint8_t  touch_set_cnt;                   // 按下次数：设置按键
    rt_uint8_t  wired_connect_flag;              // 有线连接（0：无线连接   1：有线连接）

    uint8_t     sensor_connect_pending;          // Sensor 连接请求待处理
    uint8_t     remote_connect_pending;          // Remote 连接请求待处理
    uint8_t     sensor_connected;                // Sensor 是否已连接
    uint8_t     remote_connected;                // Remote 是否已连接
    uint8_t     sensor_wsrgb_need_send;          // 1 = need to send WS2812B level to Sensor (event-triggered)
    uint8_t     remote_start_ack_pending;        // 1 = need to send START_ACK to Remote (event-triggered)
    uint8_t     sensor_stop_cmd_pending;         // 1 = need to send STOP(0x07) to Sensor (event-triggered)
    uint8_t     sensor_reset_cmd_pending;        // 1 = need to send RESET(0x08) to Sensor (event-triggered)
    uint32_t    last_sensor_heartbeat;           // Sensor 最后心跳时间戳
    uint32_t    last_remote_heartbeat;           // Remote 最后心跳时间戳
    uint8_t     last_connect_src;                // 最后一次收到连接请求的来源（0:none 1: sensor 2:remote 3:main）

    uint8_t     shoke_cmd_ack;                   // 接收到压电陶瓷片的指令（0：无需回应   1：需要回应）
    uint8_t     cc6201_cmd_ack;                  // 接收到cc6201的指令
    uint8_t     sensor_start_cmd_ack;            // sensor 板接收到开始指令的响应
    uint8_t     sensor_wsrgb_cmd_ack;            // sensor 板接收到控制rgb灯亮度的响应
    uint8_t     sensor_motor_cmd_ack;            // sensor 板接收到电机控制模式的响应

}RecordStruct;
extern RecordStruct Record;


typedef struct {
    rt_int16_t  Number_CountDown;                // 倒计时
    rt_uint16_t Number_Press_Frequency;          // 按压-频率
    rt_uint16_t Number_Press_Correct;            // 按压-正确计数
    rt_uint16_t Number_Press_Error;              // 按压-错误计数

    rt_uint16_t Number_Cycle;                    // 循环数
    rt_uint16_t Number_Blow_Time;                // 潮气-时间
    rt_uint16_t Number_Blow_Correct;             // 潮气-正确计数
    rt_uint16_t Number_Blow_Error;               // 潮气-错误计数

    rt_uint8_t  press_rate;                      // 按压达标率 (%)     0~100
    rt_uint8_t  tidal_rate;                      // 潮气达标率 (%)     0~100
} Mode_Params_t;


typedef enum {
    MODE_TRAIN = 0,     // 训练模式
    MODE_ASSESS,        // 考核模式
    MODE_COMPETE,       // 竞赛模式
    MODE_MAX            // 用来循环的边界，永远放最后
} System_Mode_t;

typedef struct {
    System_Mode_t current_mode;     // 当前模式（默认训练）
    uint8_t       start_status;     // 开始状态(0：未开始       1：已开始    2：已结束 )
    uint8_t       cc6201_state;     // 异物检测的状态（0：有异物   1：无异物）
    uint8_t       start_press_cnt;  // 开始按键按下次数
    uint8_t       reset_press_cnt;  // 复位按键按下次数
    uint8_t       setting_mode;     // 设置状态(0：正常模式   1：设置模式 )
    uint8_t       edit_index;       // 当前正在编辑哪个参数（0=倒计时，1=按压率，2=潮气率）
    uint8_t       eyes_rgb_level;   // Eye/pupil state: 0=arrest/dilated (pupils dilated, no pulse), 1=resuscitated/normal (pupils normal, pulse restored)
    uint8_t       motor_work_sta;   // 空心杯电机工作模式（0：关闭  1：随按压频率震动   2：正常自主震动）
    Mode_Params_t params[MODE_MAX];
} System_Config_t;
extern System_Config_t MySysCfg;



typedef enum
{
  OFF = 0u,
  ON
} FUNCTION_SWITCH;


typedef enum
{
    TM1629A_SEG_1 = 1,
    TM1629A_SEG_2,
    TM1629A_SEG_3,
    TM1629A_SEG_4,
    TM1629A_SEG_5,
    TM1629A_SEG_6,
    TM1629A_SEG_7,
    TM1629A_SEG_8,
    TM1629A_SEG_9,
    TM1629A_SEG_10,
    TM1629A_SEG_11,
    TM1629A_SEG_12,
    TM1629A_SEG_13,
    TM1629A_SEG_14,
    TM1629A_SEG_15,
    TM1629A_SEG_16,
} TM1629x_SEG_SELECT;

typedef enum
{
    TM1629A_A = 0,
    TM1629A_B,
} TM16xxSelect;


typedef enum
{
    TOUCH_START = 1,
    TOUCH_TRAIN,
    TOUCH_ASSESS,
    TOUCH_COMPETITION,
    TOUCH_MINUS,
    TOUCH_PLUS,
    TOUCH_RESET,
    TOUCH_PRINTER,
    TOUCH_SETTING,
    TOUCH_REMOVE_FOREIGN,
    TOUCH_EMERGENCY_CALL,
    TOUCH_CHECK_BREATH,
    TOUCH_SPHYMOSCOPY,
    TOUCH_CONSCIOUS_JUDGMENT,
} Touch_Type_et;



typedef enum {
    CONN_WIRED      = 0,   // 有线优先，nRF 应关闭/挂起
    CONN_WIRELESS   = 1,   // 无线模式，nRF 应运行
    CONN_UNKNOWN    = 2    // 初始/过渡状态
} conn_state_t;


// ---------------------------------------------------------------------------------------------------
extern rt_thread_t nRF24L01_Task_Handle;
extern rt_thread_t nRF24L01_Decode_Handle;
extern rt_thread_t nRF24L01_Data_Transmit_Task_Handle;





void system_params_init(void);
void system_events_init(void);



#endif /* APPLICATIONS_MACSYS_INC_BSP_TYPEDEF_H_ */
