#ifndef __ENCODER_H__
#define __ENCODER_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

typedef struct
{
  int16_t left_delta;
  int16_t right_delta;
  uint16_t left_raw;
  uint16_t right_raw;
} Encoder_SampleTypeDef;

typedef struct
{
  int16_t left_speed_counts;
  int16_t right_speed_counts;
} Encoder_SpeedTypeDef;

void Encoder_Init(void);
int16_t Encoder_GetLeftCount(void);
int16_t Encoder_GetRightCount(void);
void Encoder_ResetLeft(void);
void Encoder_ResetRight(void);
void Encoder_ResetAll(void);
Encoder_SampleTypeDef Encoder_Sample(void);
Encoder_SpeedTypeDef Encoder_GetSpeed(void);
void Encoder_Update_10ms(void);

#ifdef __cplusplus
}
#endif

#endif
