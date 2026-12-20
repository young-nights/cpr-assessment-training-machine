#include "bsp_typedef.h"

RecordStruct Record;
FlagStruct Flag;

void system_param_init(void)
{
    Record.menu_index = 0;
    Record.nrf_if_connected = 0;
    Record.mode_data_in_set = 3;
    Record.set_work_time = 200;
    Record.set_press_rate = 70;
    Record.set_air_rate = 50;
}

void all_project_event_init(void)
{
    /* events removed in bare-metal port */
}


void battery_recharge_enable(void) { Battery_EnableCharge(); }
void battery_recharge_disable(void) { Battery_DisableCharge(); }
