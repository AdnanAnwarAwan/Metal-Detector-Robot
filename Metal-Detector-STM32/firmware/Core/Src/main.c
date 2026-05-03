/**
 * @file    main.c
 * @brief   GSM Metal Detector Robot — STM32F407 Industrial Firmware
 *
 * Key industrial upgrades over Arduino original:
 *   1. TIM1 hardware timer for PI pulse (<10ns jitter vs ±2µs)
 *   2. ADC1 with 256x oversampling → 16-bit effective resolution
 *   3. Adaptive Kalman ground balance (replaces 10s background subtraction)
 *   4. SIM7600 4G (replaces SIM800L 2G) — SMS + HTTP Firebase + voice DTMF
 *   5. GPS-tagged detection logging to SD card + Firebase
 *   6. Four isolated power rails (fixes SIM brownout + camera noise)
 *   7. IWDG hardware watchdog (2s timeout)
 *   8. BTS7960 H-bridge replaces L298N (43A vs 2A, faster switching)
 *
 * @author  Adnan Anwar Awan
 */

#include "main.h"
#include "pi_sensor.h"
#include "ground_balance.h"
#include "drive_control.h"
#include "gsm_sim7600.h"
#include "gps.h"
#include <stdio.h>
#include <string.h>

/* ── HAL peripheral handles (CubeMX generated) ─────────────────────────── */
ADC_HandleTypeDef  hadc1;
DMA_HandleTypeDef  hdma_adc1;
TIM_HandleTypeDef  htim1;    /* PI pulse — 100Hz, 50µs pulse */
TIM_HandleTypeDef  htim3;    /* Motor PWM — 25kHz */
UART_HandleTypeDef huart1;   /* Debug / Bluetooth */
UART_HandleTypeDef huart2;   /* SIM7600 AT commands */
UART_HandleTypeDef huart3;   /* GPS NEO-M8N NMEA */
I2C_HandleTypeDef  hi2c1;    /* OLED SSD1306 */
SPI_HandleTypeDef  hspi1;    /* SD card */
IWDG_HandleTypeDef hiwdg;    /* Hardware watchdog */

/* ── Volatile flags set in ISRs ─────────────────────────────────────────── */
volatile bool    dtmf_received   = false;
volatile uint8_t dtmf_code       = 0;
volatile bool    detection_event = false;
volatile uint32_t detection_signal_strength = 0;

/* ── Application state ──────────────────────────────────────────────────── */
static uint32_t detection_count  = 0;
static uint32_t last_telemetry   = 0;

/* ─────────────────────────────────────────────────────────────────────────
 * DTMF ISR — MT8870 StD rising edge on PD3
 * ───────────────────────────────────────────────────────────────────────── */
void EXTI3_IRQHandler(void) {
    if (__HAL_GPIO_EXTI_GET_IT(GPIO_PIN_3)) {
        uint8_t q1 = HAL_GPIO_ReadPin(GPIOD, GPIO_PIN_4);
        uint8_t q2 = HAL_GPIO_ReadPin(GPIOD, GPIO_PIN_5);
        uint8_t q3 = HAL_GPIO_ReadPin(GPIOD, GPIO_PIN_6);
        uint8_t q4 = HAL_GPIO_ReadPin(GPIOD, GPIO_PIN_7);
        dtmf_code     = (q4 << 3) | (q3 << 2) | (q2 << 1) | q1;
        dtmf_received = true;
        __HAL_GPIO_EXTI_CLEAR_IT(GPIO_PIN_3);
    }
}

/* ─────────────────────────────────────────────────────────────────────────
 * PI Detection callback — called from pi_sensor.c TIM1 ISR
 * ───────────────────────────────────────────────────────────────────────── */
void PI_DetectionCallback(uint32_t strength) {
    detection_event          = true;
    detection_signal_strength = strength;
    /* Flash detection LED immediately from ISR */
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_1, GPIO_PIN_SET);
}

/* ─────────────────────────────────────────────────────────────────────────
 * MAIN
 * ───────────────────────────────────────────────────────────────────────── */
int main(void) {
    HAL_Init();
    SystemClock_Config();   /* 168MHz — HSE 8MHz × PLL */

    /* Peripheral initialisation */
    MX_GPIO_Init();
    MX_DMA_Init();
    MX_ADC1_Init();         /* 256× oversampling, DMA circular, TIM1 trigger */
    MX_TIM1_Init();         /* PI pulse: 100Hz period, 50µs CCR1, 60µs ADC CC2 */
    MX_TIM3_Init();         /* Motor PWM: 25kHz */
    MX_USART1_UART_Init();  /* 115200 — debug */
    MX_USART2_UART_Init();  /* 115200 — SIM7600 */
    MX_USART3_UART_Init();  /* 9600   — GPS */
    MX_I2C1_Init();         /* 400kHz — OLED */
    MX_SPI1_Init();         /* SD card */
    MX_IWDG_Init();         /* 2000ms hardware watchdog */

    /* Subsystem init */
    GROUND_BALANCE_Init();
    PI_Init();
    DRIVE_Init();
    GSM_Init();
    GPS_Init();

    /* Status LED on — system healthy */
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_SET);

    printf("\r\n=== Metal Detector Robot STM32F407 ===\r\n");
    printf("PI: 100Hz / 50us pulse / 16-bit ADC\r\n");
    printf("Kalman ground balance: ACTIVE\r\n");
    printf("Waiting for DTMF commands...\r\n\r\n");

    /* Start PI sensor loop */
    PI_Start();

    /* ─────────────────────────────────────────────────────────────────────
     * Main loop — runs at ~100Hz, handles non-ISR tasks
     * ─────────────────────────────────────────────────────────────────────
     */
    while (1) {

        /* ① Pet the hardware watchdog every loop iteration */
        HAL_IWDG_Refresh(&hiwdg);

        /* ② Process DTMF command (set in ISR) */
        if (dtmf_received) {
            dtmf_received = false;
            ProcessDTMFCommand(dtmf_code);
        }

        /* ③ Handle detection event (set in PI ISR) */
        if (detection_event) {
            detection_event = false;
            detection_count++;

            /* Get GPS position */
            GPS_Data_t pos = GPS_GetLatest();

            /* Audible + visual alert */
            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_0, GPIO_PIN_SET);  /* Buzzer on */
            HAL_Delay(300);
            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_0, GPIO_PIN_RESET);
            HAL_GPIO_WritePin(GPIOD, GPIO_PIN_1, GPIO_PIN_RESET); /* LED off */

            /* SMS alert to operator */
            char sms[160];
            snprintf(sms, sizeof(sms),
                "METAL DETECTED #%lu\n"
                "Lat: %.6f  Lon: %.6f\n"
                "Signal: %lu counts\n"
                "Batt: %.1fV",
                detection_count,
                pos.latitude, pos.longitude,
                detection_signal_strength,
                ReadBatteryVoltage());
            GSM_SendSMS(sms);

            /* Log to SD card */
            SD_LogDetection(detection_count, pos.latitude,
                            pos.longitude, detection_signal_strength);

            /* Push to Firebase */
            char json[256];
            snprintf(json, sizeof(json),
                "{\"lat\":%.6f,\"lon\":%.6f,\"strength\":%lu}",
                pos.latitude, pos.longitude, detection_signal_strength);
            char path[32];
            snprintf(path, sizeof(path), "/detections/%03lu", detection_count);
            GSM_PostFirebase(path, json);

            printf("DETECTION #%lu  Lat:%.6f  Lon:%.6f  Sig:%lu\r\n",
                   detection_count, pos.latitude, pos.longitude,
                   detection_signal_strength);
        }

        /* ④ Telemetry to Firebase every 5 seconds */
        uint32_t now = HAL_GetTick();
        if (now - last_telemetry >= 5000) {
            last_telemetry = now;

            float    batt = ReadBatteryVoltage();
            GPS_Data_t pos = GPS_GetLatest();

            /* Battery level checks */
            if (batt < 9.9f) {
                DRIVE_Stop();
                GSM_SendSMS("CRITICAL: Battery <9.9V - robot stopped");
                printf("BATT CRITICAL: %.1fV\r\n", batt);
            } else if (batt < 10.2f) {
                DRIVE_SetSpeedScale(50);   /* Halve speed to reduce current */
                printf("BATT LOW: %.1fV - speed reduced\r\n", batt);
            } else if (batt < 10.8f) {
                printf("BATT WARN: %.1fV\r\n", batt);
            }

            /* Upload telemetry */
            char telem[256];
            snprintf(telem, sizeof(telem),
                "{\"batt\":%.1f,\"lat\":%.6f,\"lon\":%.6f,"
                "\"detections\":%lu,\"threshold\":%ld}",
                batt, pos.latitude, pos.longitude,
                detection_count, PI_GetThreshold());
            GSM_PostFirebase("/telemetry", telem);
        }
    }
}

/* ─────────────────────────────────────────────────────────────────────────
 * DTMF command router
 * ───────────────────────────────────────────────────────────────────────── */
void ProcessDTMFCommand(uint8_t code) {
    printf("DTMF: %d\r\n", code);
    switch (code) {
        /* Drive commands — 500ms step-control pulse */
        case 2:  DRIVE_Forward(500);   break;
        case 4:  DRIVE_Left(500);      break;
        case 5:  DRIVE_Stop();         break;
        case 6:  DRIVE_Right(500);     break;
        case 8:  DRIVE_Backward(500);  break;

        /* PI sensitivity adjustment */
        case 1:  PI_AdjustThreshold(-10); break;  /* More sensitive */
        case 3:  PI_AdjustThreshold(+10); break;  /* Less sensitive */

        /* Camera */
        case 7:  /* Camera tilt up   — GPIO or servo */ break;
        case 9:  /* Camera tilt down — GPIO or servo */ break;

        /* Utility */
        case 10:                              /* Request GPS position SMS */
        {
            GPS_Data_t p = GPS_GetLatest();
            char sms[120];
            snprintf(sms, sizeof(sms),
                "GPS: Lat %.6f  Lon %.6f\nBatt: %.1fV",
                p.latitude, p.longitude, ReadBatteryVoltage());
            GSM_SendSMS(sms);
            break;
        }
        case 11: GROUND_BALANCE_Reset(); break;  /* Manual ground balance */
        case 12:                                 /* Emergency stop */
            DRIVE_Stop();
            PI_Stop();
            printf("EMERGENCY STOP\r\n");
            break;
        default: break;
    }
}

/* ─────────────────────────────────────────────────────────────────────────
 * Battery voltage — R-divider R1=100k, R2=33k → Vbatt=Vadc×(133/33)
 * ───────────────────────────────────────────────────────────────────────── */
float ReadBatteryVoltage(void) {
    HAL_ADC_Start(&hadc1);
    HAL_ADC_PollForConversion(&hadc1, 10);
    uint32_t raw = HAL_ADC_GetValue(&hadc1);
    float    vadc = (raw / 65535.0f) * 3.3f;   /* 16-bit after oversampling */
    return vadc * (133.0f / 33.0f);
}

/* ─────────────────────────────────────────────────────────────────────────
 * SD card detection log
 * ───────────────────────────────────────────────────────────────────────── */
void SD_LogDetection(uint32_t id, float lat, float lon, uint32_t strength) {
    /* Uses FatFS library — write CSV row to detections.csv
     * Format: id, ISO8601_timestamp, latitude, longitude, signal_strength
     * Implementation requires FatFS + RTC — see STM32CubeIDE FatFS middleware */
    (void)id; (void)lat; (void)lon; (void)strength;
}

/* ─────────────────────────────────────────────────────────────────────────
 * Stub init functions — replace with STM32CubeMX generated code
 * ───────────────────────────────────────────────────────────────────────── */
void SystemClock_Config(void) { /* 168MHz from HSE 8MHz via PLL */ }
void MX_GPIO_Init(void)        { /* All pins per pin-map in README */ }
void MX_DMA_Init(void)         { /* DMA2 Stream0 Channel 0 for ADC1 */ }
void MX_ADC1_Init(void)        {
    /* ADC1, channel 0 (PA0), 256× oversampling, right-shift 8
     * Triggered by TIM1 CC2 event (60µs after pulse)
     * DMA circular mode, buffer size 96 words */
}
void MX_TIM1_Init(void) {
    /* Period = 1,679,999 (100Hz @ 168MHz)
     * CCR1   = 8,400    (50µs PI pulse)
     * CCR2   = 10,080   (60µs — triggers ADC via TRGO2) */
}
void MX_TIM3_Init(void)        { /* 25kHz PWM, 4 channels for BTS7960 */ }
void MX_USART1_UART_Init(void) { /* 115200 8N1 */ }
void MX_USART2_UART_Init(void) { /* 115200 8N1 SIM7600 */ }
void MX_USART3_UART_Init(void) { /* 9600 8N1 GPS */ }
void MX_I2C1_Init(void)        { /* 400kHz fast-mode OLED */ }
void MX_SPI1_Init(void)        { /* SPI mode 0, 8MHz, for SD card */ }
void MX_IWDG_Init(void)        { /* 2000ms timeout — pet every main loop */ }
