#include "motor.h"
#include "tim.h"

#define MOTOR_PWM_MAX 999

static Motor_OutputTypeDef g_motor_output;

static uint16_t Motor_ClampPwm(int16_t pwm);
static void Motor_SetLeftDirection(int16_t pwm);
static void Motor_SetRightDirection(int16_t pwm);

void Motor_Init(void)
{
  HAL_GPIO_WritePin(MOTOR_STBY_PC9_GPIO_Port, MOTOR_STBY_PC9_Pin, GPIO_PIN_SET);
  HAL_GPIO_WritePin(MOTOR_STBY_PC4_GPIO_Port, MOTOR_STBY_PC4_Pin, GPIO_PIN_SET);
  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);
  Motor_Stop();
}

void Motor_Stop(void)
{
  Motor_SetPwm(0, 0);
}

void Motor_SetLeftPwm(int16_t pwm)
{
  Motor_SetLeftDirection(pwm);
  __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, Motor_ClampPwm(pwm));
  g_motor_output.left_pwm = pwm;
}

void Motor_SetRightPwm(int16_t pwm)
{
  Motor_SetRightDirection(pwm);
  __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, Motor_ClampPwm(pwm));
  g_motor_output.right_pwm = pwm;
}

void Motor_SetPwm(int16_t left_pwm, int16_t right_pwm)
{
  Motor_SetLeftPwm(left_pwm);
  Motor_SetRightPwm(right_pwm);
}

Motor_OutputTypeDef Motor_GetOutput(void)
{
  return g_motor_output;
}

static uint16_t Motor_ClampPwm(int16_t pwm)
{
  int16_t abs_pwm;

  abs_pwm = pwm;
  if (abs_pwm < 0)
  {
    abs_pwm = (int16_t)(-abs_pwm);
  }

  if (abs_pwm > MOTOR_PWM_MAX)
  {
    abs_pwm = MOTOR_PWM_MAX;
  }

  return (uint16_t)abs_pwm;
}

static void Motor_SetLeftDirection(int16_t pwm)
{
  if (pwm > 0)
  {
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_0, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_1, GPIO_PIN_RESET);
  }
  else if (pwm < 0)
  {
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_0, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_1, GPIO_PIN_SET);
  }
  else
  {
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_0, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_1, GPIO_PIN_RESET);
  }
}

static void Motor_SetRightDirection(int16_t pwm)
{
  if (pwm > 0)
  {
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_RESET);
  }
  else if (pwm < 0)
  {
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_SET);
  }
  else
  {
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, GPIO_PIN_RESET);
  }
}
