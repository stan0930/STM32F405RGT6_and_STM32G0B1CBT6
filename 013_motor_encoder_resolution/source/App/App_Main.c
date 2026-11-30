#include "App_Main.h"
#include "Com_DWT.h"
#include "Int_Motor.h"
void App_Main(void)
{

    // 0.软件模拟的I2C底层通信依赖DWT定时器,进行延时
    Com_DWT_Init();
    // 电机初始化方法
    Int_Motor_Init();
    // 电机启动
    Int_Motor_Start();

}
