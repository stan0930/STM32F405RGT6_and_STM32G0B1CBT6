#include "Int_Encoder.h"
#include "Dri_I2C.h"
#include "Com_DWT.h"

#define ENCODER_I2C_ADDR 0x06U
#define ENCODER_REG_L 0x31U
#define ENCODER_REG_H 0x30U
#define ENCODER_MM_PER_TURN 8.0

static volatile uint8_t encoder_ready;
static volatile uint8_t encoder_running;
static uint16_t previous_count;
static int32_t accumulated_count;
static uint32_t counts_per_turn = 4096U;

__weak void Int_Encoder_CallBack(int32_t Encoder_CNT)
{
    (void)Encoder_CNT;
}

static void Int_Encoder_EnterI2C(void)
{
    GPIO_InitTypeDef gpio = {0};

    // PB1 只控制电平转换芯片的 OE,不是编码器电源。
    HAL_GPIO_WritePin(ENCODER_EN_GPIO_Port, ENCODER_EN_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(ENCODER_MODE_GPIO_Port, ENCODER_MODE_Pin, GPIO_PIN_SET);
    gpio.Pin = ENCODER_Z_Pin;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLUP; // I2C 模式下 Z 复用为 CSN,保持高电平。
    HAL_GPIO_Init(ENCODER_Z_GPIO_Port, &gpio);
    __HAL_GPIO_EXTI_CLEAR_IT(ENCODER_Z_Pin);
    Dri_I2C_Init(); // PA8/PA9 从 TIM1 复用切换到开漏 I2C。
    HAL_Delay(100);
    HAL_GPIO_WritePin(ENCODER_EN_GPIO_Port, ENCODER_EN_Pin, GPIO_PIN_SET);
    HAL_Delay(600);
}

static void Int_Encoder_LeaveI2C(void)
{
    GPIO_InitTypeDef gpio = {0};

    HAL_GPIO_WritePin(ENCODER_EN_GPIO_Port, ENCODER_EN_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(ENCODER_MODE_GPIO_Port, ENCODER_MODE_Pin, GPIO_PIN_RESET);
    HAL_TIM_Encoder_MspInit(&htim1); // 恢复 PA8/PA9 的 TIM1_CH1/CH2 复用。
    gpio.Pin = ENCODER_Z_Pin;
    gpio.Mode = GPIO_MODE_IT_RISING;
    gpio.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(ENCODER_Z_GPIO_Port, &gpio);
    __HAL_GPIO_EXTI_CLEAR_IT(ENCODER_Z_Pin);
    HAL_GPIO_WritePin(ENCODER_EN_GPIO_Port, ENCODER_EN_Pin, GPIO_PIN_SET);
    HAL_Delay(1);
}

HAL_StatusTypeDef Int_Encoder_SetResulution(uint16_t resolution)
{
    uint8_t low = 0;
    uint8_t high = 0;
    HAL_StatusTypeDef result = HAL_ERROR;

    if (encoder_running)
    {
        return HAL_BUSY;
    }
    if (resolution > 0x03FFU || htim1.Instance != TIM1 || htim6.Instance != TIM6)
    {
        return HAL_ERROR;
    }

    encoder_ready = 0;
    Com_DWT_Init();
    Int_Encoder_EnterI2C();
    if (Dri_I2C_ReadReg(ENCODER_I2C_ADDR, ENCODER_REG_L, &low) != DRI_I2C_OK ||
        Dri_I2C_ReadReg(ENCODER_I2C_ADDR, ENCODER_REG_H, &high) != DRI_I2C_OK)
    {
        goto finish;
    }

    // 同值不重复编程,并保留高位寄存器里与分辨率无关的位。
    if ((((uint16_t)(high & 0x03U) << 8) | low) != resolution)
    {
        low = (uint8_t)(resolution & 0xFFU);
        high = (uint8_t)((high & 0xFCU) | ((resolution >> 8) & 0x03U));
        if (Dri_I2C_WriteReg(ENCODER_I2C_ADDR, ENCODER_REG_L, low) != DRI_I2C_OK ||
            Dri_I2C_WriteReg(ENCODER_I2C_ADDR, ENCODER_REG_H, high) != DRI_I2C_OK ||
            Dri_I2C_WriteReg(ENCODER_I2C_ADDR, 0x09U, 0xB3U) != DRI_I2C_OK ||
            Dri_I2C_WriteReg(ENCODER_I2C_ADDR, 0x0AU, 0x05U) != DRI_I2C_OK)
        {
            goto finish;
        }
        HAL_Delay(1000);
        if (Dri_I2C_ReadReg(ENCODER_I2C_ADDR, ENCODER_REG_L, &low) != DRI_I2C_OK ||
            Dri_I2C_ReadReg(ENCODER_I2C_ADDR, ENCODER_REG_H, &high) != DRI_I2C_OK ||
            ((((uint16_t)(high & 0x03U) << 8) | low) != resolution))
        {
            goto finish;
        }
    }

    counts_per_turn = ((uint32_t)resolution + 1U) * 4U;
    encoder_ready = 1;
    result = HAL_OK;

finish:
    // 无论通信成功或失败,都退出 I2C,释放与 TIM1 共用的引脚。
    Int_Encoder_LeaveI2C();
    return result;
}

HAL_StatusTypeDef Int_Encoder_Init(void)
{
    if (encoder_running)
    {
        return HAL_BUSY;
    }
    return Int_Encoder_SetResulution(ENCODER_DEFAULT_RESOLUTION);
}

HAL_StatusTypeDef Int_Encoder_Start(void)
{
    uint32_t primask;
    HAL_StatusTypeDef status;

    if (!encoder_ready)
    {
        return HAL_ERROR;
    }
    primask = __get_PRIMASK();
    __disable_irq();
    if (encoder_running)
    {
        __set_PRIMASK(primask);
        return HAL_OK;
    }
    previous_count = 0;
    accumulated_count = 0;
    __HAL_TIM_SET_COUNTER(&htim1, 0);
    __HAL_TIM_CLEAR_FLAG(&htim1, TIM_FLAG_UPDATE);
    __HAL_TIM_SET_COUNTER(&htim6, 0);
    __HAL_TIM_CLEAR_FLAG(&htim6, TIM_FLAG_UPDATE);
    status = HAL_TIM_Encoder_Start(&htim1, TIM_CHANNEL_ALL);
    if (status == HAL_OK)
    {
        encoder_running = 1;
        __HAL_TIM_ENABLE_IT(&htim1, TIM_IT_UPDATE);
        status = HAL_TIM_Base_Start_IT(&htim6);
        if (status != HAL_OK)
        {
            __HAL_TIM_DISABLE_IT(&htim1, TIM_IT_UPDATE);
            HAL_TIM_Encoder_Stop(&htim1, TIM_CHANNEL_ALL);
            encoder_running = 0;
        }
    }
    __set_PRIMASK(primask);
    return status;
}

int32_t Int_Encoder_GetNumber(void)
{
    uint32_t primask = __get_PRIMASK();
    uint16_t count;
    int32_t delta;
    int64_t total;
    int32_t result;

    __disable_irq();
    if (encoder_running)
    {
        count = (uint16_t)__HAL_TIM_GET_COUNTER(&htim1);
        delta = (int32_t)count - (int32_t)previous_count;
        if (delta > 32767)
        {
            delta -= 65536;
        }
        else if (delta < -32768)
        {
            delta += 65536;
        }
        // TIM6 每 1 ms 累加一次,正反向均可跨过 16 位计数器边界。
        // 两次采样之间的净计数变化必须小于 32768。
        total = (int64_t)accumulated_count + delta;
        if (total > INT32_MAX)
        {
            total = INT32_MAX;
        }
        else if (total < INT32_MIN)
        {
            total = INT32_MIN;
        }
        accumulated_count = (int32_t)total;
        previous_count = count;
    }
    result = accumulated_count;
    __set_PRIMASK(primask);
    return result;
}

void Int_Encoder_Stop(void)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    if (encoder_running)
    {
        HAL_TIM_Base_Stop_IT(&htim6);
        __HAL_TIM_DISABLE_IT(&htim1, TIM_IT_UPDATE);
        HAL_TIM_Encoder_Stop(&htim1, TIM_CHANNEL_ALL);
        (void)Int_Encoder_GetNumber();
        encoder_running = 0;
    }
    __set_PRIMASK(primask);
}

uint8_t Int_Encoder_IsReady(void)
{
    return encoder_ready;
}

uint32_t Int_Encoder_GetCountsPerTurn(void)
{
    return counts_per_turn;
}

double Int_Encoder_GetTurns(void)
{
    return Int_Encoder_GetNumber() / (double)counts_per_turn;
}

double Int_Encoder_GetDistance_mm(void)
{
    return Int_Encoder_GetTurns() * ENCODER_MM_PER_TURN;
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (!encoder_running)
    {
        return;
    }
    if (htim->Instance == TIM1)
    {
        (void)Int_Encoder_GetNumber();
    }
    else if (htim->Instance == TIM6)
    {
        Int_Encoder_CallBack(Int_Encoder_GetNumber());
    }
}
