#include "App_Main.h"

void task1(void *arg);

void App_Main(void)
{

    // 1.创建动态任务
    xTaskCreate(task1, "task1", 128, NULL, 3, NULL);

    // 2.启动调度器
    vTaskStartScheduler();
}

// 任务1回调
void task1(void *arg)
{
    Int_W5500_Init();
    while(1){

    }
}
