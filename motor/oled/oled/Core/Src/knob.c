#include "knob.h"
#include "can_app.h"

extern TIM_HandleTypeDef htim2;

static uint16_t s_last_cnt = 0;
static int16_t  s_acc      = 0;               /* leftover counts < 1 detent */
static volatile uint32_t s_press_tick = 0;   /* HAL_GetTick() at last press */
static volatile uint8_t  s_press_new  = 0;   /* event flag set in EXTI cb   */

void Knob_Init(void)
{
    s_last_cnt = (uint16_t)TIM2->CNT;
    HAL_TIM_Encoder_Start(&htim2, TIM_CHANNEL_ALL);
}

/* EXTI callback - PB0 falling edge (button pressed, active low).
 * Raw debounce: ignore presses closer than 50 ms. */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == GPIO_PIN_0) {
        uint32_t now = HAL_GetTick();
        if (now - s_press_tick > 50U) {
            s_press_tick = now;
            s_press_new  = 1;
        }
    }
}

void Knob_Task(void)
{
    /* --- rotation: one detent = 4 counts --- */
    uint16_t cnt = (uint16_t)TIM2->CNT;
    int16_t  d   = (int16_t)(cnt - s_last_cnt);
    s_last_cnt = cnt;

    /* accumulate leftovers: a slow turn may deliver < 4 counts per 10 ms
     * window; without accumulation slow detents are never detected */
    s_acc += d;
    if (s_acc >= 4 || s_acc <= -4) {
        int16_t steps = s_acc / 4;
        s_acc -= steps * 4;
        int32_t t = g_target_rpm + (int32_t)steps * KNOB_STEP_RPM;
        if (t < TARGET_MIN) t = TARGET_MIN;
        if (t > TARGET_MAX) t = TARGET_MAX;
        g_target_rpm = t;
        /* knob asserts control: after a CAN timeout safety-stop, turning
         * the knob re-enables the motor (only when PC is offline) */
        if (!CAN_App_IsOnline()) g_motor_run = 1;
    }

    /* --- push button: short press toggles run/stop --- */
    if (s_press_new) {
        s_press_new = 0;
        /* simple long/short classification: >=400 ms = still-held long press,
         * handled when released later - here we treat every press as short */
        g_motor_run = (g_motor_run) ? 0U : 1U;
    }
}
