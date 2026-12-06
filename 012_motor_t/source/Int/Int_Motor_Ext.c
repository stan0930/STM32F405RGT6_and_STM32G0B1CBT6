#include "Int_Motor_Ext.h"
#include "Int_Encoder.h"
#include <math.h>
#define BASE_SPEED 1000
#define HOME_SPEED 3000.0 // 脉冲/秒,按现有接线向 HAND_DIR2 找零点
#define HOME_SETTLE_MS 10U

// 七段示例参数:速度单位为脉冲/秒,加减速度沿用 Init() 中的设置。
#define SEVEN_MIDDLE_SPEED 3000.0
#define SEVEN_PEAK_SPEED 6000.0
#define SEVEN_HOLD_TURNS 1.0 // 三个匀速段各走一圈
#define MOTOR_STEPS_PER_TURN 1600.0
#define MOTOR_MAX_STEPS (30.0 * MOTOR_STEPS_PER_TURN)
#define SEVEN_STAGE_COUNT 7U

typedef struct
{
    double target_speed;
    uint32_t steps;
} MOTOR_STAGE_T;

static MOTOR_STAGE_T seven_stages[SEVEN_STAGE_COUNT];
static uint8_t seven_stage_active;
static uint8_t seven_stage_index;
static uint32_t seven_stage_step;
static volatile uint8_t extension_owns_irq;
static volatile uint8_t homing_active;
static volatile uint8_t home_reached;

// 结构体变量用于存储电机全部参数:方向、距离、速度.
static volatile MOTOR_PARAMS_T motor;
// 用于修改电机的方向的
static void Int_MotorExt_SetDir(MOTOR_DIR_T dir);
// 用于设置距离:将圈数单位转换为电机行走的步数
static void Int_MotorExt_SetDistance_turn(double distance_turn);
// 用于设置电机运动速度
static void Int_MotorExt_SetSpeed(double speed);
static void Int_MotorExt_UpdateSevenStage(void);

void Int_MotorExt_Init(void)
{
    MOTOR_PARAMS_T initial = {MOTOR_DIR1, {0, 0, 0, 0, 0}, MOTOR_INIT, {0, 0, 0, 0, 0}};
    motor = initial;
    seven_stage_active = 0;
    seven_stage_index = 0;
    seven_stage_step = 0;
    extension_owns_irq = 0;
    homing_active = 0;
    home_reached = 0;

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

HAL_StatusTypeDef Int_MotorExt_Home(uint32_t timeout_ms)
{
    uint32_t started_at;
    uint32_t primask;
    HAL_StatusTypeDef status = HAL_OK;

    // 本接口会等待中断和系统节拍,只能在主线程且中断开启时调用。
    if (__get_IPSR() != 0U || __get_PRIMASK() != 0U || timeout_ms == 0U ||
        !(motor.motor_speed.min_speed > 0.0))
    {
        return HAL_ERROR;
    }
    primask = __get_PRIMASK();
    __disable_irq();
    if (extension_owns_irq || Int_Motor_GetState() == MOTOR_RUN)
    {
        __set_PRIMASK(primask);
        return HAL_BUSY;
    }

    home_reached = 0;
    seven_stage_active = 0;
    __HAL_GPIO_EXTI_CLEAR_IT(x_zero_Pin);
    if (HAL_GPIO_ReadPin(x_zero_GPIO_Port, x_zero_Pin) == GPIO_PIN_RESET)
    {
        // 上电时已经压住零点,无需等待一个不会再出现的下降沿。
        home_reached = 1;
        Int_MotorExt_Stop();
    }
    else
    {
        motor.motor_distance.current_step = 0;
        motor.motor_distance.target_step = MOTOR_MAX_STEPS;
        motor.motor_speed.current_speed = HOME_SPEED;
        Int_MotorExt_SetDir(HAND_DIR2);
        Int_MotorExt_SetSpeed(HOME_SPEED);
        __HAL_TIM_SET_COUNTER(&htim5, 0);
        htim5.Instance->EGR = TIM_EGR_UG;
        __HAL_TIM_CLEAR_FLAG(&htim5, TIM_FLAG_UPDATE | TIM_FLAG_CC1);
        homing_active = 1;
        extension_owns_irq = 1;
        motor.motor_state = MOTOR_RUN;
        HAL_GPIO_WritePin(MOTOR_EN_GPIO_Port, MOTOR_EN_Pin, GPIO_PIN_SET);
        status = HAL_TIM_PWM_Start_IT(&htim5, TIM_CHANNEL_1);
        if (status != HAL_OK)
        {
            Int_MotorExt_Stop();
        }
    }
    __set_PRIMASK(primask);
    if (status != HAL_OK)
    {
        return status;
    }

    started_at = HAL_GetTick();
    while (homing_active)
    {
        // 轮询兜底,即使漏掉外部中断也能识别已经有效的零点电平。
        primask = __get_PRIMASK();
        __disable_irq();
        if (homing_active &&
            HAL_GPIO_ReadPin(x_zero_GPIO_Port, x_zero_Pin) == GPIO_PIN_RESET)
        {
            home_reached = 1;
            Int_MotorExt_Stop();
        }
        else if (homing_active && (uint32_t)(HAL_GetTick() - started_at) >= timeout_ms)
        {
            Int_MotorExt_Stop();
            status = HAL_TIMEOUT;
        }
        __set_PRIMASK(primask);
        if (homing_active)
        {
            HAL_Delay(1);
        }
    }
    if (status != HAL_OK || !home_reached)
    {
        return status == HAL_OK ? HAL_ERROR : status;
    }
    HAL_Delay(HOME_SETTLE_MS);
    return HAL_GPIO_ReadPin(x_zero_GPIO_Port, x_zero_Pin) == GPIO_PIN_RESET ? HAL_OK : HAL_ERROR;
}

// 2.控制电机启动方法
void Int_MotorExt_Start(MOTOR_DIR_T dir, double distance_turn, double speed)
{
    uint32_t primask;
    HAL_StatusTypeDef status;

    // 一次只执行一个运动,避免覆盖中断正在使用的参数。
    if (motor.motor_state == MOTOR_RUN || extension_owns_irq ||
        Int_Motor_GetState() == MOTOR_RUN ||
        (dir != MOTOR_DIR1 && dir != HAND_DIR2) ||
        !(distance_turn > 0.0) ||
        !(motor.motor_speed.min_speed > 0.0) ||
        !(motor.motor_speed.acc > 0.0 && motor.motor_speed.dec > 0.0) ||
        !(speed >= motor.motor_speed.min_speed && speed <= 100000.0))
    {
        return;
    }

    seven_stage_active = 0;
    motor.motor_distance.current_step = 0;
    motor.motor_distance.constant_step = 0;
    motor.motor_speed.current_speed = motor.motor_speed.min_speed;

    // 2.确定电机旋转的方向:正转(高电平)->手轮  反转(低电平)->电机方向
    // 设置电机的方向
    Int_MotorExt_SetDir(dir);

    // 3.设置电机运动距离
    Int_MotorExt_SetDistance_turn(distance_turn);

    // 4.设置电机速度
    motor.motor_speed.target_speed = speed;
    // 设置电机速度
    Int_MotorExt_SetSpeed(motor.motor_speed.current_speed);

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
        motor.motor_speed.target_speed = sqrt(max_speed_2);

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

    // 规划完成后再接管中断并启动,避免零点中断停车后又被主线程启动。
    primask = __get_PRIMASK();
    __disable_irq();
    if (dir == HAND_DIR2 &&
        HAL_GPIO_ReadPin(x_zero_GPIO_Port, x_zero_Pin) == GPIO_PIN_RESET)
    {
        __set_PRIMASK(primask);
        return;
    }
    __HAL_GPIO_EXTI_CLEAR_IT(x_zero_Pin);
    // 立即装载 ARR/CCR 预装载值,清除上次运动的计数和中断标志。
    __HAL_TIM_SET_COUNTER(&htim5, 0);
    htim5.Instance->EGR = TIM_EGR_UG;
    __HAL_TIM_CLEAR_FLAG(&htim5, TIM_FLAG_UPDATE | TIM_FLAG_CC1);
    extension_owns_irq = 1;
    motor.motor_state = MOTOR_RUN;
    status = HAL_OK;
    if (Int_Encoder_IsReady())
    {
        status = Int_Encoder_Start();
    }
    if (status == HAL_OK)
    {
        HAL_GPIO_WritePin(MOTOR_EN_GPIO_Port, MOTOR_EN_Pin, GPIO_PIN_SET);
        status = HAL_TIM_PWM_Start_IT(&htim5, TIM_CHANNEL_1);
    }
    if (status != HAL_OK)
    {
        Int_MotorExt_Stop();
    }
    __set_PRIMASK(primask);
}

HAL_StatusTypeDef Int_Motor_StartSevenStage(MOTOR_DIR_T dir)
{
    static const double target_speeds[SEVEN_STAGE_COUNT] = {
        SEVEN_MIDDLE_SPEED, // 1.从 BASE_SPEED 加速到中速
        SEVEN_MIDDLE_SPEED, // 2.中速匀速
        SEVEN_PEAK_SPEED,   // 3.从中速加速到高速
        SEVEN_PEAK_SPEED,   // 4.高速匀速
        SEVEN_MIDDLE_SPEED, // 5.从高速减速到中速
        SEVEN_MIDDLE_SPEED, // 6.中速匀速
        BASE_SPEED         // 7.从中速减速到起步速度,然后停止
    };
    double previous_speed = BASE_SPEED;
    double distance;
    uint32_t total_steps = 0;
    uint32_t primask;
    uint8_t i;
    HAL_StatusTypeDef status;

    if (motor.motor_state == MOTOR_RUN || extension_owns_irq ||
        Int_Motor_GetState() == MOTOR_RUN)
    {
        return HAL_BUSY;
    }
    if ((dir != MOTOR_DIR1 && dir != HAND_DIR2) ||
        !(motor.motor_speed.acc > 0.0 && motor.motor_speed.dec > 0.0) ||
        !(SEVEN_MIDDLE_SPEED > BASE_SPEED &&
          SEVEN_PEAK_SPEED > SEVEN_MIDDLE_SPEED && SEVEN_PEAK_SPEED <= 100000.0))
    {
        return HAL_ERROR;
    }

    // 先规划每段步数。加减速用 v^2-v0^2=2as,匀速段用圈数换算。
    for (i = 0; i < SEVEN_STAGE_COUNT; i++)
    {
        seven_stages[i].target_speed = target_speeds[i];
        if (target_speeds[i] > previous_speed)
        {
            distance = (target_speeds[i] * target_speeds[i] -
                        previous_speed * previous_speed) / (2.0 * motor.motor_speed.acc);
        }
        else if (target_speeds[i] < previous_speed)
        {
            distance = (previous_speed * previous_speed -
                        target_speeds[i] * target_speeds[i]) / (2.0 * motor.motor_speed.dec);
        }
        else
        {
            distance = SEVEN_HOLD_TURNS * MOTOR_STEPS_PER_TURN;
        }

        if (!(distance > 0.0 && distance <= MOTOR_MAX_STEPS))
        {
            return HAL_ERROR;
        }
        // 脉冲个数必须为整数,不足一个脉冲时向上取整。
        seven_stages[i].steps = (uint32_t)distance;
        if (seven_stages[i].steps < distance)
        {
            seven_stages[i].steps++;
        }
        total_steps += seven_stages[i].steps;
        previous_speed = target_speeds[i];
    }
    if (total_steps > MOTOR_MAX_STEPS)
    {
        return HAL_ERROR;
    }

    // 启动这几步不能被零点中断打断;退出后挂起的零点中断仍可正常停车。
    primask = __get_PRIMASK();
    __disable_irq();
    motor.motor_distance.current_step = 0;
    motor.motor_distance.target_step = total_steps;
    motor.motor_speed.current_speed = BASE_SPEED;
    motor.motor_speed.target_speed = SEVEN_PEAK_SPEED;
    seven_stage_index = 0;
    seven_stage_step = 0;
    seven_stage_active = 1;
    Int_MotorExt_SetDir(dir);
    Int_MotorExt_SetSpeed(motor.motor_speed.current_speed);
    __HAL_TIM_SET_COUNTER(&htim5, 0);
    htim5.Instance->EGR = TIM_EGR_UG;
    __HAL_TIM_CLEAR_FLAG(&htim5, TIM_FLAG_UPDATE | TIM_FLAG_CC1);
    extension_owns_irq = 1;
    motor.motor_state = MOTOR_RUN;
    status = HAL_OK;
    if (Int_Encoder_IsReady())
    {
        status = Int_Encoder_Start();
    }
    if (status == HAL_OK)
    {
        HAL_GPIO_WritePin(MOTOR_EN_GPIO_Port, MOTOR_EN_Pin, GPIO_PIN_SET);
        status = HAL_TIM_PWM_Start_IT(&htim5, TIM_CHANNEL_1);
    }
    if (status != HAL_OK)
    {
        HAL_TIM_PWM_Stop_IT(&htim5, TIM_CHANNEL_1);
        Int_Encoder_Stop();
        HAL_GPIO_WritePin(MOTOR_EN_GPIO_Port, MOTOR_EN_Pin, GPIO_PIN_RESET);
        seven_stage_active = 0;
        motor.motor_speed.current_speed = 0;
        motor.motor_state = MOTOR_STOP;
        extension_owns_irq = 0;
    }
    __set_PRIMASK(primask);
    return status;
}

// TIM5 每输出一个脉冲执行一次,段间只更新速度,保持 PWM 连续输出。
static void Int_MotorExt_UpdateSevenStage(void)
{
    uint32_t primask = __get_PRIMASK();
    double target_speed;
    double speed;

    // 避免零点中断停车后,本次回调又写回旧速度。此处不做打印或延时。
    __disable_irq();
    if (!seven_stage_active || motor.motor_state != MOTOR_RUN)
    {
        __set_PRIMASK(primask);
        return;
    }
    target_speed = seven_stages[seven_stage_index].target_speed;
    speed = motor.motor_speed.current_speed;

    seven_stage_step++;
    if (seven_stage_step >= seven_stages[seven_stage_index].steps)
    {
        // 每段边界校正离散计算误差,确保匀速段保持目标速度。
        motor.motor_speed.current_speed = target_speed;
        seven_stage_step = 0;
        seven_stage_index++;
        if (seven_stage_index >= SEVEN_STAGE_COUNT)
        {
            Int_MotorExt_Stop();
            __set_PRIMASK(primask);
            return;
        }
    }
    else
    {
        // 一个脉冲间隔约为 1/speed 秒,所以每步速度变化约为 a/speed。
        if (speed < target_speed)
        {
            speed += motor.motor_speed.acc / speed;
            if (speed > target_speed)
            {
                speed = target_speed;
            }
        }
        else if (speed > target_speed)
        {
            speed -= motor.motor_speed.dec / speed;
            if (speed < target_speed)
            {
                speed = target_speed;
            }
        }
        motor.motor_speed.current_speed = speed;
    }
    Int_MotorExt_SetSpeed(motor.motor_speed.current_speed);
    __set_PRIMASK(primask);
}

// 3.控制电机停止方法
void Int_MotorExt_Stop(void)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    seven_stage_active = 0;
    homing_active = 0;
    // 电机状态
    motor.motor_state = MOTOR_STOP;
    // 关闭电机驱动芯片使能开关
    HAL_GPIO_WritePin(MOTOR_EN_GPIO_Port, MOTOR_EN_Pin, GPIO_PIN_RESET);
    // 关闭外设定时器
    HAL_TIM_PWM_Stop_IT(&htim5, TIM_CHANNEL_1);
    Int_Encoder_Stop();
    motor.motor_speed.current_speed = 0;
    extension_owns_irq = 0;
    __set_PRIMASK(primask);
}

/*************************************中断服务程序****************************************** */
// 定时器中断:CNT与CCRX数值相等的时候会执行一次
// 中断服务程序本质,通知PWM个数,向前走了多少步!
static void Int_MotorExt_PulseFinishedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM5 && htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1)
    {
        // 调用Start方法(电机向目标位置开始运动:并非回零操作)
        if (motor.motor_state == MOTOR_RUN)
        {
            if (homing_active)
            {
                if (HAL_GPIO_ReadPin(x_zero_GPIO_Port, x_zero_Pin) == GPIO_PIN_RESET)
                {
                    home_reached = 1;
                    Int_MotorExt_Stop();
                }
                else if (++motor.motor_distance.current_step >= MOTOR_MAX_STEPS)
                {
                    // 最多找零 30 圈(240 mm),未找到零点时不能继续后续运动。
                    Int_MotorExt_Stop();
                }
                return;
            }
            motor.motor_distance.current_step++;
            if (seven_stage_active)
            {
                Int_MotorExt_UpdateSevenStage();
                return;
            }
            // 电机停止判断:到地方了
            if (motor.motor_distance.current_step >= motor.motor_distance.target_step)
            {
                // 电机停止
                Int_MotorExt_Stop();
            }
            else
            {
                // 电机运动
                // 加速阶段
                if (motor.motor_distance.current_step <= motor.motor_distance.acc_step)
                {
                    motor.motor_speed.current_speed += motor.motor_speed.acc * 1.0 / motor.motor_speed.current_speed;
                    if (motor.motor_speed.current_speed > motor.motor_speed.target_speed)
                    {
                        motor.motor_speed.current_speed = motor.motor_speed.target_speed;
                    }

                    // 更新电机速度
                    Int_MotorExt_SetSpeed(motor.motor_speed.current_speed);
                }
                // 减速阶段
                else if (motor.motor_distance.current_step >= (motor.motor_distance.acc_step + motor.motor_distance.constant_step))
                {
                    motor.motor_speed.current_speed -= motor.motor_speed.dec * 1.0 / motor.motor_speed.current_speed;
                    if (motor.motor_speed.current_speed < motor.motor_speed.min_speed)
                    {
                        motor.motor_speed.current_speed = motor.motor_speed.min_speed;
                    }
                    // 更新电机速度
                    Int_MotorExt_SetSpeed(motor.motor_speed.current_speed);
                }
                else
                {
                    // 匀速段校正离散积分误差,保持规划的目标速度。
                    motor.motor_speed.current_speed = motor.motor_speed.target_speed;
                    Int_MotorExt_SetSpeed(motor.motor_speed.current_speed);
                }
            }
        }
    }
}

// 用于修改电机的方向的方法
static void Int_MotorExt_SetDir(MOTOR_DIR_T dir)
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

// 设置滑台运动距离-圈数
static void Int_MotorExt_SetDistance_turn(double distance_turn)
{
    if (distance_turn >= 30)
    {
        distance_turn = 30;
    }

    motor.motor_distance.target_step = distance_turn * 1600.0;
}

static void Int_MotorExt_SetSpeed(double speed)
{

    // 先计算出走一步用多少时间,PWM一个时钟周期时间
    double arr_reg = 1000000.0 / speed;

    // 更新定时器ARR数值
    __HAL_TIM_SetAutoreload(&htim5, arr_reg - 1);
    // 更新CCRX数值
    __HAL_TIM_SetCompare(&htim5, TIM_CHANNEL_1, arr_reg / 2.0);
}

MOTOR_STATE_T Int_MotorExt_GetState(void)
{
    return motor.motor_state;
}

double Int_MotorExt_GetSpeed(void)
{
    // Cortex-M4 上 double 为 64 位,读取时防止被中断更新一半。
    uint32_t primask = __get_PRIMASK();
    double speed;
    __disable_irq();
    speed = motor.motor_speed.current_speed;
    __set_PRIMASK(primask);
    return speed;
}

// 扩展运动未启动时返回 0,继续调用原 HAL 中断处理。
uint8_t Int_MotorExt_HandleTIM5IRQ(void)
{
    uint32_t primask = __get_PRIMASK();
    // 更新速度和停车不能交错,避免零点停车后又写回旧速度。
    __disable_irq();
    if (!extension_owns_irq)
    {
        __set_PRIMASK(primask);
        return 0;
    }
    if ((htim5.Instance->SR & TIM_FLAG_CC1) &&
        (htim5.Instance->DIER & TIM_IT_CC1))
    {
        __HAL_TIM_CLEAR_FLAG(&htim5, TIM_FLAG_CC1);
        htim5.Channel = HAL_TIM_ACTIVE_CHANNEL_1;
        Int_MotorExt_PulseFinishedCallback(&htim5);
        htim5.Channel = HAL_TIM_ACTIVE_CHANNEL_CLEARED;
    }
    __set_PRIMASK(primask);
    return 1;
}

// 扩展运动的零点停车;原模式仍使用旧的 HAL_GPIO_EXTI_Callback。
uint8_t Int_MotorExt_HandleZeroIRQ(void)
{
    if (!extension_owns_irq || !__HAL_GPIO_EXTI_GET_IT(x_zero_Pin))
    {
        return 0;
    }
    __HAL_GPIO_EXTI_CLEAR_IT(x_zero_Pin);
    // 离开零点时允许开关释放/抖动;向零点运动时仍立即停车。
    if (HAL_GPIO_ReadPin(x_zero_GPIO_Port, x_zero_Pin) == GPIO_PIN_RESET &&
        (homing_active || motor.motor_dir == HAND_DIR2))
    {
        if (homing_active)
        {
            home_reached = 1;
        }
        Int_MotorExt_Stop();
    }
    return 1;
}
