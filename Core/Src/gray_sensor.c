#include "gray_sensor.h"

/* 串行灰度时钟高电平至少保持 5us。 */
#define GRAY_SENSOR_CLK_HIGH_US     5U
/* 两帧之间至少间隔 1ms，用于触发内部归零同步。 */
#define GRAY_SENSOR_FRAME_RESET_MS  1U

/* 多次采样投票次数，奇数，超过半数为1才算触线。 */
#define GRAY_SENSOR_VOTE_COUNT      3U

static uint8_t g_gray_sensor_latest_raw;

static void GraySensor_DelayUs(uint16_t delay_us);

void GraySensor_Init(void)
{
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  DWT->CYCCNT = 0U;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

  g_gray_sensor_latest_raw = 0U;
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_RESET);
  HAL_Delay(GRAY_SENSOR_FRAME_RESET_MS);
}

uint8_t GraySensor_ReadRaw(void)
{
  uint8_t data;
  uint8_t index;

  data = 0U;
  for (index = 0U; index < 8U; index++)
  {
    /* 手册要求低电平读 DAT。 */
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_RESET);
    if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_11) == GPIO_PIN_SET)
    {
      data |= (uint8_t)(1U << index);
    }

    /* 手册要求高电平保持至少 5us。 */
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_SET);
    GraySensor_DelayUs(GRAY_SENSOR_CLK_HIGH_US);
  }

  /* 一帧结束后至少等待 1ms，让内部移位寄存器归零同步。 */
  HAL_Delay(GRAY_SENSOR_FRAME_RESET_MS);
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_RESET);
  return data;
}

uint8_t GraySensor_ReadInverted(void)
{
  return (uint8_t)(~GraySensor_ReadRaw());
}

uint8_t GraySensor_GetBit(uint8_t index)
{
  uint8_t value;

  if (index >= 8U)
  {
    return 0U;
  }

  value = GraySensor_ReadInverted();
  return (uint8_t)((value >> index) & 0x01U);
}

void GraySensor_Update(void)
{
  uint8_t vote_count[8] = {0U};
  uint8_t result;
  uint8_t sample;
  uint8_t i;
  uint8_t bit;

  for (i = 0U; i < GRAY_SENSOR_VOTE_COUNT; i++)
  {
    sample = GraySensor_ReadRaw();
    for (bit = 0U; bit < 8U; bit++)
    {
      if ((sample & (uint8_t)(1U << bit)) != 0U)
      {
        vote_count[bit]++;
      }
    }
  }

  result = 0U;
  for (bit = 0U; bit < 8U; bit++)
  {
    if (vote_count[bit] > (GRAY_SENSOR_VOTE_COUNT / 2U))
    {
      result |= (uint8_t)(1U << bit);
    }
  }

  g_gray_sensor_latest_raw = result;
}

uint8_t GraySensor_GetLatestRaw(void)
{
  return g_gray_sensor_latest_raw;
}

uint8_t GraySensor_GetLatestInverted(void)
{
  return (uint8_t)(~g_gray_sensor_latest_raw);
}

uint8_t GraySensor_GetLatestBit(uint8_t index)
{
  uint8_t value;

  if (index >= 8U)
  {
    return 0U;
  }

  value = GraySensor_GetLatestInverted();
  return (uint8_t)((value >> index) & 0x01U);
}

static void GraySensor_DelayUs(uint16_t delay_us)
{
  uint32_t start_cycle;
  uint32_t wait_cycles;

  start_cycle = DWT->CYCCNT;
  wait_cycles = ((uint32_t)delay_us * (SystemCoreClock / 1000000U));
  while ((DWT->CYCCNT - start_cycle) < wait_cycles)
  {
  }
}
