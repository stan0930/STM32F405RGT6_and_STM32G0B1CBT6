#include "Int_Motor.h"
void Int_Motor_Init(void)
{

    // 1.初始化编码器
    Int_Encoder_Init();
}
// 2.控制电机启动方法
void Int_Motor_Start(void)
{
    printf("start\r\n");
    // 1.电机驱动芯片使能开关开启
    HAL_GPIO_WritePin(MOTOR_EN_GPIO_Port, MOTOR_EN_Pin, GPIO_PIN_SET);
    // 2.确定电机旋转的方向:正转->手轮  反转->电机方向
    HAL_GPIO_WritePin(MOTOR_DIR_GPIO_Port, MOTOR_DIR_Pin, GPIO_PIN_SET);

    // 开启编码器,可以获取到电机实际行走距离
    Int_Encoder_Start();

    // 3.开启定时器5通道1,输出1KHZ方波
    HAL_TIM_PWM_Start_IT(&htim5, TIM_CHANNEL_1);
}

// 3.控制电机停止方法
void Int_Motor_Stop(void)
{
    // 关闭电机驱动芯片使能开关
    HAL_GPIO_WritePin(MOTOR_EN_GPIO_Port, MOTOR_EN_Pin, GPIO_PIN_RESET);
    // 关闭外设定时器
    HAL_TIM_PWM_Stop_IT(&htim5, TIM_CHANNEL_1);

    // 关闭编码器
    Int_Encoder_Stop();
    printf("end\r\n");
}


//中断



// 我重写编码器模块提供弱函数,此函数每个1ms执行一次,而且可以获取到编码器计数值
void Int_Encoder_CallBack(uint32_t Encoder_CNT)
{
    printf("encoder_cnt:%d\r\n", Encoder_CNT);
    uint32_t step = Encoder_CNT / 4096.0 * 1600;
    if (step >= 18 * 1600)
    {
        Int_Motor_Stop();
    }
}
