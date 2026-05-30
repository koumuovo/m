#ifndef __GRAY_SENSOR_H__
#define __GRAY_SENSOR_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

void GraySensor_Init(void);
uint8_t GraySensor_ReadRaw(void);
uint8_t GraySensor_ReadInverted(void);
uint8_t GraySensor_GetBit(uint8_t index);
void GraySensor_Update(void);
uint8_t GraySensor_GetLatestRaw(void);
uint8_t GraySensor_GetLatestInverted(void);
uint8_t GraySensor_GetLatestBit(uint8_t index);

#ifdef __cplusplus
}
#endif

#endif
