#pragma once
#include "stm32f4xx_hal.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
extern ADC_HandleTypeDef  hadc1;
extern TIM_HandleTypeDef  htim1, htim3;
extern UART_HandleTypeDef huart1, huart2, huart3;
extern I2C_HandleTypeDef  hi2c1;
extern IWDG_HandleTypeDef hiwdg;
void  ProcessDTMFCommand(uint8_t code);
float ReadBatteryVoltage(void);
void  SD_LogDetection(uint32_t id, float lat, float lon, uint32_t strength);
void  SystemClock_Config(void);
void  MX_GPIO_Init(void); void MX_DMA_Init(void); void MX_ADC1_Init(void);
void  MX_TIM1_Init(void); void MX_TIM3_Init(void);
void  MX_USART1_UART_Init(void); void MX_USART2_UART_Init(void);
void  MX_USART3_UART_Init(void); void MX_I2C1_Init(void);
void  MX_SPI1_Init(void); void MX_IWDG_Init(void);
