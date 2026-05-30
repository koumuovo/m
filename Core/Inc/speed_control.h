#ifndef __SPEED_CONTROL_H__
#define __SPEED_CONTROL_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

typedef struct
{
  int16_t left_target_counts;
  int16_t right_target_counts;
  int16_t left_measured_counts;
  int16_t right_measured_counts;
  int16_t left_pwm_out;
  int16_t right_pwm_out;
} SpeedControl_StatusTypeDef;

void SpeedControl_Init(void);
void SpeedControl_SetTarget(int16_t left_target_counts, int16_t right_target_counts);
void SpeedControl_Stop(void);
void SpeedControl_Update_10ms(void);
SpeedControl_StatusTypeDef SpeedControl_GetStatus(void);

#ifdef __cplusplus
}
#endif

#endif
