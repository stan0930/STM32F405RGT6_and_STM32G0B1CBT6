# 电机与编码器调用说明

## 默认流程：先归零，再 T 型运动

当前启动入口 `source/App/App_Main.c` 使用扩展控制器执行一次：

1. 初始化扩展电机控制器和编码器。编码器初始化失败时提示，并继续按脉冲计数运动。
2. 向 `HAND_DIR2` 方向以 3000 脉冲/秒归零，PB12 低电平表示到位。
   上电时已经到位则跳过找零；到位停车后等待 10 ms，再确认零点仍有效。
3. 归零成功后向 `MOTOR_DIR1` 方向执行 T 型运动：1000→6000→1000 脉冲/秒，
   20 圈（32000 步、160 mm），到达目标后停止。加减速度均为 2000 脉冲/秒²。

归零最多搜索 30 圈（240 mm），并有 60 秒超时。未找到零点、开关不稳定或
启动失败都会停止并取消后续运动。离开零点时不会因该开关抖动再次停车，
向零点运动时开关仍会立即触发停车。此流程是开环脉冲规划，编码器用于反馈打印。

核心调用顺序：

```c
Int_MotorExt_Init();
if (Int_MotorExt_Home(60000U) == HAL_OK)
{
    Int_MotorExt_Start(MOTOR_DIR1, 20.0, 6000.0);
}
```

在 `App_Main.c` 顶部修改 `APP_MOVE_TURNS`、`APP_MOVE_SPEED` 和
`APP_HOME_TIMEOUT_MS`。归零速度在 `Int_Motor_Ext.c` 的 `HOME_SPEED` 调整。
`Int_MotorExt_Home()` 是阻塞接口，只能在主线程且中断开启时调用。
距离不足以达到目标速度时，扩展算法自动采用三角形曲线。

`source/Int/Int_Motor.c/.h` 中原来的接口仍保留。原方法与扩展方法共用 TIM5 和电机引脚，
同一时刻只使用其中一套。

## 新增控制器

`source/Int/Int_Motor_Ext.c/.h` 有独立的运动参数和方法：

| 方法 | 作用 |
| --- | --- |
| `Int_MotorExt_Init()` | 初始化扩展控制器 |
| `Int_MotorExt_Home(timeout_ms)` | 阻塞归零；成功返回 `HAL_OK`，超时返回 `HAL_TIMEOUT`，超行程或开关不稳定返回 `HAL_ERROR` |
| `Int_MotorExt_Start(dir, turn, speed)` | 扩展三角形/T 型运动，支持每次重新计步 |
| `Int_Motor_StartSevenStage(dir)` | 连续七段运动，返回 HAL 状态 |
| `Int_MotorExt_Stop()` | 停止扩展运动及编码器 |
| `Int_MotorExt_GetState()` | 查询扩展运动状态 |
| `Int_MotorExt_GetSpeed()` | 读取扩展运动速度 |

归零或调用新增启动接口时，中断入口路由到扩展控制器。
否则继续调用原 `HAL_TIM_PWM_PulseFinishedCallback()` 和零点回调。

七段调用示例：

```c
#include "Int_Motor_Ext.h"
#include "Int_Encoder.h"

Int_MotorExt_Init();
if (Int_Encoder_Init() == HAL_OK)
{
    Int_Motor_StartSevenStage(MOTOR_DIR1);
}
```

默认 1000→3000、匀速一圈、3000→6000、匀速一圈、6000→3000、
匀速一圈、3000→1000 后停止，全程约 111.5 mm。
速度和圈数参数只在 `Int_Motor_Ext.c` 顶部调整。
这是七个速度阶段，不是限制加加速度的 S 曲线。

`source/App/App_MotorExamples.c` 中保留新增的 `App_Main_TLoop()`：
每段 5 圈(40 mm)、目标速度 3000 脉冲/秒，运动完成后停 1 秒再换向，
等待时打印编码器计数、step 和扩展速度。该示例默认不执行。
需要使用时在 `main()` 的用户代码区域选用 `App_Main_TLoop()`，
并包含 `App_MotorExamples.h`。

## 编码器

从 `013_motor_encoder_resolution` 迁入了 MT6701 编码器与软件 I²C。
Keil 文件分组、包含路径、TIM1/TIM6 和相关 GPIO 已配置。
`main()` 已初始化 TIM1 和 TIM6；当前 `App_Main()` 会初始化编码器，
归零结束后开始 T 型运动时从 0 采集反馈。

| 方法 | 作用 |
| --- | --- |
| `Int_Encoder_Init()` | 内部初始化 DWT、软件 I²C，配置并读回默认分辨率 |
| `Int_Encoder_Start()` | 开始采集，从 0 计数；运行中重复调用不清零 |
| `Int_Encoder_Stop()` | 停止采集，保留最后读数 |
| `Int_Encoder_GetNumber()` | 获取有符号净位移计数，类型为 `int32_t` |
| `Int_Encoder_GetCountsPerTurn()` | 每圈编码器计数，默认 4096 |
| `Int_Encoder_GetTurns()` | 获取净转动圈数 |
| `Int_Encoder_GetDistance_mm()` | 按 8 mm/圈换算位移 |
| `Int_Encoder_SetResulution(value)` | 保留原拼写，停止后在主循环调用 |

默认分辨率寄存器 `0x3FF` 对应四倍频后 4096 计数/圈。
同值会跳过重复编程；通信失败或读回不一致返回 `HAL_ERROR`。
PB1 控制电平转换器 OE，不能给 MT6701 断电。
计数支持正反转和 16 位计数器回绕，停止后保留值。
TIM6 每 1 ms 采样，两次采样间净计数变化须小于 32768。

扩展运动自动联动已初始化的编码器；原电机方法仍需显式开启/停止编码器。
在 App 中新增以下函数可覆盖默认空回调：

```c
void Int_Encoder_CallBack(int32_t Encoder_CNT)
{
    // 每 1 ms 自动调用。使用 Encoder_CNT 判断位置。
    // 停扩展运动调用 Int_MotorExt_Stop()；停原运动调用 Int_Motor_Stop()。
}
```

中断回调里不要打印或延时。`main()` 的主循环保留串口打印代码：
`step = encoder_cnt × 1600 / 每圈编码器计数`。
它是反馈换算的等效电机步数，不是定时器已输出的脉冲计数。
默认 `encoder_cnt:4096` 对应 `step:1600`、位移 8 mm。
UART5 设置为 115200、8N1。若编码器初始化失败，计数保持为 0。
默认主循环打印扩展控制器的速度，停止时为 0。

## 引脚

| 引脚 | 功能 |
| --- | --- |
| PA0 | TIM5_CH1，驱动器脉冲 |
| PA4 | 驱动方向 |
| PB2 | 电机使能 |
| PB12 | 原滑台零点，下降沿停止 |
| PA8 | 编码器 A / 软件 I²C SDA |
| PA9 | 编码器 B / 软件 I²C SCL |
| PA10 | 编码器 Z / I²C 模式 CSN，不作为滑台零点 |
| PB1 | 编码器电平转换器 OE |
| PC9 | MT6701 MODE |
| PC12 / PD2 | UART5 TX / RX |

编码器方向符号取决于 A/B 接线。新增功能尚未在实物验证。
