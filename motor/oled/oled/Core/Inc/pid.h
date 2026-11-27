#ifndef PID_H
#define PID_H

#include <stdint.h>

/*
 * Incremental PID controller (as required by the spec).
 *
 *   du = Kp*(e[k]-e[k-1]) + Ki*e[k] + Kd*(e[k]-2*e[k-1]+e[k-2])
 *   u[k] = u[k-1] + du        (then clamped to [out_min, out_max])
 *
 * Unit convention in this project:
 *   target / actual : rpm   (error is in rpm)
 *   output u        : TIM1 CCR counts, 0 .. 3599  (= 0 .. 100% duty)
 */
typedef struct PID_s {
    float kp;
    float ki;
    float kd;

    float err;      /* e[k]   */
    float err1;     /* e[k-1] */
    float err2;     /* e[k-2] */

    float out;      /* accumulated output (= current CCR) */
    float out_min;  /* output clamp                       */
    float out_max;
} PID_t;

void  PID_Init(PID_t *pid, float kp, float ki, float kd,
               float out_min, float out_max);
void  PID_SetTunings(PID_t *pid, float kp, float ki, float kd);
void  PID_Reset(PID_t *pid);                 /* clear history & output    */
float PID_Calc(PID_t *pid, float target, float actual);

#endif /* PID_H */
