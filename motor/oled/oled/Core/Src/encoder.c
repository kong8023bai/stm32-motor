#include "encoder.h"

extern TIM_HandleTypeDef htim3;

static uint16_t s_last_cnt = 0;
static float    s_win[5] = {0};
static uint8_t  s_win_idx = 0;
static float    s_rpm_raw = 0.0f;   /* this window, unfiltered  */
static float    s_rpm_f   = 0.0f;   /* 5-window moving average  */

/* Inspection copies: updated once per 10 ms in Encoder_Update().
 * Watch them in Keil, or show them on the OLED. */
volatile int16_t  g_enc_delta = 0;  /* counts in the last 10 ms window */
volatile uint16_t g_enc_cnt   = 0;  /* raw TIM3->CNT snapshot          */

void Encoder_Init(void)
{
    /* IC filters were left at 0 in CubeMX for TIM3 - set them here (value 10)
     * to reject hall-sensor glitches. Only touches filter bits of CCMR1. */
    uint32_t ccmr = TIM3->CCMR1;
    ccmr &= ~0xF0F0U;
    ccmr |=  (10U << 4) | (10U << 12);
    TIM3->CCMR1 = ccmr;

    s_last_cnt = (uint16_t)TIM3->CNT;
    HAL_TIM_Encoder_Start(&htim3, TIM_CHANNEL_ALL);
}

/* Call EXACTLY ONCE per control period (10 ms), from the TIM4 ISR.
 * Being the only place that consumes TIM3->CNT keeps the delta from
 * being split or lost between two readers. */
void Encoder_Update(void)
{
    uint16_t cnt = (uint16_t)TIM3->CNT;
    int16_t  d   = (int16_t)(cnt - s_last_cnt);  /* 16-bit wrap-safe */

    s_last_cnt  = cnt;
    g_enc_cnt   = cnt;
    g_enc_delta = d;                              /* <- the 10 ms count */

    /* delta per CTL_PERIOD_MS -> motor-shaft rpm (M method) */
    s_rpm_raw = (float)d * (60000.0f / (float)CTL_PERIOD_MS)
                        / (ENCODER_PPR * 4.0f * GEAR_RATIO);

    s_win[s_win_idx] = s_rpm_raw;
    s_win_idx = (s_win_idx + 1U) % 5U;

    float sum = 0.0f;
    for (uint8_t i = 0; i < 5U; i++) sum += s_win[i];
    s_rpm_f = sum / 5.0f;
}

/* Non-destructive: returns the delta of the last completed 10 ms window.
 * (Old version read TIM3->CNT itself and would steal counts from the ISR.) */
int16_t Encoder_ReadDelta(void)
{
    return g_enc_delta;
}

float Encoder_GetRpmRaw(void) { return s_rpm_raw; }
float Encoder_GetRpm(void)    { return s_rpm_f;   }
