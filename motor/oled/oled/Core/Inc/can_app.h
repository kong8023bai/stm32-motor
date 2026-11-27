#ifndef CAN_APP_H
#define CAN_APP_H

#include "main.h"

void     CAN_App_Init(void);     /* 过滤器 + Start + 开收帧中断，main 里调一次 */
void     CAN_App_Poll(void);     /* 主循环轮询：失联保护 + 100ms 上报 0x201     */
uint8_t  CAN_App_IsOnline(void); /* 1 = 上位机在线（500ms 内有 0x101 命令）    */
uint16_t CAN_App_GetRxOk(void);  /* 收到的 0x101 命令帧数（调试显示用）         */
uint16_t CAN_App_GetTxOk(void);  /* 发出的 0x201 反馈帧数（调试显示用）         */

#endif
