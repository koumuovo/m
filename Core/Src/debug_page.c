#include "debug_page.h"
#include "encoder.h"
#include "gray_sensor.h"
#include "motor.h"
#include "oled.h"

static float g_debug_yaw_deg;

static void DebugPage_FormatBinary(uint8_t value, char *buffer);
static int16_t DebugPage_ComputeLineError(uint8_t gray_bits);
static void DebugPage_FormatSigned(int16_t value, char *buffer);
static void DebugPage_FormatUnsigned5(uint16_t value, char *buffer);
static void DebugPage_FormatYaw(float yaw_deg, char *buffer);

void DebugPage_Init(void)
{
  OLED_Init();
  OLED_Clear();
  OLED_ShowString(0U, 0U, "GRAY:");
  OLED_ShowString(1U, 0U, "L:");
  OLED_ShowString(2U, 0U, "YAW:");
  OLED_ShowString(3U, 0U, "PL:");
  OLED_Refresh();
}

void DebugPage_SetYaw(float yaw_deg)
{
  g_debug_yaw_deg = yaw_deg;
}

void DebugPage_Update_100ms(void)
{
  char line_buffer[17];
  char left_buffer[6];
  char right_buffer[6];
  char yaw_buffer[7];
  char error_buffer[6];
  char pwm_buffer[6];
  uint8_t gray_bits;
  int16_t line_error;
  Motor_OutputTypeDef motor_output;
  uint16_t left_count;
  uint16_t right_count;

  gray_bits = GraySensor_ReadInverted();
  line_error = DebugPage_ComputeLineError(gray_bits);
  motor_output = Motor_GetOutput();
  left_count = (uint16_t)Encoder_GetLeftCount();
  right_count = (uint16_t)Encoder_GetRightCount();

  OLED_Clear();
  OLED_ShowString(0U, 0U, "GRAY:");
  DebugPage_FormatBinary(gray_bits, line_buffer);
  OLED_ShowString(0U, 6U, line_buffer);

  OLED_ShowString(1U, 0U, "L:");
  DebugPage_FormatUnsigned5(left_count, left_buffer);
  OLED_ShowString(1U, 2U, left_buffer);
  OLED_ShowString(1U, 8U, "R:");
  DebugPage_FormatUnsigned5(right_count, right_buffer);
  OLED_ShowString(1U, 10U, right_buffer);

  OLED_ShowString(2U, 0U, "YAW:");
  DebugPage_FormatYaw(g_debug_yaw_deg, yaw_buffer);
  OLED_ShowString(2U, 4U, yaw_buffer);
  OLED_ShowString(2U, 11U, "E:");
  DebugPage_FormatSigned(line_error, error_buffer);
  OLED_ShowString(2U, 13U, error_buffer);

  OLED_ShowString(3U, 0U, "PL:");
  DebugPage_FormatSigned(motor_output.left_pwm, pwm_buffer);
  OLED_ShowString(3U, 3U, pwm_buffer);
  OLED_ShowString(3U, 9U, "PR:");
  DebugPage_FormatSigned(motor_output.right_pwm, pwm_buffer);
  OLED_ShowString(3U, 12U, pwm_buffer);
  OLED_Refresh();
}

static void DebugPage_FormatBinary(uint8_t value, char *buffer)
{
  uint8_t index;

  for (index = 0U; index < 8U; index++)
  {
    if ((value & (uint8_t)(0x80U >> index)) != 0U)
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

static int16_t DebugPage_ComputeLineError(uint8_t gray_bits)
{
  int16_t weight_sum;
  int16_t hit_count;
  uint8_t index;
  static const int8_t weights[8] = {-7, -5, -3, -1, 1, 3, 5, 7};

  weight_sum = 0;
  hit_count = 0;
  for (index = 0U; index < 8U; index++)
  {
    if ((gray_bits & (uint8_t)(1U << index)) != 0U)
    {
      weight_sum = (int16_t)(weight_sum + weights[index]);
      hit_count++;
    }
  }

  if (hit_count == 0)
  {
    return 0;
  }

  return (int16_t)(weight_sum / hit_count);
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

static void DebugPage_FormatUnsigned5(uint16_t value, char *buffer)
{
  buffer[0] = (char)('0' + (value / 10000U) % 10U);
  buffer[1] = (char)('0' + (value / 1000U) % 10U);
  buffer[2] = (char)('0' + (value / 100U) % 10U);
  buffer[3] = (char)('0' + (value / 10U) % 10U);
  buffer[4] = (char)('0' + value % 10U);
  buffer[5] = '\0';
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
