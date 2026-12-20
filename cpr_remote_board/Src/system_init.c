/**
 * @file    system_init.c
 * @brief   SystemInit + entry shims for CMSIS startup
 */
#include <stdint.h>

extern int main(void);

uint32_t SystemCoreClock = 8000000U;

void SystemInit(void)
{
    /* Flash prefetch optional; clock configured in SystemClock_Config */
}

void entry(void)
{
    (void)main();
    while (1) {
    }
}

const uint8_t AHBPrescTable[16] = {0,0,0,0,0,0,0,0,1,2,3,4,6,7,8,9};
const uint8_t APBPrescTable[8]  = {0,0,0,0,1,2,3,4};
