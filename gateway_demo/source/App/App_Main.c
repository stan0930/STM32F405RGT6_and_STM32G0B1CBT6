#include "App_Main.h"
void App_Main(void)
{

    // 1.用于给电机下发数据任务
    xTaskCreate(console_to_gateway, "task1", 512, NULL, 3, NULL);
    // 2.用于上报数据任务
    // xTaskCreate(gateway_to_console, "task2", 512, NULL, 3, NULL);
    // 启动调度器
    vTaskStartScheduler();
}
