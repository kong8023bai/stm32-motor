#include "pid.h"

void PID_Init(PID_t *pid, float kp, float ki, float kd,
              float out_min, float out_max)
{
    pid->kp = kp;
    pid->ki = ki;
    pid->kd = kd;
    pid->err = pid->err1 = pid->err2 = 0.0f;
    pid->out = 0.0f;
    pid->out_min = out_min;
    pid->out_max = out_max;
}

void PID_SetTunings(PID_t *pid, float kp, float ki, float kd)
{
    pid->kp = kp;
    pid->ki = ki;
    pid->kd = kd;
}

void PID_Reset(PID_t *pid)
{
    pid->err = pid->err1 = pid->err2 = 0.0f;
    pid->out = 0.0f;
}

float PID_Calc(PID_t *pid, float target, float actual)
{
    float e  = target - actual;
    float du = pid->kp * (e - pid->err1)
             + pid->ki * e
             + pid->kd * (e - 2.0f * pid->err1 + pid->err2);

    pid->out += du;

    /* output clamp: also acts as integral anti-windup for incremental form */
    if (pid->out > pid->out_max) pid->out = pid->out_max;
    if (pid->out < pid->out_min) pid->out = pid->out_min;

    pid->err2 = pid->err1;
    pid->err1 = e;

    return pid->out;
}
