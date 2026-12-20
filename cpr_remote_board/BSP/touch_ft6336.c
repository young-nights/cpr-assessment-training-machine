/**
 * @file    touch_ft6336.c
 * @brief   FT6336U capacitive touch via I2C1 (PB6=SCL, PB7=SDA), INT=PA6, RST=PA4
 */
#include "remote_sys.h"
#include "lvgl.h"

#define TP_ADDR   0x38   /* 7-bit */
#define TP_REG_TD 0x02
#define TP_REG_P1 0x03
#define TP_REG_P2 0x09

extern I2C_HandleTypeDef hi2c1;

void MX_I2C1_Init(void)
{
    GPIO_InitTypeDef gpio = {0};
    __HAL_RCC_I2C1_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    gpio.Pin = GPIO_PIN_6 | GPIO_PIN_7;
    gpio.Mode = GPIO_MODE_AF_OD;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &gpio);

    hi2c1.Instance = I2C1;
    hi2c1.Init.ClockSpeed = 100000;
    hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
    hi2c1.Init.OwnAddress1 = 0;
    hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
    HAL_I2C_Init(&hi2c1);
}

void Touch_Reset(void)
{
    HAL_GPIO_WritePin(TOUCH_RST_GPIO_Port, TOUCH_RST_Pin, GPIO_PIN_RESET);
    Delay_ms(20);
    HAL_GPIO_WritePin(TOUCH_RST_GPIO_Port, TOUCH_RST_Pin, GPIO_PIN_SET);
    Delay_ms(300);
}

static int tp_read_regs(uint8_t reg, uint8_t *buf, uint16_t len)
{
    return (HAL_I2C_Mem_Read(&hi2c1, TP_ADDR << 1, reg, I2C_MEMADD_SIZE_8BIT,
                             buf, len, 100) == HAL_OK) ? 0 : -1;
}

typedef struct {
    int16_t last_x;
    int16_t last_y;
    uint8_t last_state;
} tp_state_t;

static tp_state_t s_tp;

static void touch_read(lv_indev_drv_t *drv, lv_indev_data_t *data)
{
    uint8_t td = 0;
    uint8_t raw[4];
    if (tp_read_regs(TP_REG_TD, &td, 1) != 0) {
        data->state = LV_INDEV_STATE_REL;
        return;
    }
    td &= 0x0F;
    if (td == 0) {
        data->state = LV_INDEV_STATE_REL;
        return;
    }
    if (tp_read_regs(TP_REG_P1, raw, 4) == 0) {
        s_tp.last_x = (int16_t)(((raw[0] & 0x0F) << 8) | raw[1]);
        s_tp.last_y = (int16_t)(((raw[2] & 0x0F) << 8) | raw[3]);
        s_tp.last_state = LV_INDEV_STATE_PR;
    }
    data->point.x = s_tp.last_x;
    data->point.y = s_tp.last_y;
    data->state = s_tp.last_state;
}

void Touch_LVGL_Init(void)
{
    static lv_indev_drv_t indev_drv;
    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = touch_read;
    lv_indev_drv_register(&indev_drv);
}

void Touch_Poll(void)
{
    /* handled by LVGL read_cb */
}
