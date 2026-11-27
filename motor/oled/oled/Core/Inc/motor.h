#ifndef MOTOR_H
#define MOTOR_H

#include "main.h"

/*
 * TB6612 A-channel driver.
 *   PWMA  <- PA8  (TIM1_CH1, 20 kHz, ARR = 3599)
 *   AIN1  <- PB12 (GPIO output, direction)
 *   AIN2  <- PB13 (GPIO output, direction)
 *   STBY  -> tied to 3.3 V permanently (driver always enabled)
 *
 * | AIN1 | AIN2 | PWMA      | motor        |
 * |  1   |  0   | PWM       | forward, speed = duty |
 * |  0   |  1   | PWM       | reverse, speed = duty |
 * |  1   |  1   | -         | brake (fast stop)     |
 * |  0   |  0   | -         | coast (free wheel)    |
 */

#define MOTOR_ARR_MAX   3599    /* 72MHz / 1 / 3600 = 20 kHz */

void Motor_Init(void);
/* duty: CCR counts, 0..3599 forward, -1..-3599 reverse.
 * Internally selects direction by sign. */
void Motor_SetDuty(int16_t duty);
void Motor_Brake(void);         /* AIN1 = AIN2 = 1            */
void Motor_Coast(void);         /* duty = 0, AIN1 = AIN2 = 0  */

#endif /* MOTOR_H */
