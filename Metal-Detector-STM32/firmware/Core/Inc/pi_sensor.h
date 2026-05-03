#pragma once
#include <stdint.h>
void    PI_Init(void); void PI_Start(void); void PI_Stop(void);
void    PI_AdjustThreshold(int32_t delta);
int32_t PI_GetThreshold(void);
