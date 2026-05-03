#pragma once
#include <stdint.h>
void DRIVE_Init(void);
void DRIVE_Forward(uint32_t ms); void DRIVE_Backward(uint32_t ms);
void DRIVE_Left(uint32_t ms);    void DRIVE_Right(uint32_t ms);
void DRIVE_Stop(void);
void DRIVE_SetSpeedScale(uint32_t percent);
