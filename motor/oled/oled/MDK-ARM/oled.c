#include "oled.h"
#include "oled_font.h"


#define OLED_ADDR   0x78

extern I2C_HandleTypeDef hi2c1;

static void OLED_WriteCmd(uint8_t cmd)
{
    HAL_I2C_Mem_Write(&hi2c1, OLED_ADDR, 0x00, I2C_MEMADD_SIZE_8BIT, &cmd, 1, 10);
}

static void OLED_WriteDat(const uint8_t *dat, uint16_t size)
{
    HAL_I2C_Mem_Write(&hi2c1, OLED_ADDR, 0x40, I2C_MEMADD_SIZE_8BIT,
                      (uint8_t *)dat, size, 50);
}


static void OLED_SetCursor(uint8_t page, uint8_t x)
{
    OLED_WriteCmd(0xB0 | page);              /* ????? */
    OLED_WriteCmd(0x00 | (x & 0x0F));        /* ???? 4 ? */
    OLED_WriteCmd(0x10 | ((x >> 4) & 0x0F)); /* ???? 4 ? */
}

void OLED_Init(void)
{
    HAL_Delay(100);          /* ???? */
    OLED_WriteCmd(0xAE);     /* ???(?????????) */
    OLED_WriteCmd(0xD5); OLED_WriteCmd(0x80); /* ???? */
    OLED_WriteCmd(0xA8); OLED_WriteCmd(0x3F); /* ??? 64 ? */
    OLED_WriteCmd(0xD3); OLED_WriteCmd(0x00); /* ???? 0 */
    OLED_WriteCmd(0x40);     /* ??? 0 */
    OLED_WriteCmd(0x8D); OLED_WriteCmd(0x14); /* ?????(???? VCC) */
    OLED_WriteCmd(0x20); OLED_WriteCmd(0x02); /* ????? */
    OLED_WriteCmd(0xA1);     /* ????:???? */
    OLED_WriteCmd(0xC8);     /* COM ????:???? */
    OLED_WriteCmd(0xDA); OLED_WriteCmd(0x12); /* COM ???? */
    OLED_WriteCmd(0x81); OLED_WriteCmd(0xCF); /* ??? */
    OLED_WriteCmd(0xD9); OLED_WriteCmd(0xF1); /* ????? */
    OLED_WriteCmd(0xDB); OLED_WriteCmd(0x40); /* VCOMH ?? */
    OLED_WriteCmd(0xA4);     /* ???? RAM ?? */
    OLED_WriteCmd(0xA6);     /* ????(???) */
    OLED_WriteCmd(0xAF);     /* ??? */
}

void OLED_Clear(void)
{
    static uint8_t zeros[128] = {0};
    for (uint8_t page = 0; page < 8; page++) {
        OLED_SetCursor(page, 0);
        OLED_WriteDat(zeros, 128);
    }
}

void OLED_ShowChar(uint8_t x, uint8_t page, char ch)
{
    uint8_t idx = (uint8_t)ch - 32;          /* ????? 0x20 ?? */
    if (idx > 94) idx = 0;                   /* ???????? */
    if (x > 120) x = 120;

    OLED_SetCursor(page, x);
    OLED_WriteDat(&OLED_F8X16[idx][0], 8);   /* ?? */
    OLED_SetCursor(page + 1, x);
    OLED_WriteDat(&OLED_F8X16[idx][8], 8);   /* ?? */
}

void OLED_ShowString(uint8_t x, uint8_t page, const char *str)
{
    while (*str) {
        OLED_ShowChar(x, page, *str++);
        x += 8;
        if (x > 120) break;                  /* ???????? */
    }
}

void OLED_ShowNum(uint8_t x, uint8_t page, int32_t num, uint8_t len)
{
    char buf[12];
    uint8_t i = 0;
    uint32_t n = (num < 0) ? (uint32_t)(-num) : (uint32_t)num;

    /* ??????? */
    buf[len] = '\0';
    for (i = len; i > 0; i--) {
        buf[i - 1] = '0' + (n % 10);
        n /= 10;
    }
    /* ????? 0 ???? */
    for (i = 0; i < len - 1; i++) {
        if (buf[i] != '0') break;
        buf[i] = ' ';
    }
    if (num < 0 && i > 0) buf[i - 1] = '-';  /* ????????? */

    OLED_ShowString(x, page, buf);
}
