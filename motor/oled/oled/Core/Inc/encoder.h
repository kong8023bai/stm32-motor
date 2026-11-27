#ifndef ENCODER_H
#define ENCODER_H

#include "main.h"

/*
 * Motor speed feedback: JGA25-370 on-shaft hall encoder on TIM3 (PA6/PA7),
 * quadrature 4x decoding in hardware.
 *
 * rpm conversion (M-method, 10 ms window):
 *   counts per motor-shaft revolution = ENCODER_PPR * 4
 *   rpm = deltaN / counts_per_rev * (60000 ms / CTL_PERIOD_MS)
 *
 * NOTE: ENCODER_PPR must match the real encoder of YOUR motor (most
 * JGA25-370 use an 11-PPR hall encoder, verify with the datasheet).
 * If you want to display/output-shaft speed, set GEAR_RATIO to the real
 * reduction ratio (e.g. 19 for 1:19). Keep 1.0 for motor-shaft rpm.
 */
#define ENCODER_PPR     11.0f
#define GEAR_RATIO      1.0f

/* counts in the last 10 ms window, refreshed once per control period.
 * g_enc_delta is what you want to watch / print / display. */
extern volatile int16_t  g_enc_delta;
extern volatile uint16_t g_enc_cnt;     /* raw TIM3->CNT snapshot        */

void    Encoder_Init(void);
void    Encoder_Update(void);       /* call exactly once per 10 ms (TIM4 ISR) */
int16_t Encoder_ReadDelta(void);    /* last window's delta, non-destructive   */
float   Encoder_GetRpmRaw(void);    /* unfiltered, this window                */
float   Encoder_GetRpm(void);       /* 5-window moving average                */

#endif /* ENCODER_H */
