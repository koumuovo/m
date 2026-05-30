#include "speed_control.h"
#include "encoder.h"
#include "motor.h"

/* 速度环初期调试时的 PWM 输出限幅。 */
#define SPEED_CONTROL_PWM_LIMIT  1000
/* 低速阶段用于克服电机死区的前馈基准 PWM。 */
#define SPEED_CONTROL_FEEDFORWARD_PWM  110
/* 整数 PI 控制器的比例项分子。 */
#define SPEED_CONTROL_KP_NUM     4
#define SPEED_CONTROL_KP_DEN     1
/* 整数 PI 控制器的积分项分子。 */
#define SPEED_CONTROL_KI_NUM     1
/* 整数 PI 控制器的积分项分母。 */
#define SPEED_CONTROL_KI_DEN     80
/* 低速测试阶段的积分限幅，用于防止积分饱和。 */
#define SPEED_CONTROL_I_LIMIT    1000

typedef struct
{
  int16_t target_counts;
  int16_t measured_counts;
  int16_t filtered_counts;
  int16_t pwm_out;
  int32_t integral;
} SpeedControl_WheelTypeDef;

static SpeedControl_WheelTypeDef g_left_wheel;
static SpeedControl_WheelTypeDef g_right_wheel;

static int16_t SpeedControl_ClampPwm(int32_t pwm);
static int32_t SpeedControl_ClampIntegral(int32_t integral);
static int16_t SpeedControl_UpdateWheel(SpeedControl_WheelTypeDef *wheel);
static int16_t SpeedControl_GetFeedforwardPwm(int16_t target_counts);
static int16_t SpeedControl_ApplyDirectionLimit(int16_t target_counts, int16_t pwm_out);

void SpeedControl_Init(void)
{
  SpeedControl_Stop();
}

void SpeedControl_SetTarget(int16_t left_target_counts, int16_t right_target_counts)
{
  g_left_wheel.target_counts = left_target_counts;
  g_right_wheel.target_counts = right_target_counts;
}

void SpeedControl_Stop(void)
{
  g_left_wheel.target_counts = 0;
  g_left_wheel.measured_counts = 0;
  g_left_wheel.filtered_counts = 0;
  g_left_wheel.pwm_out = 0;
  g_left_wheel.integral = 0;

  g_right_wheel.target_counts = 0;
  g_right_wheel.measured_counts = 0;
  g_right_wheel.filtered_counts = 0;
  g_right_wheel.pwm_out = 0;
  g_right_wheel.integral = 0;

  Motor_Stop();
}

void SpeedControl_Update_10ms(void)
{
  Encoder_SpeedTypeDef encoder_speed;

  encoder_speed = Encoder_GetSpeed();

  g_left_wheel.measured_counts = encoder_speed.left_speed_counts;
  g_right_wheel.measured_counts = encoder_speed.right_speed_counts;
  g_left_wheel.filtered_counts = (int16_t)(((int32_t)g_left_wheel.filtered_counts * 3 + g_left_wheel.measured_counts) / 4);
  g_right_wheel.filtered_counts = (int16_t)(((int32_t)g_right_wheel.filtered_counts * 3 + g_right_wheel.measured_counts) / 4);

  if ((g_left_wheel.target_counts == 0) && (g_right_wheel.target_counts == 0))
  {
    g_left_wheel.integral = 0;
    g_right_wheel.integral = 0;
    g_left_wheel.pwm_out = 0;
    g_right_wheel.pwm_out = 0;
    Motor_Stop();
    return;
  }

  g_left_wheel.pwm_out = SpeedControl_UpdateWheel(&g_left_wheel);
  g_right_wheel.pwm_out = SpeedControl_UpdateWheel(&g_right_wheel);

  Motor_SetPwm(g_left_wheel.pwm_out, g_right_wheel.pwm_out);
}

SpeedControl_StatusTypeDef SpeedControl_GetStatus(void)
{
  SpeedControl_StatusTypeDef status;

  status.left_target_counts = g_left_wheel.target_counts;
  status.right_target_counts = g_right_wheel.target_counts;
  status.left_measured_counts = g_left_wheel.filtered_counts;
  status.right_measured_counts = g_right_wheel.filtered_counts;
  status.left_pwm_out = g_left_wheel.pwm_out;
  status.right_pwm_out = g_right_wheel.pwm_out;

  return status;
}

static int16_t SpeedControl_ClampPwm(int32_t pwm)
{
  if (pwm > SPEED_CONTROL_PWM_LIMIT)
  {
    return SPEED_CONTROL_PWM_LIMIT;
  }

  if (pwm < (-SPEED_CONTROL_PWM_LIMIT))
  {
    return (int16_t)(-SPEED_CONTROL_PWM_LIMIT);
  }

  return (int16_t)pwm;
}

static int32_t SpeedControl_ClampIntegral(int32_t integral)
{
  if (integral > SPEED_CONTROL_I_LIMIT)
  {
    return SPEED_CONTROL_I_LIMIT;
  }

  if (integral < (-SPEED_CONTROL_I_LIMIT))
  {
    return -SPEED_CONTROL_I_LIMIT;
  }

  return integral;
}

static int16_t SpeedControl_UpdateWheel(SpeedControl_WheelTypeDef *wheel)
{
  int16_t error;
  int16_t feedforward_pwm;
  int32_t proportional_out;
  int32_t integral_out;
  int32_t pwm_out;

  error = (int16_t)(wheel->target_counts - wheel->filtered_counts);
  wheel->integral += error;
  wheel->integral = SpeedControl_ClampIntegral(wheel->integral);
  feedforward_pwm = SpeedControl_GetFeedforwardPwm(wheel->target_counts);

  proportional_out = ((int32_t)error * SPEED_CONTROL_KP_NUM) / SPEED_CONTROL_KP_DEN;
  integral_out = (wheel->integral * SPEED_CONTROL_KI_NUM) / SPEED_CONTROL_KI_DEN;
  pwm_out = feedforward_pwm + proportional_out + integral_out;

  return SpeedControl_ApplyDirectionLimit(wheel->target_counts, SpeedControl_ClampPwm(pwm_out));
}

static int16_t SpeedControl_GetFeedforwardPwm(int16_t target_counts)
{
  if (target_counts > 0)
  {
    return SPEED_CONTROL_FEEDFORWARD_PWM;
  }

  if (target_counts < 0)
  {
    return (int16_t)(-SPEED_CONTROL_FEEDFORWARD_PWM);
  }

  return 0;
}

static int16_t SpeedControl_ApplyDirectionLimit(int16_t target_counts, int16_t pwm_out)
{
  if (target_counts > 0)
  {
    if (pwm_out < 0)
    {
      return 0;
    }
    return pwm_out;
  }

  if (target_counts < 0)
  {
    if (pwm_out > 0)
    {
      return 0;
    }
    return pwm_out;
  }

  return 0;
}
