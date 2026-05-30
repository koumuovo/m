#include "vofa.h"
#include "usart.h"
#include <stdlib.h>
#include <string.h>

static uint8_t g_vofa_rx_byte;
static volatile uint8_t g_vofa_rx_buffer[VOFA_RX_BUFFER_SIZE];
static volatile uint8_t g_vofa_rx_write_index;
static volatile uint8_t g_vofa_rx_read_index;
static const uint8_t g_vofa_tail[4] = {0x00U, 0x00U, 0x80U, 0x7FU};

#define VOFA_CMD_BUFFER_SIZE 32U
static char g_vofa_cmd_buf[VOFA_CMD_BUFFER_SIZE];
static volatile uint8_t g_vofa_cmd_index;
static volatile uint8_t g_vofa_cmd_ready;

Vofa_TuneParamsTypeDef g_vofa_tune = {20, 10, 20, 12};

static void Vofa_StartReceiveIT(void);
static void Vofa_ParseCommand(const char *cmd);

void Vofa_Init(void)
{
  g_vofa_rx_write_index = 0U;
  g_vofa_rx_read_index = 0U;
  g_vofa_cmd_index = 0U;
  g_vofa_cmd_ready = 0U;
  g_vofa_cmd_buf[0] = '\0';
  Vofa_StartReceiveIT();
}

HAL_StatusTypeDef Vofa_SendBytes(const uint8_t *data, uint16_t len, uint32_t timeout)
{
  if ((data == 0) || (len == 0U))
  {
    return HAL_ERROR;
  }
  return HAL_UART_Transmit(&huart2, (uint8_t *)data, len, timeout);
}

HAL_StatusTypeDef Vofa_SendText(const char *text, uint32_t timeout)
{
  uint16_t len;
  if (text == 0) { return HAL_ERROR; }
  len = 0U;
  while (text[len] != '\0') { len++; }
  return Vofa_SendBytes((const uint8_t *)text, len, timeout);
}

HAL_StatusTypeDef Vofa_SendFloats(const float *data, uint16_t count, uint32_t timeout)
{
  HAL_StatusTypeDef status;
  if ((data == 0) || (count == 0U)) { return HAL_ERROR; }
  status = HAL_UART_Transmit(&huart2, (uint8_t *)data, (uint16_t)(count * sizeof(float)), timeout);
  if (status != HAL_OK) { return status; }
  return HAL_UART_Transmit(&huart2, (uint8_t *)g_vofa_tail, 4U, timeout);
}

uint8_t Vofa_Available(void)
{
  return (uint8_t)(g_vofa_rx_write_index != g_vofa_rx_read_index);
}

uint8_t Vofa_ReadByte(uint8_t *data)
{
  if ((data == 0) || (g_vofa_rx_write_index == g_vofa_rx_read_index)) { return 0U; }
  *data = g_vofa_rx_buffer[g_vofa_rx_read_index];
  g_vofa_rx_read_index = (uint8_t)((g_vofa_rx_read_index + 1U) % VOFA_RX_BUFFER_SIZE);
  return 1U;
}

void Vofa_RxCpltCallback(void)
{
  uint8_t next_index;

  next_index = (uint8_t)((g_vofa_rx_write_index + 1U) % VOFA_RX_BUFFER_SIZE);
  if (next_index != g_vofa_rx_read_index)
  {
    g_vofa_rx_buffer[g_vofa_rx_write_index] = g_vofa_rx_byte;
    g_vofa_rx_write_index = next_index;
  }

  if (g_vofa_rx_byte == '\n' || g_vofa_rx_byte == '\r')
  {
    if (g_vofa_cmd_index > 0U)
    {
      g_vofa_cmd_ready = 1U;
    }
  }
  else if (g_vofa_cmd_index < (VOFA_CMD_BUFFER_SIZE - 1U))
  {
    g_vofa_cmd_buf[g_vofa_cmd_index++] = (char)g_vofa_rx_byte;
    g_vofa_cmd_buf[g_vofa_cmd_index] = '\0';
  }

  Vofa_StartReceiveIT();
}

void Vofa_ProcessCommands(void)
{
  if (g_vofa_cmd_ready == 0U) { return; }

  Vofa_ParseCommand(g_vofa_cmd_buf);

  g_vofa_cmd_index = 0U;
  g_vofa_cmd_buf[0] = '\0';
  g_vofa_cmd_ready = 0U;
}

static void Vofa_StartReceiveIT(void)
{
  HAL_UART_Receive_IT(&huart2, &g_vofa_rx_byte, 1U);
}

static void Vofa_ParseCommand(const char *cmd)
{
  int32_t val;

  if (strncmp(cmd, "kp=", 3) == 0)
  {
    val = atoi(cmd + 3);
    if (val > 0 && val <= 500) { g_vofa_tune.track_kp_num = (int16_t)val; }
  }
  else if (strncmp(cmd, "kd=", 3) == 0)
  {
    val = atoi(cmd + 3);
    if (val >= 0 && val <= 500) { g_vofa_tune.track_kd_num = (int16_t)val; }
  }
  else if (strncmp(cmd, "bs=", 3) == 0)
  {
    val = atoi(cmd + 3);
    if (val > 0 && val <= 100) { g_vofa_tune.track_base_speed = (int16_t)val; }
  }
  else if (strncmp(cmd, "tl=", 3) == 0)
  {
    val = atoi(cmd + 3);
    if (val > 0 && val <= 50) { g_vofa_tune.track_turn_limit = (int16_t)val; }
  }
}
