#include "encoder.h"
#include "tim.h"

/* 左轮编码器测速极性，保持 1 表示当前计数方向不翻转，改为 -1 可整体反向。 */
#define ENCODER_LEFT_SPEED_SIGN    1
/* 右轮编码器测速极性，保持 1 表示当前计数方向不翻转，改为 -1 可整体反向。 */
#define ENCODER_RIGHT_SPEED_SIGN   1

static int16_t g_left_last_count;
static int16_t g_right_last_count;
static Encoder_SpeedTypeDef g_encoder_speed;

void Encoder_Init(void)
{
  HAL_TIM_Encoder_Start(&htim2, TIM_CHANNEL_ALL);
  HAL_TIM_Encoder_Start(&htim4, TIM_CHANNEL_ALL);
  Encoder_ResetAll();
}

int16_t Encoder_GetLeftCount(void)
{
  return (int16_t)__HAL_TIM_GET_COUNTER(&htim2);
}

int16_t Encoder_GetRightCount(void)
{
  return (int16_t)__HAL_TIM_GET_COUNTER(&htim4);
}

void Encoder_ResetLeft(void)
{
  __HAL_TIM_SET_COUNTER(&htim2, 0);
  g_left_last_count = 0;
}

void Encoder_ResetRight(void)
{
  __HAL_TIM_SET_COUNTER(&htim4, 0);
  g_right_last_count = 0;
}

void Encoder_ResetAll(void)
{
  Encoder_ResetLeft();
  Encoder_ResetRight();
  g_encoder_speed.left_speed_counts = 0;
  g_encoder_speed.right_speed_counts = 0;
}

Encoder_SampleTypeDef Encoder_Sample(void)
{
  Encoder_SampleTypeDef sample;
  int16_t left_now;
  int16_t right_now;

  left_now = Encoder_GetLeftCount();
  right_now = Encoder_GetRightCount();

  sample.left_delta = (int16_t)(left_now - g_left_last_count);
  sample.right_delta = (int16_t)(right_now - g_right_last_count);
  sample.left_raw = (uint16_t)left_now;
  sample.right_raw = (uint16_t)right_now;

  g_left_last_count = left_now;
  g_right_last_count = right_now;

  return sample;
}

Encoder_SpeedTypeDef Encoder_GetSpeed(void)
{
  return g_encoder_speed;
}

void Encoder_Update_10ms(void)
{
  Encoder_SampleTypeDef sample;

  sample = Encoder_Sample();
  g_encoder_speed.left_speed_counts = (int16_t)(sample.left_delta * ENCODER_LEFT_SPEED_SIGN);
  g_encoder_speed.right_speed_counts = (int16_t)(sample.right_delta * ENCODER_RIGHT_SPEED_SIGN);
}
