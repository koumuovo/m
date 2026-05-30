#ifndef __BSP_MODULES_H__
#define __BSP_MODULES_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "encoder.h"
#include "gray_sensor.h"
#include "motor.h"
#include "mpu6050.h"
#include "soft_i2c.h"
#include "speed_control.h"
#include "vofa.h"

void BSP_Modules_Init(void);

#ifdef __cplusplus
}
#endif

#endif
