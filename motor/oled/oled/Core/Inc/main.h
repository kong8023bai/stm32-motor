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
#include "stm32f1xx_hal.h"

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

void HAL_TIM_MspPostInit(TIM_HandleTypeDef *htim);

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/

/* USER CODE BEGIN Private defines */

/* ---- Application shared globals (defined in main.c) ---- */
/* Target speed in rpm, written by knob / serial cmd, read by control loop */
extern volatile int32_t g_target_rpm;
/* 1 = closed-loop running, 0 = stopped (duty forced to 0) */
extern volatile uint8_t  g_motor_run;
/* PID parameter block, shared with cmd.c so serial can tune it */
extern struct PID_s g_pid;
/* Current PWM output (CCR counts 0..3599), shared with can_app.c feedback */
extern volatile int16_t g_cur_duty;
/* Filtered measured speed (rpm), sampled in the 10 ms control ISR */
int16_t Motor_GetCurRpm(void);

#define CTL_PERIOD_MS   10      /* control loop period = 10 ms (100 Hz)   */
#define TARGET_MIN      0       /* rpm range limits                        */
#define TARGET_MAX      6500

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
