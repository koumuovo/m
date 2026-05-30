#ifndef __DEBUG_PAGE_H__
#define __DEBUG_PAGE_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

void DebugPage_Init(void);
void DebugPage_SetYaw(float yaw_deg);
void DebugPage_SetMotorKeyState(uint8_t key_level, uint8_t motor_enabled);
void DebugPage_Update_100ms(void);

#ifdef __cplusplus
}
#endif

#endif
