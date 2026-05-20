#include "bsp_modules.h"

void BSP_Modules_Init(void)
{
  Motor_Init();
  Encoder_Init();
  GraySensor_Init();
  SoftI2C_Init(SOFT_I2C_BUS_MPU);
  SoftI2C_Init(SOFT_I2C_BUS_OLED);
  Vofa_Init();
}
