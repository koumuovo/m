#ifndef __SOFT_I2C_H__
#define __SOFT_I2C_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

typedef enum
{
  SOFT_I2C_BUS_MPU = 0,
  SOFT_I2C_BUS_OLED = 1
} SoftI2C_BusTypeDef;

void SoftI2C_Init(SoftI2C_BusTypeDef bus);
void SoftI2C_Start(SoftI2C_BusTypeDef bus);
void SoftI2C_Stop(SoftI2C_BusTypeDef bus);
uint8_t SoftI2C_WaitAck(SoftI2C_BusTypeDef bus);
void SoftI2C_Ack(SoftI2C_BusTypeDef bus);
void SoftI2C_NAck(SoftI2C_BusTypeDef bus);
void SoftI2C_SendByte(SoftI2C_BusTypeDef bus, uint8_t data);
uint8_t SoftI2C_ReadByte(SoftI2C_BusTypeDef bus, uint8_t ack);
uint8_t SoftI2C_WriteRegister(SoftI2C_BusTypeDef bus, uint8_t dev_addr, uint8_t reg_addr, uint8_t data);
uint8_t SoftI2C_ReadRegister(SoftI2C_BusTypeDef bus, uint8_t dev_addr, uint8_t reg_addr, uint8_t *data);

#ifdef __cplusplus
}
#endif

#endif
