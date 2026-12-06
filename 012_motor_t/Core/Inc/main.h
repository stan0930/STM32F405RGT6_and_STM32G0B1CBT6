/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define MOTOR_DIR_Pin GPIO_PIN_4
#define MOTOR_DIR_GPIO_Port GPIOA
#define ENCODER_EN_Pin GPIO_PIN_1
#define ENCODER_EN_GPIO_Port GPIOB
#define ENCODER_MODE_Pin GPIO_PIN_9
#define ENCODER_MODE_GPIO_Port GPIOC
#define ENCODER_Z_Pin GPIO_PIN_10
#define ENCODER_Z_GPIO_Port GPIOA
#define ENCODER_Z_EXTI_IRQn EXTI15_10_IRQn
#define MOTOR_EN_Pin GPIO_PIN_2
#define MOTOR_EN_GPIO_Port GPIOB
#define x_zero_Pin GPIO_PIN_12
#define x_zero_GPIO_Port GPIOB
#define x_zero_EXTI_IRQn EXTI15_10_IRQn

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
