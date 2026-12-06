#include "App_Main.h"
#include "Int_Motor_Ext.h"
#include "Int_Encoder.h"

#define APP_HOME_TIMEOUT_MS 60000U
#define APP_MOVE_TURNS 20.0 // 20 圈 = 160 mm
#define APP_MOVE_SPEED 6000.0 // 脉冲/秒

void App_Main(void)
{
    HAL_StatusTypeDef status;

    Int_MotorExt_Init();
    // 编码器提供反馈打印;归零和 T 型规划由零点开关及脉冲计数完成。
    if (Int_Encoder_Init() != HAL_OK)
    {
        printf("encoder unavailable, continue with pulse counting\r\n");
    }

    printf("homing...\r\n");
    status = Int_MotorExt_Home(APP_HOME_TIMEOUT_MS);
    if (status != HAL_OK)
    {
        printf("home failed:%u, move cancelled\r\n", (unsigned int)status);
        return;
    }

    // 只有确认零点到位才反向离开:加速 -> 匀速 -> 减速 -> 停止。
    printf("home ok, start T move\r\n");
    Int_MotorExt_Start(MOTOR_DIR1, APP_MOVE_TURNS, APP_MOVE_SPEED);
    if (Int_MotorExt_GetState() != MOTOR_RUN)
    {
        printf("T move start failed\r\n");
    }
}
