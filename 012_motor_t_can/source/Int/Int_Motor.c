#include "Int_Motor.h"
#define BASE_SPEED 1000
// 结构体变量用于存储电机全部参数:方向、距离、速度.
static MOTOR_PARAMS_T motor;
// 用于修改电机的方向的
static void Int_Motor_SetDir(MOTOR_DIR_T dir);
// 用于设置距离:将MM单位转换为电机行走的步数
static void Int_Motor_SetDistance_mm(double distance_mm);
// 用于设置距离:将角度单位转换为电机行走的步数
static void Int_Motor_SetDistance_angle(double distance_angle);
// 用于设置距离:将圈数单位转换为电机行走的步数
static void Int_Motor_SetDistance_turn(double distance_turn);
// 用于设置电机运动速度
static void Int_Motor_SetSpeed(double speed);

void Int_Motor_Init(void)
{
    // 电机处于初始化状态
    motor.motor_state = MOTOR_INIT;

    // 1.设置电机的初始速度
    motor.motor_speed.min_speed = BASE_SPEED;
    // 当前速度为最小速度
    motor.motor_speed.current_speed = motor.motor_speed.min_speed;
    // 加速度
    motor.motor_speed.acc = BASE_SPEED * 2;
    // 减速度
    motor.motor_speed.dec = BASE_SPEED * 2;
}
// 2.控制电机启动方法
void Int_Motor_Start(MOTOR_DIR_T dir, double distance_turn, double speed)
{
    // 设置电机状态:运行状态
    motor.motor_state = MOTOR_RUN;

    printf("start\r\n");
    // 1.电机驱动芯片使能开关开启
    HAL_GPIO_WritePin(MOTOR_EN_GPIO_Port, MOTOR_EN_Pin, GPIO_PIN_SET);
    // 2.确定电机旋转的方向:正转(高电平)->手轮  反转(低电平)->电机方向
    // 设置电机的方向
    Int_Motor_SetDir(dir);

    // 3.设置电机运动距离
    Int_Motor_SetDistance_turn(distance_turn);

    // 4.设置电机速度
    motor.motor_speed.target_speed = speed;
    // 设置电机速度
    Int_Motor_SetSpeed(motor.motor_speed.current_speed);

    // 5.加速阶段、减速阶段、匀速阶段运动距离
    // 加速阶段位移
    motor.motor_distance.acc_step = (motor.motor_speed.target_speed * motor.motor_speed.target_speed - motor.motor_speed.current_speed * motor.motor_speed.current_speed) / (2 * motor.motor_speed.acc);
    // 减速阶段位移
    motor.motor_distance.dec_step = (motor.motor_speed.target_speed * motor.motor_speed.target_speed - motor.motor_speed.current_speed * motor.motor_speed.current_speed) / (2 * motor.motor_speed.dec);

    // 判断图形:三角形
    if (motor.motor_distance.acc_step + motor.motor_distance.dec_step >= motor.motor_distance.target_step)
    {
        double tmp1 = motor.motor_speed.current_speed * motor.motor_speed.current_speed;
        double tmp2 = 2 * motor.motor_speed.acc * motor.motor_speed.dec * motor.motor_distance.target_step;
        double tmp3 = motor.motor_speed.acc + motor.motor_speed.dec;

        // 计算出最大的最大速度
        double max_speed_2 = tmp1 + (tmp2 / tmp3);

        // 重新计算加速度位移和减速度位移
        motor.motor_distance.acc_step = (max_speed_2 - motor.motor_speed.current_speed * motor.motor_speed.current_speed) / (2 * motor.motor_speed.acc);
        // 减速阶段位移
        motor.motor_distance.dec_step = (max_speed_2 - motor.motor_speed.current_speed * motor.motor_speed.current_speed) / (2 * motor.motor_speed.dec);
    }
    else
    {
        // T形状
        motor.motor_distance.constant_step = motor.motor_distance.target_step - motor.motor_distance.acc_step - motor.motor_distance.dec_step;
    }

    // 4.开启定时器5通道1,输出1KHZ方波
    HAL_TIM_PWM_Start_IT(&htim5, TIM_CHANNEL_1);
}

// 3.控制电机停止方法
void Int_Motor_Stop(void)
{
    // 电机状态
    motor.motor_state = MOTOR_STOP;
    // 关闭电机驱动芯片使能开关
    HAL_GPIO_WritePin(MOTOR_EN_GPIO_Port, MOTOR_EN_Pin, GPIO_PIN_RESET);
    // 关闭外设定时器
    HAL_TIM_PWM_Stop_IT(&htim5, TIM_CHANNEL_1);
    printf("end\r\n");
}

/*************************************中断服务程序****************************************** */
// 定时器中断:CNT与CCRX数值相等的时候会执行一次
// 中断服务程序本质,通知PWM个数,向前走了多少步!
void HAL_TIM_PWM_PulseFinishedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM5)
    {
        // 调用Start方法(电机向目标位置开始运动:并非回零操作)
        if (motor.motor_state == MOTOR_RUN)
        {
            motor.motor_distance.current_step++;
            // 电机停止判断:到地方了
            if (motor.motor_distance.current_step >= motor.motor_distance.target_step)
            {
                // 电机停止
                Int_Motor_Stop();
            }
            else
            {
                // 电机运动
                // 加速阶段
                if (motor.motor_distance.current_step <= motor.motor_distance.acc_step)
                {
                    motor.motor_speed.current_speed += motor.motor_speed.acc * 1.0 / motor.motor_speed.current_speed;

                    // 更新电机速度
                    Int_Motor_SetSpeed(motor.motor_speed.current_speed);
                }

                // 减速阶段
                if (motor.motor_distance.current_step >= (motor.motor_distance.acc_step + motor.motor_distance.constant_step))
                {
                    motor.motor_speed.current_speed -= motor.motor_speed.acc * 1.0 / motor.motor_speed.current_speed;
                    // 更新电机速度
                    Int_Motor_SetSpeed(motor.motor_speed.current_speed);
                }
            }
        }
    }
}

// PB12外部中断,当检测到下降沿[光电开关位置被遮挡住],滑台回到零点
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == x_zero_Pin)
    {
        Int_Motor_Stop();
    }
}

// 用于修改电机的方向的方法
static void Int_Motor_SetDir(MOTOR_DIR_T dir)
{
    // 存储电机运动方向
    motor.motor_dir = dir;
    // 手轮方向
    if (motor.motor_dir == HAND_DIR2)
    {
        HAL_GPIO_WritePin(MOTOR_DIR_GPIO_Port, MOTOR_DIR_Pin, GPIO_PIN_SET);
    }
    else
    {
        // 电机方向
        HAL_GPIO_WritePin(MOTOR_DIR_GPIO_Port, MOTOR_DIR_Pin, GPIO_PIN_RESET);
    }
}

// 设置滑台运动距离-mm
// 滑台运动最大距离:240-260mm
static void Int_Motor_SetDistance_mm(double distance_mm)
{

    // 将距离单位mm转为电机行走的步数
    if (distance_mm >= 240)
    {
        // 约束滑台能运动最大距离
        distance_mm = 240;
    }
    motor.motor_distance.target_step = distance_mm / 8.0 * 1600;
}

// 设置滑台运动距离-角度单位
static void Int_Motor_SetDistance_angle(double distance_angle)
{

    if (distance_angle >= 360 * 30)
    {
        distance_angle = 360 * 30;
    }

    motor.motor_distance.target_step = distance_angle / 360.0 * 1600;
}

// 设置滑台运动距离-圈数
static void Int_Motor_SetDistance_turn(double distance_turn)
{
    if (distance_turn >= 30)
    {
        distance_turn = 30;
    }

    motor.motor_distance.target_step = distance_turn * 1600.0;
}

static void Int_Motor_SetSpeed(double speed)
{

    // 先计算出走一步用多少时间,PWM一个时钟周期时间
    double arr_reg = 1000000.0 / speed;

    // 更新定时器ARR数值
    __HAL_TIM_SetAutoreload(&htim5, arr_reg - 1);
    // 更新CCRX数值
    __HAL_TIM_SetCompare(&htim5, TIM_CHANNEL_1, arr_reg / 2.0);
}

/***********************归零方法********************************/
void Int_Motor_Reset(void)
{

    // 如果已经在零点位置,不能继续会零点！
    if (HAL_GPIO_ReadPin(x_zero_GPIO_Port, x_zero_Pin) == GPIO_PIN_RESET)
    {
        printf("zero hehe\r\n");

        return;
    }
    // 归零操作
    //  1.电机驱动芯片使能开关开启
    HAL_GPIO_WritePin(MOTOR_EN_GPIO_Port, MOTOR_EN_Pin, GPIO_PIN_SET);
    // 2.归零方向:手轮方向
    Int_Motor_SetDir(HAND_DIR2);
    // 3.设置滑台归零速度->最快
    Int_Motor_SetSpeed(6000);
    // 4.开启定时器,滑台归零
    HAL_TIM_PWM_Start_IT(&htim5, TIM_CHANNEL_1);
}

MOTOR_STATE_T Int_Motor_GetState(void)
{
    return motor.motor_state;
}

double Int_Motor_GetSpeed(void)
{
    return motor.motor_speed.current_speed;
}