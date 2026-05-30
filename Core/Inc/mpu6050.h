#ifndef __MPU6050_H__
#define __MPU6050_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

typedef struct
{
  int16_t accel_x;
  int16_t accel_y;
  int16_t accel_z;
  int16_t gyro_x;
  int16_t gyro_y;
  int16_t gyro_z;
  float yaw_deg;
} MPU6050_DataTypeDef;

void MPU6050_Init(void);
void MPU6050_Update_10ms(void);
uint8_t MPU6050_IsOnline(void);
uint8_t MPU6050_GetWhoAmI(void);
uint8_t MPU6050_GetDeviceAddress7Bit(void);
float MPU6050_GetYawDeg(void);
MPU6050_DataTypeDef MPU6050_GetData(void);

#ifdef __cplusplus
}
#endif

#endif
