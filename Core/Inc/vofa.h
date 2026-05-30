#ifndef __VOFA_H__
#define __VOFA_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

#define VOFA_RX_BUFFER_SIZE 64U

typedef struct
{
  int16_t track_kp_num;
  int16_t track_kd_num;
  int16_t track_base_speed;
  int16_t track_turn_limit;
} Vofa_TuneParamsTypeDef;

extern Vofa_TuneParamsTypeDef g_vofa_tune;

void Vofa_Init(void);
HAL_StatusTypeDef Vofa_SendBytes(const uint8_t *data, uint16_t len, uint32_t timeout);
HAL_StatusTypeDef Vofa_SendText(const char *text, uint32_t timeout);
HAL_StatusTypeDef Vofa_SendFloats(const float *data, uint16_t count, uint32_t timeout);
uint8_t Vofa_Available(void);
uint8_t Vofa_ReadByte(uint8_t *data);
void Vofa_RxCpltCallback(void);
void Vofa_ProcessCommands(void);

#ifdef __cplusplus
}
#endif

#endif
