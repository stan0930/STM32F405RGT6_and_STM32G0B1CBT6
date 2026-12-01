#include "App_Main.h"

void console_to_gateway(void *params);
void gateway_to_console(void *params);

void App_Main(void)
{
    //1.用于给电机下发数据任务
    xTaskCreate(console_to_gateway,"task1",512,NULL,3,NULL);
    //2.用于上报数据任务
    //xTaskCreate(gateway_to_console,"task2",512,NULL,3,NULL);

    vTaskStartScheduler();
}