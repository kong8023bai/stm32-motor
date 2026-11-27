#ifndef KNOB_H
#define KNOB_H

#include "main.h"

/*
 * EC11 rotary knob module (A/B on TIM2 encoder mode = PA0/PA1,
 * push button on PB0 EXTI falling edge).
 *
 * One mechanical detent = 4 counts in 4x decoding.
 * Each detent changes target rpm by KNOB_STEP_RPM.
 * Short press (< 400 ms hold) toggles run/stop.
 */

#define KNOB_STEP_RPM   50

void Knob_Init(void);
void Knob_Task(void);       /* call every CTL_PERIOD_MS from TIM4 task */

#endif /* KNOB_H */
