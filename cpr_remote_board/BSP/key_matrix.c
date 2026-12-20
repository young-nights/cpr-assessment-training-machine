/**
 * @file    key_matrix.c
 * @brief   3x3 matrix keypad (rows PB12/13/14, cols PC6/7/8)
 */
#include "remote_sys.h"
#include "rt_compat.h"

static const char keys[3][3] = {
    {'3', '2', '1'},
    {'6', '5', '4'},
    {'9', '8', '7'},
};

typedef struct {
    uint8_t col;
    uint8_t row;
    uint8_t pressed;
} key_evt_t;

static void (*s_cb)(char key, uint8_t pressed) = 0;
static uint8_t s_stable[3][3];
static uint8_t s_cnt[3][3];

void Key_SetCallback(void (*cb)(char key, uint8_t pressed))
{
    s_cb = cb;
}

void Key_Scan(void)
{
    for (int c = 0; c < 3; c++) {
        /* drive one column low */
        HAL_GPIO_WritePin(GPIOC, Matrixkey_Column1_Pin << c, GPIO_PIN_RESET);
        Delay_us(20);
        for (int r = 0; r < 3; r++) {
            uint16_t pin = (uint16_t)(Matrixkey_Row1_Pin << r);
            uint8_t raw = (HAL_GPIO_ReadPin(GPIOB, pin) == GPIO_PIN_RESET) ? 0 : 1;
            if (raw != s_stable[r][c]) {
                s_cnt[r][c]++;
                if (s_cnt[r][c] >= 3) {
                    s_stable[r][c] = raw;
                    s_cnt[r][c] = 0;
                    if (s_cb && raw == 0) {
                        s_cb(keys[r][c], 1);
                    } else if (s_cb && raw == 1) {
                        s_cb(keys[r][c], 0);
                    }
                }
            } else {
                s_cnt[r][c] = 0;
            }
        }
        HAL_GPIO_WritePin(GPIOC, Matrixkey_Column1_Pin << c, GPIO_PIN_SET);
    }
}

void Key_Init(void)
{
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) {
            s_stable[r][c] = 1;
        }
    }
}
