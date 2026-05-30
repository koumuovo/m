#include "seekfree_assistant.h"
#include "usart.h"
#include <string.h>

/* v1.27 协议: 0xAA + (通道数|0x10) + 校验和 + 包长 + N×float */
#define SEEKFREE_SEND_HEAD         0xAAU
#define SEEKFREE_OSCILLOSCOPE_FLAG 0x10U
#define SEEKFREE_CH_COUNT          4U
#define SEEKFREE_PACKET_SIZE       (4U + SEEKFREE_CH_COUNT * 4U)  /* 20 bytes */

void Seekfree_SendOscilloscope(int16_t ch1, int16_t ch2, int16_t ch3, int16_t ch4,
                               int16_t ch5, int16_t ch6, int16_t ch7, int16_t ch8)
{
  uint8_t buf[SEEKFREE_PACKET_SIZE];
  float fval;
  uint8_t i;
  uint8_t check_sum;
  int16_t ch[SEEKFREE_CH_COUNT] = {ch1, ch2, ch3, ch4};

  (void)ch5; (void)ch6; (void)ch7; (void)ch8;

  buf[0] = SEEKFREE_SEND_HEAD;
  buf[1] = (uint8_t)(SEEKFREE_CH_COUNT | SEEKFREE_OSCILLOSCOPE_FLAG);
  buf[2] = 0U;
  buf[3] = SEEKFREE_PACKET_SIZE;

  for (i = 0U; i < SEEKFREE_CH_COUNT; i++)
  {
    fval = (float)ch[i];
    memcpy(&buf[4U + i * 4U], &fval, 4U);
  }

  check_sum = 0U;
  for (i = 0U; i < SEEKFREE_PACKET_SIZE; i++)
  {
    check_sum += buf[i];
  }
  buf[2] = check_sum;

  HAL_UART_Transmit(&huart2, buf, SEEKFREE_PACKET_SIZE, 20U);
}
