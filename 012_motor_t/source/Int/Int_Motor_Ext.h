#ifndef __INT_MOTOR_EXT_H__
#define __INT_MOTOR_EXT_H__

#include "Int_Motor.h"

// 扩展控制器有独立参数,与原 Int_Motor_* 方法不混用。
// 原来的三角形/T 型、停止、归零和 HAL 回调保留在 Int_Motor.c。
void Int_MotorExt_Init(void);
// 主线程阻塞归零:PB12 低电平有效,成功才返回 HAL_OK;超时/超行程会停车。
HAL_StatusTypeDef Int_MotorExt_Home(uint32_t timeout_ms);
void Int_MotorExt_Start(MOTOR_DIR_T dir, double distance_turn, double speed);
HAL_StatusTypeDef Int_Motor_StartSevenStage(MOTOR_DIR_T dir);
void Int_MotorExt_Stop(void);
MOTOR_STATE_T Int_MotorExt_GetState(void);
double Int_MotorExt_GetSpeed(void);

// 只供中断入口调用:扩展运动未启动时返回 0,继续原来的中断流程。
uint8_t Int_MotorExt_HandleTIM5IRQ(void);
uint8_t Int_MotorExt_HandleZeroIRQ(void);

#endif /* __INT_MOTOR_EXT_H__ */
