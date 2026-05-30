#include "mpu6050.h"
#include "soft_i2c.h"

#define MPU6050_ADDR0_WRITE       0xD0U
#define MPU6050_ADDR1_WRITE       0xD2U
#define MPU6050_REG_WHO_AM_I      0x75U
#define MPU6050_REG_PWR_MGMT_1    0x6BU
#define MPU6050_REG_SMPLRT_DIV    0x19U
#define MPU6050_REG_CONFIG        0x1AU
#define MPU6050_REG_GYRO_CONFIG   0x1BU
#define MPU6050_REG_ACCEL_CONFIG  0x1CU
#define MPU6050_REG_ACCEL_XOUT_H  0x3BU
#define MPU6050_WHO_AM_I_VALUE    0x68U
#define MPU6050_GYRO_SCALE_250DPS 131.0f
#define MPU6050_DT_SECONDS        0.01f
#define MPU6050_YAW_AXIS_GX       0U
#define MPU6050_YAW_AXIS_GY       1U
#define MPU6050_YAW_AXIS_GZ       2U
#define MPU6050_YAW_AXIS_SELECT   MPU6050_YAW_AXIS_GZ

static MPU6050_DataTypeDef g_mpu6050_data;
static uint8_t g_mpu6050_is_online;
static uint8_t g_mpu6050_who_am_i;
static uint8_t g_mpu6050_dev_addr_write;

static uint8_t MPU6050_WriteRegister(uint8_t reg_addr, uint8_t data);
static uint8_t MPU6050_ReadRegister(uint8_t reg_addr, uint8_t *data);
static uint8_t MPU6050_ReadMulti(uint8_t start_reg, uint8_t *buffer, uint8_t length);
static int16_t MPU6050_CombineBytes(uint8_t high_byte, uint8_t low_byte);
static uint8_t MPU6050_ProbeAddress(uint8_t dev_addr_write, uint8_t *who_am_i);

void MPU6050_Init(void)
{
  uint8_t who_am_i;

  g_mpu6050_is_online = 0U;
  g_mpu6050_who_am_i = 0U;
  g_mpu6050_dev_addr_write = MPU6050_ADDR0_WRITE;
  g_mpu6050_data.yaw_deg = 0.0f;

  if (MPU6050_ProbeAddress(MPU6050_ADDR0_WRITE, &who_am_i) == 0U)
  {
    g_mpu6050_dev_addr_write = MPU6050_ADDR0_WRITE;
  }
  else if (MPU6050_ProbeAddress(MPU6050_ADDR1_WRITE, &who_am_i) == 0U)
  {
    g_mpu6050_dev_addr_write = MPU6050_ADDR1_WRITE;
  }
  else
  {
    return;
  }

  g_mpu6050_who_am_i = who_am_i;
  if (who_am_i != MPU6050_WHO_AM_I_VALUE)
  {
    return;
  }

  if (MPU6050_WriteRegister(MPU6050_REG_PWR_MGMT_1, 0x00U) != 0U)
  {
    return;
  }

  if (MPU6050_WriteRegister(MPU6050_REG_SMPLRT_DIV, 0x07U) != 0U)
  {
    return;
  }

  if (MPU6050_WriteRegister(MPU6050_REG_CONFIG, 0x06U) != 0U)
  {
    return;
  }

  if (MPU6050_WriteRegister(MPU6050_REG_GYRO_CONFIG, 0x00U) != 0U)
  {
    return;
  }

  if (MPU6050_WriteRegister(MPU6050_REG_ACCEL_CONFIG, 0x00U) != 0U)
  {
    return;
  }

  HAL_Delay(10U);
  g_mpu6050_is_online = 1U;
}

void MPU6050_Update_10ms(void)
{
  uint8_t buffer[14];
  float yaw_rate_dps;

  if (g_mpu6050_is_online == 0U)
  {
    return;
  }

  if (MPU6050_ReadMulti(MPU6050_REG_ACCEL_XOUT_H, buffer, 14U) != 0U)
  {
    g_mpu6050_is_online = 0U;
    return;
  }

  g_mpu6050_data.accel_x = MPU6050_CombineBytes(buffer[0], buffer[1]);
  g_mpu6050_data.accel_y = MPU6050_CombineBytes(buffer[2], buffer[3]);
  g_mpu6050_data.accel_z = MPU6050_CombineBytes(buffer[4], buffer[5]);
  g_mpu6050_data.gyro_x = MPU6050_CombineBytes(buffer[8], buffer[9]);
  g_mpu6050_data.gyro_y = MPU6050_CombineBytes(buffer[10], buffer[11]);
  g_mpu6050_data.gyro_z = MPU6050_CombineBytes(buffer[12], buffer[13]);

#if (MPU6050_YAW_AXIS_SELECT == MPU6050_YAW_AXIS_GX)
  yaw_rate_dps = ((float)g_mpu6050_data.gyro_x) / MPU6050_GYRO_SCALE_250DPS;
#elif (MPU6050_YAW_AXIS_SELECT == MPU6050_YAW_AXIS_GY)
  yaw_rate_dps = ((float)g_mpu6050_data.gyro_y) / MPU6050_GYRO_SCALE_250DPS;
#else
  yaw_rate_dps = ((float)g_mpu6050_data.gyro_z) / MPU6050_GYRO_SCALE_250DPS;
#endif

  g_mpu6050_data.yaw_deg += yaw_rate_dps * MPU6050_DT_SECONDS;
}

uint8_t MPU6050_IsOnline(void)
{
  return g_mpu6050_is_online;
}

uint8_t MPU6050_GetWhoAmI(void)
{
  return g_mpu6050_who_am_i;
}

uint8_t MPU6050_GetDeviceAddress7Bit(void)
{
  return (uint8_t)(g_mpu6050_dev_addr_write >> 1);
}

float MPU6050_GetYawDeg(void)
{
  return g_mpu6050_data.yaw_deg;
}

MPU6050_DataTypeDef MPU6050_GetData(void)
{
  return g_mpu6050_data;
}

static uint8_t MPU6050_WriteRegister(uint8_t reg_addr, uint8_t data)
{
  return SoftI2C_WriteRegister(SOFT_I2C_BUS_MPU, g_mpu6050_dev_addr_write, reg_addr, data);
}

static uint8_t MPU6050_ReadRegister(uint8_t reg_addr, uint8_t *data)
{
  return SoftI2C_ReadRegister(SOFT_I2C_BUS_MPU, g_mpu6050_dev_addr_write, reg_addr, data);
}

static uint8_t MPU6050_ReadMulti(uint8_t start_reg, uint8_t *buffer, uint8_t length)
{
  uint8_t index;

  if ((buffer == 0) || (length == 0U))
  {
    return 1U;
  }

  for (index = 0U; index < length; index++)
  {
    if (MPU6050_ReadRegister((uint8_t)(start_reg + index), &buffer[index]) != 0U)
    {
      return 1U;
    }
  }

  return 0U;
}

static int16_t MPU6050_CombineBytes(uint8_t high_byte, uint8_t low_byte)
{
  return (int16_t)(((uint16_t)high_byte << 8) | low_byte);
}

static uint8_t MPU6050_ProbeAddress(uint8_t dev_addr_write, uint8_t *who_am_i)
{
  if (who_am_i == 0)
  {
    return 1U;
  }

  return SoftI2C_ReadRegister(SOFT_I2C_BUS_MPU, dev_addr_write, MPU6050_REG_WHO_AM_I, who_am_i);
}
