#ifndef CMD_H
#define CMD_H

#include "main.h"

/*
 * Serial command interface (USART1, 115200-8-N-1).
 *
 * Commands (end with \n or \r\n):
 *   SET 2500    set target rpm (and start closed loop)
 *   STOP        stop motor (target kept, run flag cleared)
 *   START       resume closed loop
 *   P 0.80      set Kp
 *   I 0.05      set Ki
 *   D 0.20      set Kd
 *   ?           print status line
 */
void Cmd_Init(void);
void Cmd_Poll(void);            /* call from main while(1) loop */
void Cmd_SendString(const char *s);
void Cmd_SendInt(int32_t v);

#endif /* CMD_H */
