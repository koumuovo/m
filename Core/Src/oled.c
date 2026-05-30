#include "oled.h"
#include "soft_i2c.h"

#define OLED_I2C_ADDR 0x78U

static uint8_t g_oled_gram[OLED_PAGE_COUNT][OLED_WIDTH];

static void OLED_WriteCommand(uint8_t cmd);
static void OLED_WriteData(uint8_t data);
static void OLED_SetCursor(uint8_t page, uint8_t column);
static void OLED_SetPixel(uint8_t x, uint8_t y, uint8_t on);
static const uint8_t *OLED_GetFontRows(char ch);

static const uint8_t g_font_blank[7] = {0x00,0x00,0x00,0x00,0x00,0x00,0x00};
static const uint8_t g_font_colon[7] = {0x00,0x0C,0x0C,0x00,0x0C,0x0C,0x00};
static const uint8_t g_font_dot[7]   = {0x00,0x00,0x00,0x00,0x00,0x0C,0x0C};
static const uint8_t g_font_plus[7]  = {0x00,0x08,0x08,0x3E,0x08,0x08,0x00};
static const uint8_t g_font_minus[7] = {0x00,0x00,0x00,0x3E,0x00,0x00,0x00};
static const uint8_t g_font_0[7] = {0x1C,0x22,0x26,0x2A,0x32,0x22,0x1C};
static const uint8_t g_font_1[7] = {0x08,0x18,0x08,0x08,0x08,0x08,0x1C};
static const uint8_t g_font_2[7] = {0x1C,0x22,0x02,0x04,0x08,0x10,0x3E};
static const uint8_t g_font_3[7] = {0x1C,0x22,0x02,0x0C,0x02,0x22,0x1C};
static const uint8_t g_font_4[7] = {0x04,0x0C,0x14,0x24,0x3E,0x04,0x04};
static const uint8_t g_font_5[7] = {0x3E,0x20,0x3C,0x02,0x02,0x22,0x1C};
static const uint8_t g_font_6[7] = {0x0C,0x10,0x20,0x3C,0x22,0x22,0x1C};
static const uint8_t g_font_7[7] = {0x3E,0x22,0x04,0x08,0x10,0x10,0x10};
static const uint8_t g_font_8[7] = {0x1C,0x22,0x22,0x1C,0x22,0x22,0x1C};
static const uint8_t g_font_9[7] = {0x1C,0x22,0x22,0x1E,0x02,0x04,0x18};
static const uint8_t g_font_A[7] = {0x1C,0x22,0x22,0x3E,0x22,0x22,0x22};
static const uint8_t g_font_E[7] = {0x3E,0x20,0x20,0x3C,0x20,0x20,0x3E};
static const uint8_t g_font_G[7] = {0x1C,0x22,0x20,0x2E,0x22,0x22,0x1C};
static const uint8_t g_font_L[7] = {0x20,0x20,0x20,0x20,0x20,0x20,0x3E};
static const uint8_t g_font_P[7] = {0x3C,0x22,0x22,0x3C,0x20,0x20,0x20};
static const uint8_t g_font_R[7] = {0x3C,0x22,0x22,0x3C,0x28,0x24,0x22};
static const uint8_t g_font_W[7] = {0x22,0x22,0x22,0x22,0x2A,0x36,0x22};
static const uint8_t g_font_Y[7] = {0x22,0x22,0x14,0x08,0x08,0x08,0x08};

void OLED_Init(void)
{
  HAL_Delay(100);
  OLED_WriteCommand(0xAEU);  /* Display OFF */
  OLED_WriteCommand(0xD5U);  /* Set Display Clock Divide Ratio */
  OLED_WriteCommand(0x80U);  /* Default ratio */
  OLED_WriteCommand(0xA8U);  /* Set Multiplex Ratio */
  OLED_WriteCommand(0x3FU);  /* 1/64 duty */
  OLED_WriteCommand(0xD3U);  /* Set Display Offset */
  OLED_WriteCommand(0x00U);  /* No offset */
  OLED_WriteCommand(0x40U);  /* Set Display Start Line */
  OLED_WriteCommand(0x8DU);  /* Charge Pump Setting */
  OLED_WriteCommand(0x14U);  /* Enable charge pump */
  OLED_WriteCommand(0x20U);  /* Set Memory Addressing Mode */
  OLED_WriteCommand(0x02U);  /* Page Addressing Mode */
  OLED_WriteCommand(0xA1U);  /* Segment Re-map (COL127=SEG0) */
  OLED_WriteCommand(0xC8U);  /* COM Output Scan Direction (remapped) */
  OLED_WriteCommand(0xDAU);  /* Set COM Pins Hardware Configuration */
  OLED_WriteCommand(0x12U);  /* Alternative COM pin configuration */
  OLED_WriteCommand(0x81U);  /* Set Contrast Control */
  OLED_WriteCommand(0x7FU);  /* Contrast default */
  OLED_WriteCommand(0xD9U);  /* Set Pre-charge Period */
  OLED_WriteCommand(0xF1U);  /* Phase1=1 DCLK, Phase2=15 DCLKs */
  OLED_WriteCommand(0xDBU);  /* Set VCOMH Deselect Level */
  OLED_WriteCommand(0x30U);  /* ~0.77 x VCC */
  OLED_WriteCommand(0xA4U);  /* Entire Display ON (follow RAM) */
  OLED_WriteCommand(0xA6U);  /* Normal Display (not inverted) */
  OLED_WriteCommand(0xAFU);  /* Display ON */
  OLED_Clear();
  OLED_Refresh();
}

void OLED_Clear(void)
{
  uint8_t page;
  uint8_t column;

  for (page = 0U; page < OLED_PAGE_COUNT; page++)
  {
    for (column = 0U; column < OLED_WIDTH; column++)
    {
      g_oled_gram[page][column] = 0x00U;
    }
  }
}

void OLED_Refresh(void)
{
  uint8_t page;
  uint8_t column;

  for (page = 0U; page < OLED_PAGE_COUNT; page++)
  {
    OLED_SetCursor(page, 0U);
    for (column = 0U; column < OLED_WIDTH; column++)
    {
      OLED_WriteData(g_oled_gram[page][column]);
    }
  }
}

void OLED_ShowTestPattern(void)
{
  uint8_t page;
  uint8_t column;

  for (page = 0U; page < OLED_PAGE_COUNT; page++)
  {
    for (column = 0U; column < OLED_WIDTH; column++)
    {
      if (page < 2U)
      {
        g_oled_gram[page][column] = 0xFFU;
      }
      else if (page < 4U)
      {
        if ((column & 0x01U) == 0U)
        {
          g_oled_gram[page][column] = 0xAAU;
        }
        else
        {
          g_oled_gram[page][column] = 0x55U;
        }
      }
      else if (page < 6U)
      {
        if (column < 64U)
        {
          g_oled_gram[page][column] = 0xFFU;
        }
        else
        {
          g_oled_gram[page][column] = 0x00U;
        }
      }
      else
      {
        if (((column / 8U) & 0x01U) == 0U)
        {
          g_oled_gram[page][column] = 0x18U;
        }
        else
        {
          g_oled_gram[page][column] = 0x00U;
        }
      }
    }
  }

  OLED_Refresh();
}

void OLED_ShowChar(uint8_t row, uint8_t col, char ch)
{
  uint8_t x_base;
  uint8_t y_base;
  uint8_t x;
  uint8_t y;
  const uint8_t *rows;

  if ((row >= OLED_LINE_COUNT) || (col >= OLED_COLUMN_COUNT))
  {
    return;
  }

  x_base = (uint8_t)(col * OLED_CHAR_WIDTH);
  y_base = (uint8_t)(row * OLED_CHAR_HEIGHT);
  rows = OLED_GetFontRows(ch);

  for (y = 0U; y < OLED_CHAR_HEIGHT; y++)
  {
    for (x = 0U; x < OLED_CHAR_WIDTH; x++)
    {
      OLED_SetPixel((uint8_t)(x_base + x), (uint8_t)(y_base + y), 0U);
    }
  }

  for (y = 0U; y < 7U; y++)
  {
    for (x = 0U; x < 5U; x++)
    {
      if ((rows[y] & (uint8_t)(1U << (5U - x))) != 0U)
      {
        OLED_SetPixel((uint8_t)(x_base + x + 1U), (uint8_t)(y_base + y * 2U + 1U), 1U);
        OLED_SetPixel((uint8_t)(x_base + x + 1U), (uint8_t)(y_base + y * 2U + 2U), 1U);
      }
    }
  }
}

void OLED_ShowString(uint8_t row, uint8_t col, const char *str)
{
  uint8_t cursor;

  if (str == 0)
  {
    return;
  }

  cursor = col;
  while ((*str != '\0') && (cursor < OLED_COLUMN_COUNT))
  {
    OLED_ShowChar(row, cursor, *str);
    cursor++;
    str++;
  }
}

static void OLED_WriteCommand(uint8_t cmd)
{
  SoftI2C_Start(SOFT_I2C_BUS_OLED);
  SoftI2C_SendByte(SOFT_I2C_BUS_OLED, OLED_I2C_ADDR);
  SoftI2C_WaitAck(SOFT_I2C_BUS_OLED);
  SoftI2C_SendByte(SOFT_I2C_BUS_OLED, 0x00U);
  SoftI2C_WaitAck(SOFT_I2C_BUS_OLED);
  SoftI2C_SendByte(SOFT_I2C_BUS_OLED, cmd);
  SoftI2C_WaitAck(SOFT_I2C_BUS_OLED);
  SoftI2C_Stop(SOFT_I2C_BUS_OLED);
}

static void OLED_WriteData(uint8_t data)
{
  SoftI2C_Start(SOFT_I2C_BUS_OLED);
  SoftI2C_SendByte(SOFT_I2C_BUS_OLED, OLED_I2C_ADDR);
  SoftI2C_WaitAck(SOFT_I2C_BUS_OLED);
  SoftI2C_SendByte(SOFT_I2C_BUS_OLED, 0x40U);
  SoftI2C_WaitAck(SOFT_I2C_BUS_OLED);
  SoftI2C_SendByte(SOFT_I2C_BUS_OLED, data);
  SoftI2C_WaitAck(SOFT_I2C_BUS_OLED);
  SoftI2C_Stop(SOFT_I2C_BUS_OLED);
}

static void OLED_SetCursor(uint8_t page, uint8_t column)
{
  OLED_WriteCommand((uint8_t)(0xB0U + page));
  OLED_WriteCommand((uint8_t)(((column & 0xF0U) >> 4U) | 0x10U));
  OLED_WriteCommand((uint8_t)(column & 0x0FU));
}

static void OLED_SetPixel(uint8_t x, uint8_t y, uint8_t on)
{
  uint8_t page;
  uint8_t mask;

  if ((x >= OLED_WIDTH) || (y >= OLED_HEIGHT))
  {
    return;
  }

  page = (uint8_t)(y >> 3U);
  mask = (uint8_t)(1U << (y & 0x07U));

  if (on != 0U)
  {
    g_oled_gram[page][x] |= mask;
  }
  else
  {
    g_oled_gram[page][x] &= (uint8_t)(~mask);
  }
}

static const uint8_t *OLED_GetFontRows(char ch)
{
  switch (ch)
  {
    case '0': return g_font_0;
    case '1': return g_font_1;
    case '2': return g_font_2;
    case '3': return g_font_3;
    case '4': return g_font_4;
    case '5': return g_font_5;
    case '6': return g_font_6;
    case '7': return g_font_7;
    case '8': return g_font_8;
    case '9': return g_font_9;
    case 'A': return g_font_A;
    case 'E': return g_font_E;
    case 'G': return g_font_G;
    case 'L': return g_font_L;
    case 'P': return g_font_P;
    case 'R': return g_font_R;
    case 'W': return g_font_W;
    case 'Y': return g_font_Y;
    case ':': return g_font_colon;
    case '.': return g_font_dot;
    case '+': return g_font_plus;
    case '-': return g_font_minus;
    case ' ': return g_font_blank;
    default: return g_font_blank;
  }
}
