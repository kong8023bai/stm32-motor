#include "cmd.h"
#include "motor.h"
#include "encoder.h"
#include "pid.h"
#include <string.h>
#include <stdlib.h>

extern UART_HandleTypeDef huart1;

#define RX_BUF_SIZE 128

static uint8_t  s_rx_byte;                       /* single-byte IT reception */
static volatile char s_line[RX_BUF_SIZE];        /* completed line for main loop */
static volatile uint8_t s_line_ready = 0;

void Cmd_Init(void)
{
    memset((void *)s_line, 0, sizeof(s_line));
    HAL_UART_Receive_IT(&huart1, &s_rx_byte, 1);
}

/* HAL RX-complete callback: push byte into line buffer, re-arm reception. */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1) {
        static uint8_t idx = 0;
        char c = (char)s_rx_byte;

        if (c == '\n' || c == '\r') {
            if (idx > 0) {                       /* end of a command line */
                s_line[idx] = '\0';
                s_line_ready = 1;
                idx = 0;
            }
        } else if (idx < RX_BUF_SIZE - 1U) {
            s_line[idx++] = c;
        }
        HAL_UART_Receive_IT(&huart1, &s_rx_byte, 1);
    }
}

void Cmd_SendString(const char *s)
{
    HAL_UART_Transmit(&huart1, (uint8_t *)s, (uint16_t)strlen(s), 50);
}

void Cmd_SendInt(int32_t v)
{
    char buf[12];
    /* simple int-to-string (no sprintf dependency) */
    uint8_t i = 0;
    uint32_t n = (v < 0) ? (uint32_t)(-v) : (uint32_t)v;
    if (n == 0) buf[i++] = '0';
    while (n) { buf[i++] = '0' + (n % 10); n /= 10; }
    if (v < 0) buf[i++] = '-';
    buf[i] = '\0';
    /* reverse */
    for (uint8_t a = 0, b = (uint8_t)(i - 1); a < b; a++, b--) {
        char t = buf[a]; buf[a] = buf[b]; buf[b] = t;
    }
    Cmd_SendString(buf);
}

/* parse "0.05" / ".05" / "2" style float without scanf (%f unreliable in microlib) */
static float parse_float(const char *s)
{
    float v = 0.0f, frac = 0.1f;
    int neg = 0;
    if (*s == '-') { neg = 1; s++; }
    while (*s >= '0' && *s <= '9') { v = v * 10.0f + (*s - '0'); s++; }
    if (*s == '.') {
        s++;
        while (*s >= '0' && *s <= '9') { v += (*s - '0') * frac; frac *= 0.1f; s++; }
    }
    return neg ? -v : v;
}

/* split "cmd args" - returns pointer after first space, or NULL */
static const char *split_token(char *line)
{
    char *sp = strchr(line, ' ');
    if (sp == NULL) return NULL;
    *sp = '\0';
    return sp + 1;
}

static void exec_line(char *line)
{
    if (strcmp(line, "STOP") == 0) {
        g_motor_run = 0;
        Cmd_SendString("OK STOP\r\n");
        return;
    }
    if (strcmp(line, "START") == 0) {
        g_motor_run = 1;
        Cmd_SendString("OK START\r\n");
        return;
    }
    if (strcmp(line, "?") == 0) {
        char kpb[16], kib[16];
        /* show tunings as 2-decimal ints to stay printf-light */
        int32_t kp100 = (int32_t)(g_pid.kp * 100.0f + 0.5f);
        int32_t ki100 = (int32_t)(g_pid.ki * 100.0f + 0.5f);
        int32_t kd100 = (int32_t)(g_pid.kd * 100.0f + 0.5f);
        (void)kpb; (void)kib;
        Cmd_SendString("T=");
        Cmd_SendInt(g_target_rpm);
        Cmd_SendString(" A=");
        Cmd_SendInt((int32_t)Encoder_GetRpm());
        Cmd_SendString(" RUN=");
        Cmd_SendInt(g_motor_run);
        Cmd_SendString(" P0.");
        Cmd_SendInt(kp100);
        Cmd_SendString(" I0.");
        Cmd_SendInt(ki100);
        Cmd_SendString(" D0.");
        Cmd_SendInt(kd100);
        Cmd_SendString("\r\n");
        return;
    }

    const char *args = split_token(line);        /* modifies line: "SET\0 2500" */

    if (strcmp(line, "SET") == 0 && args) {
        int32_t t = atoi(args);
        if (t < TARGET_MIN) t = TARGET_MIN;
        if (t > TARGET_MAX) t = TARGET_MAX;
        g_target_rpm = t;
        g_motor_run = 1;
        Cmd_SendString("OK SET ");
        Cmd_SendInt(t);
        Cmd_SendString("\r\n");
    } else if (strcmp(line, "P") == 0 && args) {
        g_pid.kp = parse_float(args);
        Cmd_SendString("OK P\r\n");
    } else if (strcmp(line, "I") == 0 && args) {
        g_pid.ki = parse_float(args);
        Cmd_SendString("OK I\r\n");
    } else if (strcmp(line, "D") == 0 && args) {
        g_pid.kd = parse_float(args);
        Cmd_SendString("OK D\r\n");
    } else {
        Cmd_SendString("ERR\r\n");
    }
}

void Cmd_Poll(void)
{
    if (s_line_ready) {
        char local[RX_BUF_SIZE];
        strcpy(local, (const char *)s_line);
        s_line_ready = 0;
        exec_line(local);
    }
}
