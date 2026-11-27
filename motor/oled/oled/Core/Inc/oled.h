#ifndef __OLED_H
#define __OLED_H

#include "main.h"

/* SSD1306 0.96? OLED (128x64, I2C ?? 0x78) */

void OLED_Init(void);
void OLED_Clear(void);
void OLED_ShowChar(uint8_t x, uint8_t page, char ch);
void OLED_ShowString(uint8_t x, uint8_t page, const char *str);
void OLED_ShowNum(uint8_t x, uint8_t page, int32_t num, uint8_t len);

#endif
