#ifndef __INT_ENCODER_H__
#define __INT_ENCODER_H__

#include "tim.h"

#define ENCODER_DEFAULT_RESOLUTION 0x03FFU

// 先初始化 TIM1/TIM6;函数内部初始化 DWT、软件 I2C 并配置 MT6701。
HAL_StatusTypeDef Int_Encoder_Init(void);
// 每次开启从 0 计数;重复开启不会清掉正在采集的计数。
HAL_StatusTypeDef Int_Encoder_Start(void);
// 停止采集但保留本次计数,下次 Start() 再清零。
void Int_Encoder_Stop(void);
uint8_t Int_Encoder_IsReady(void);

// 有符号净位移计数,A/B 接线决定正负。默认每圈 4096 个计数。
int32_t Int_Encoder_GetNumber(void);
uint32_t Int_Encoder_GetCountsPerTurn(void);
double Int_Encoder_GetTurns(void);
double Int_Encoder_GetDistance_mm(void);

// 保留原工程的方法名。resolution 是 10 位寄存器值,不是四倍频后的计数。
// 仅在停止时、主循环中调用;值不同才执行原工程的编程命令,并读回校验。
HAL_StatusTypeDef Int_Encoder_SetResulution(uint16_t resolution);

// TIM6 每 1 ms 自动调用;可在 App 中重写,中断中不要打印或延时。
void Int_Encoder_CallBack(int32_t Encoder_CNT);

#endif /* __INT_ENCODER_H__ */
