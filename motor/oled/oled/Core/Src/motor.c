#include "motor.h"

extern TIM_HandleTypeDef htim1;

#define AIN1_PORT   GPIOB
#define AIN1_PIN    GPIO_PIN_12
#define AIN2_PORT   GPIOB
#define AIN2_PIN    GPIO_PIN_13

void Motor_Init(void)
{
    /* default: forward, duty = 0 */
    HAL_GPIO_WritePin(AIN1_PORT, AIN1_PIN, GPIO_PIN_SET);
    HAL_GPIO_WritePin(AIN2_PORT, AIN2_PIN, GPIO_PIN_RESET);
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0);
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
}

void Motor_SetDuty(int16_t duty)
{
    uint16_t mag;

    if (duty >= 0) {
        HAL_GPIO_WritePin(AIN1_PORT, AIN1_PIN, GPIO_PIN_SET);    /* fwd  */
        HAL_GPIO_WritePin(AIN2_PORT, AIN2_PIN, GPIO_PIN_RESET);
        mag = (uint16_t)duty;
    } else {
        HAL_GPIO_WritePin(AIN1_PORT, AIN1_PIN, GPIO_PIN_RESET);  /* rev  */
        HAL_GPIO_WritePin(AIN2_PORT, AIN2_PIN, GPIO_PIN_SET);
        mag = (uint16_t)(-duty);
    }

    if (mag > MOTOR_ARR_MAX) mag = MOTOR_ARR_MAX;
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, mag);
}

void Motor_Brake(void)
{
    HAL_GPIO_WritePin(AIN1_PORT, AIN1_PIN, GPIO_PIN_SET);
    HAL_GPIO_WritePin(AIN2_PORT, AIN2_PIN, GPIO_PIN_SET);
}

void Motor_Coast(void)
{
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0);
    HAL_GPIO_WritePin(AIN1_PORT, AIN1_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(AIN2_PORT, AIN2_PIN, GPIO_PIN_RESET);
}
