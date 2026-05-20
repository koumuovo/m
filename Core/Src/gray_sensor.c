#include "gray_sensor.h"

void GraySensor_Init(void)
{
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_SET);
  HAL_Delay(1);
}

uint8_t GraySensor_ReadRaw(void)
{
  uint8_t data = 0;

  for (uint8_t index = 0; index < 8U; index++)
  {
    // 1. 拉低 CLK，告诉传感器准备输出数据
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_RESET);
    
    // 简单延时几微秒等待信号稳定即可（严禁使用 HAL_Delay）
    for(volatile int j = 0; j < 10; j++) {}

		// 2. 读取 DAT 数据并镜像翻转排列
    if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_11) == GPIO_PIN_SET)
    {
      data |= (1 << (7 - index)); // <--- 修改这一行
    }

    // 3. 拉高 CLK，产生上升沿让传感器内部移位
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_SET);
    
    // 4. 手册规定：CLK 的高电平一定要维持至少 5us
    for(volatile int j = 0; j < 50; j++) {}
  }

  // 5. 完整读完 8 位后，延时大于 1ms，让传感器内部帧“归零”，准备下一轮读取
  HAL_Delay(2); 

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
