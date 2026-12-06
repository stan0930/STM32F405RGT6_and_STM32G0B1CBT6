#include "App_MotorExamples.h"
#include "Int_Motor_Ext.h"
#include "Int_Encoder.h"

#define APP_MOVE_TURNS 5.0
#define APP_MOVE_SPEED 3000.0
#define APP_PAUSE_MS 1000U

// Start() 不会等待运动完成,所以要查询状态;等待期间继续打印编码器步数。
static void App_WaitMotorStop(void)
{
    do
    {
        int32_t encoder_count = Int_Encoder_GetNumber();
        uint32_t counts_per_turn = Int_Encoder_GetCountsPerTurn();
        int32_t step = (int32_t)((int64_t)encoder_count * 1600 / counts_per_turn);

        printf("encoder_cnt:%ld, step:%ld, speed:%.1f\r\n",
               (long)encoder_count, (long)step, Int_MotorExt_GetSpeed());
        HAL_Delay(50);
    } while (Int_MotorExt_GetState() == MOTOR_RUN);

    // 停止后再打印一次,保留本段最终步数。
    printf("end step:%ld\r\n",
           (long)((int64_t)Int_Encoder_GetNumber() * 1600 /
                  Int_Encoder_GetCountsPerTurn()));
}

void App_Main_TLoop(void)
{
    Int_MotorExt_Init();
    // 内部初始化 DWT/I2C,配置分辨率并恢复 A/B 的 TIM1 复用。
    if (Int_Encoder_Init() != HAL_OK)
    {
        printf("encoder init failed: check wiring and I2C\r\n");
        return;
    }
    // 每次运动:加速->匀速->减速->停止。完成后才等待、换向。
    // 5 圈=8000 步,3000 脉冲/秒时有足够距离形成 T 型曲线。
    while (1)
    {
        Int_MotorExt_Start(MOTOR_DIR1, APP_MOVE_TURNS, APP_MOVE_SPEED);
        App_WaitMotorStop();
        HAL_Delay(APP_PAUSE_MS);

        Int_MotorExt_Start(HAND_DIR2, APP_MOVE_TURNS, APP_MOVE_SPEED);
        App_WaitMotorStop();
        HAL_Delay(APP_PAUSE_MS);
    }
}
