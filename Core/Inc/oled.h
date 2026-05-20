#ifndef __OLED_H__
#define __OLED_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

#define OLED_WIDTH 128U
#define OLED_HEIGHT 64U
#define OLED_PAGE_COUNT 8U
#define OLED_CHAR_WIDTH 8U
#define OLED_CHAR_HEIGHT 16U
#define OLED_LINE_COUNT 4U
#define OLED_COLUMN_COUNT 16U

void OLED_Init(void);
void OLED_Clear(void);
void OLED_Refresh(void);
void OLED_ShowTestPattern(void);
void OLED_ShowChar(uint8_t row, uint8_t col, char ch);
void OLED_ShowString(uint8_t row, uint8_t col, const char *str);

#ifdef __cplusplus
}
#endif

#endif
