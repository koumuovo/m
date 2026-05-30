#include "debug_page.h"
#include "encoder.h"
#include "gray_sensor.h"
#include "motor.h"
#include "mpu6050.h"
#include "oled.h"
#include "speed_control.h"

static float g_debug_yaw_deg;
static uint8_t g_debug_key_level;
static uint8_t g_debug_motor_enabled;

static void DebugPage_FormatBinary(uint8_t value, char *buffer);
static void DebugPage_FormatSigned(int16_t value, char *buffer);
static void DebugPage_FormatHexByte(uint8_t value, char *buffer);
static void DebugPage_FormatYaw(float yaw_deg, char *buffer);

void DebugPage_Init(void)
{
  OLED_Init();
  OLED_Clear();
  OLED_ShowString(0U, 0U, "GRAY:");
  OLED_ShowString(1U, 0U, "L:");
  OLED_ShowString(2U, 0U, "YAW:");
  OLED_ShowString(3U, 0U, "K:");
  OLED_Refresh();
}

void DebugPage_SetYaw(float yaw_deg)
{
  g_debug_yaw_deg = yaw_deg;
}

void DebugPage_SetMotorKeyState(uint8_t key_level, uint8_t motor_enabled)
{
  g_debug_key_level = key_level;
  g_debug_motor_enabled = motor_enabled;
}

void DebugPage_Update_100ms(void)
{
  char line_buffer[17];
  char left_buffer[6];
  char right_buffer[6];
  char yaw_buffer[7];
  char who_buffer[3];
  uint8_t gray_bits;
  uint8_t who_am_i;
  Encoder_SpeedTypeDef encoder_speed;

  gray_bits = GraySensor_GetLatestInverted();
  encoder_speed = Encoder_GetSpeed();
  who_am_i = MPU6050_GetWhoAmI();

  OLED_Clear();
  OLED_ShowString(0U, 0U, "GRAY:");
  DebugPage_FormatBinary(gray_bits, line_buffer);
  OLED_ShowString(0U, 6U, line_buffer);

  OLED_ShowString(1U, 0U, "L:");
  DebugPage_FormatSigned(encoder_speed.left_speed_counts, left_buffer);
  OLED_ShowString(1U, 2U, left_buffer);
  OLED_ShowString(1U, 8U, "R:");
  DebugPage_FormatSigned(encoder_speed.right_speed_counts, right_buffer);
  OLED_ShowString(1U, 10U, right_buffer);

  OLED_ShowString(2U, 0U, "YAW:");
  DebugPage_FormatYaw(g_debug_yaw_deg, yaw_buffer);
  OLED_ShowString(2U, 4U, yaw_buffer);
  OLED_ShowString(2U, 11U, "I:");
  if (MPU6050_IsOnline() != 0U)
  {
    DebugPage_FormatHexByte(who_am_i, who_buffer);
    OLED_ShowString(2U, 13U, who_buffer);
  }
  else
  {
    OLED_ShowString(2U, 13U, "NO");
  }

  OLED_ShowString(3U, 0U, "K:");
  if (g_debug_key_level == 0U)
  {
    OLED_ShowString(3U, 2U, "0");
  }
  else
  {
    OLED_ShowString(3U, 2U, "1");
  }

  OLED_ShowString(3U, 4U, "M:");
  if (g_debug_motor_enabled == 0U)
  {
    OLED_ShowString(3U, 6U, "0");
  }
  else
  {
    OLED_ShowString(3U, 6U, "1");
  }
  OLED_Refresh();
}

static void DebugPage_FormatBinary(uint8_t value, char *buffer)
{
  uint8_t index;

  for (index = 0U; index < 8U; index++)
  {
    if ((value & (uint8_t)(0x01U << index)) != 0U)
    {
      buffer[index] = '1';
    }
    else
    {
      buffer[index] = '0';
    }
  }
  buffer[8] = '\0';
}

static void DebugPage_FormatSigned(int16_t value, char *buffer)
{
  uint16_t abs_value;

  if (value < 0)
  {
    buffer[0] = '-';
    abs_value = (uint16_t)(-value);
  }
  else
  {
    buffer[0] = '+';
    abs_value = (uint16_t)value;
  }

  buffer[1] = (char)('0' + (abs_value / 1000U) % 10U);
  buffer[2] = (char)('0' + (abs_value / 100U) % 10U);
  buffer[3] = (char)('0' + (abs_value / 10U) % 10U);
  buffer[4] = (char)('0' + abs_value % 10U);
  buffer[5] = '\0';
}

static void DebugPage_FormatHexByte(uint8_t value, char *buffer)
{
  static const char hex_table[16] = "0123456789ABCDEF";

  buffer[0] = hex_table[(value >> 4) & 0x0FU];
  buffer[1] = hex_table[value & 0x0FU];
  buffer[2] = '\0';
}

static void DebugPage_FormatYaw(float yaw_deg, char *buffer)
{
  int16_t scaled;
  uint16_t abs_value;

  scaled = (int16_t)(yaw_deg * 10.0f);
  if (scaled < 0)
  {
    buffer[0] = '-';
    abs_value = (uint16_t)(-scaled);
  }
  else
  {
    buffer[0] = '+';
    abs_value = (uint16_t)scaled;
  }

  buffer[1] = (char)('0' + (abs_value / 1000U) % 10U);
  buffer[2] = (char)('0' + (abs_value / 100U) % 10U);
  buffer[3] = (char)('0' + (abs_value / 10U) % 10U);
  buffer[4] = '.';
  buffer[5] = (char)('0' + abs_value % 10U);
  buffer[6] = '\0';
}
