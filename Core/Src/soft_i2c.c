#include "soft_i2c.h"

typedef struct
{
  GPIO_TypeDef *scl_port;
  uint16_t scl_pin;
  GPIO_TypeDef *sda_port;
  uint16_t sda_pin;
} SoftI2C_PinMapTypeDef;

static const SoftI2C_PinMapTypeDef g_soft_i2c_map[2] =
{
  {GPIOB, GPIO_PIN_8, GPIOB, GPIO_PIN_9},
  {GPIOD, GPIO_PIN_0, GPIOD, GPIO_PIN_1}
};

static void SoftI2C_SetScl(SoftI2C_BusTypeDef bus, GPIO_PinState state);
static void SoftI2C_SetSda(SoftI2C_BusTypeDef bus, GPIO_PinState state);
static GPIO_PinState SoftI2C_GetSda(SoftI2C_BusTypeDef bus);
static void SoftI2C_SdaOut(SoftI2C_BusTypeDef bus);
static void SoftI2C_SdaIn(SoftI2C_BusTypeDef bus);
static void SoftI2C_Delay(void);

void SoftI2C_Init(SoftI2C_BusTypeDef bus)
{
  SoftI2C_SdaOut(bus);
  SoftI2C_SetScl(bus, GPIO_PIN_SET);
  SoftI2C_SetSda(bus, GPIO_PIN_SET);
}

void SoftI2C_Start(SoftI2C_BusTypeDef bus)
{
  SoftI2C_SdaOut(bus);
  SoftI2C_SetSda(bus, GPIO_PIN_SET);
  SoftI2C_SetScl(bus, GPIO_PIN_SET);
  SoftI2C_Delay();
  SoftI2C_SetSda(bus, GPIO_PIN_RESET);
  SoftI2C_Delay();
  SoftI2C_SetScl(bus, GPIO_PIN_RESET);
}

void SoftI2C_Stop(SoftI2C_BusTypeDef bus)
{
  SoftI2C_SdaOut(bus);
  SoftI2C_SetScl(bus, GPIO_PIN_RESET);
  SoftI2C_SetSda(bus, GPIO_PIN_RESET);
  SoftI2C_Delay();
  SoftI2C_SetScl(bus, GPIO_PIN_SET);
  SoftI2C_Delay();
  SoftI2C_SetSda(bus, GPIO_PIN_SET);
  SoftI2C_Delay();
}

uint8_t SoftI2C_WaitAck(SoftI2C_BusTypeDef bus)
{
  uint8_t retry;

  SoftI2C_SdaIn(bus);
  SoftI2C_Delay();
  SoftI2C_SetScl(bus, GPIO_PIN_SET);
  SoftI2C_Delay();

  retry = 0U;
  while (SoftI2C_GetSda(bus) == GPIO_PIN_SET)
  {
    retry++;
    if (retry > 50U)
    {
      SoftI2C_Stop(bus);
      return 1U;
    }
    SoftI2C_Delay();
  }

  SoftI2C_SetScl(bus, GPIO_PIN_RESET);
  SoftI2C_SdaOut(bus);
  return 0U;
}

void SoftI2C_Ack(SoftI2C_BusTypeDef bus)
{
  SoftI2C_SdaOut(bus);
  SoftI2C_SetScl(bus, GPIO_PIN_RESET);
  SoftI2C_SetSda(bus, GPIO_PIN_RESET);
  SoftI2C_Delay();
  SoftI2C_SetScl(bus, GPIO_PIN_SET);
  SoftI2C_Delay();
  SoftI2C_SetScl(bus, GPIO_PIN_RESET);
}

void SoftI2C_NAck(SoftI2C_BusTypeDef bus)
{
  SoftI2C_SdaOut(bus);
  SoftI2C_SetScl(bus, GPIO_PIN_RESET);
  SoftI2C_SetSda(bus, GPIO_PIN_SET);
  SoftI2C_Delay();
  SoftI2C_SetScl(bus, GPIO_PIN_SET);
  SoftI2C_Delay();
  SoftI2C_SetScl(bus, GPIO_PIN_RESET);
}

void SoftI2C_SendByte(SoftI2C_BusTypeDef bus, uint8_t data)
{
  uint8_t index;

  SoftI2C_SdaOut(bus);
  SoftI2C_SetScl(bus, GPIO_PIN_RESET);
  for (index = 0U; index < 8U; index++)
  {
    if ((data & 0x80U) != 0U)
    {
      SoftI2C_SetSda(bus, GPIO_PIN_SET);
    }
    else
    {
      SoftI2C_SetSda(bus, GPIO_PIN_RESET);
    }

    data <<= 1;
    SoftI2C_Delay();
    SoftI2C_SetScl(bus, GPIO_PIN_SET);
    SoftI2C_Delay();
    SoftI2C_SetScl(bus, GPIO_PIN_RESET);
  }
}

uint8_t SoftI2C_ReadByte(SoftI2C_BusTypeDef bus, uint8_t ack)
{
  uint8_t index;
  uint8_t receive;

  receive = 0U;
  SoftI2C_SdaIn(bus);
  for (index = 0U; index < 8U; index++)
  {
    receive <<= 1;
    SoftI2C_SetScl(bus, GPIO_PIN_RESET);
    SoftI2C_Delay();
    SoftI2C_SetScl(bus, GPIO_PIN_SET);
    SoftI2C_Delay();
    if (SoftI2C_GetSda(bus) == GPIO_PIN_SET)
    {
      receive |= 0x01U;
    }
  }
  SoftI2C_SetScl(bus, GPIO_PIN_RESET);

  if (ack != 0U)
  {
    SoftI2C_Ack(bus);
  }
  else
  {
    SoftI2C_NAck(bus);
  }

  return receive;
}

uint8_t SoftI2C_WriteRegister(SoftI2C_BusTypeDef bus, uint8_t dev_addr, uint8_t reg_addr, uint8_t data)
{
  SoftI2C_Start(bus);
  SoftI2C_SendByte(bus, dev_addr);
  if (SoftI2C_WaitAck(bus) != 0U)
  {
    return 1U;
  }

  SoftI2C_SendByte(bus, reg_addr);
  if (SoftI2C_WaitAck(bus) != 0U)
  {
    return 1U;
  }

  SoftI2C_SendByte(bus, data);
  if (SoftI2C_WaitAck(bus) != 0U)
  {
    return 1U;
  }

  SoftI2C_Stop(bus);
  return 0U;
}

uint8_t SoftI2C_ReadRegister(SoftI2C_BusTypeDef bus, uint8_t dev_addr, uint8_t reg_addr, uint8_t *data)
{
  if (data == 0)
  {
    return 1U;
  }

  SoftI2C_Start(bus);
  SoftI2C_SendByte(bus, dev_addr);
  if (SoftI2C_WaitAck(bus) != 0U)
  {
    return 1U;
  }

  SoftI2C_SendByte(bus, reg_addr);
  if (SoftI2C_WaitAck(bus) != 0U)
  {
    return 1U;
  }

  SoftI2C_Start(bus);
  SoftI2C_SendByte(bus, (uint8_t)(dev_addr | 0x01U));
  if (SoftI2C_WaitAck(bus) != 0U)
  {
    return 1U;
  }

  *data = SoftI2C_ReadByte(bus, 0U);
  SoftI2C_Stop(bus);
  return 0U;
}

static void SoftI2C_SetScl(SoftI2C_BusTypeDef bus, GPIO_PinState state)
{
  HAL_GPIO_WritePin(g_soft_i2c_map[bus].scl_port, g_soft_i2c_map[bus].scl_pin, state);
}

static void SoftI2C_SetSda(SoftI2C_BusTypeDef bus, GPIO_PinState state)
{
  HAL_GPIO_WritePin(g_soft_i2c_map[bus].sda_port, g_soft_i2c_map[bus].sda_pin, state);
}

static GPIO_PinState SoftI2C_GetSda(SoftI2C_BusTypeDef bus)
{
  return HAL_GPIO_ReadPin(g_soft_i2c_map[bus].sda_port, g_soft_i2c_map[bus].sda_pin);
}

static void SoftI2C_SdaOut(SoftI2C_BusTypeDef bus)
{
  GPIO_InitTypeDef GPIO_InitStruct;

  GPIO_InitStruct.Pin = g_soft_i2c_map[bus].sda_pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(g_soft_i2c_map[bus].sda_port, &GPIO_InitStruct);
}

static void SoftI2C_SdaIn(SoftI2C_BusTypeDef bus)
{
  GPIO_InitTypeDef GPIO_InitStruct;

  GPIO_InitStruct.Pin = g_soft_i2c_map[bus].sda_pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(g_soft_i2c_map[bus].sda_port, &GPIO_InitStruct);
}

static void SoftI2C_Delay(void)
{
  volatile uint8_t index;

  for (index = 0U; index < 25U; index++)
  {
  }
}
