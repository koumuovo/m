#ifndef __MOTOR_H__
#define __MOTOR_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

typedef struct
{
  int16_t left_pwm;
  int16_t right_pwm;
} Motor_OutputTypeDef;

void Motor_Init(void);
void Motor_Stop(void);
void Motor_Enable(void);
void Motor_Disable(void);
uint8_t Motor_IsEnabled(void);
void Motor_SetLeftPwm(int16_t pwm);
void Motor_SetRightPwm(int16_t pwm);
void Motor_SetPwm(int16_t left_pwm, int16_t right_pwm);
Motor_OutputTypeDef Motor_GetOutput(void);

#ifdef __cplusplus
}
#endif

#endif
