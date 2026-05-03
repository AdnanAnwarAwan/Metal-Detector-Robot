/**
 * @file    drive_control.c
 * @brief   4WD drive via 2× BTS7960 H-bridges
 *
 * Industrial upgrade from L298N:
 *   L298N:   2A continuous, slow switching, ~70% efficiency
 *   BTS7960: 43A continuous, 25kHz PWM, 98% efficiency, current feedback
 *
 * Step-control strategy:
 *   Each DTMF command triggers a fixed-duration movement burst then stops.
 *   This synchronises robot movement with the 1–2s 4G video lag.
 *   Maximum unseen travel = 500ms × max_speed ≈ 0.75m per command.
 *
 * BTS7960 wiring:
 *   Left  side: RPWM=TIM3_CH1(PC6), LPWM=TIM3_CH2(PC7), EN=3.3V permanent
 *   Right side: RPWM=TIM3_CH3(PC8), LPWM=TIM3_CH4(PC9), EN=3.3V permanent
 *
 * @author  Adnan Anwar Awan
 */

#include "drive_control.h"
#include "main.h"

extern TIM_HandleTypeDef htim3;

/* ── Speed parameters ──────────────────────────────────────────────────── */
#define TIM3_PERIOD     839     /* 25kHz @ 168MHz / 8 prescaler */
#define FULL_SPEED      700     /* ~83% duty — leaves headroom for control */
#define TURN_SPEED      550
static uint32_t speed_scale = 100;  /* Percentage — reduced on low battery */

static uint32_t ScaledSpeed(uint32_t base) {
    return (base * speed_scale) / 100;
}

/* Set all four BTS7960 PWM channels */
static void SetPWM(uint32_t l_fwd, uint32_t l_rev,
                   uint32_t r_fwd, uint32_t r_rev) {
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, l_fwd);  /* Left  RPWM */
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, l_rev);  /* Left  LPWM */
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3, r_fwd);  /* Right RPWM */
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_4, r_rev);  /* Right LPWM */
}

/* ─────────────────────────────────────────────────────────────────────────
 * Public API
 * ───────────────────────────────────────────────────────────────────────── */

void DRIVE_Init(void) {
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_3);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_4);
    DRIVE_Stop();
}

/* duration_ms = 0 → run until explicitly stopped (Wi-Fi/BT mode)
 * duration_ms > 0 → step-control burst (DTMF/GSM mode)          */
void DRIVE_Forward(uint32_t duration_ms) {
    uint32_t spd = ScaledSpeed(FULL_SPEED);
    SetPWM(spd, 0, spd, 0);
    if (duration_ms) { HAL_Delay(duration_ms); DRIVE_Stop(); }
}

void DRIVE_Backward(uint32_t duration_ms) {
    uint32_t spd = ScaledSpeed(FULL_SPEED);
    SetPWM(0, spd, 0, spd);
    if (duration_ms) { HAL_Delay(duration_ms); DRIVE_Stop(); }
}

void DRIVE_Left(uint32_t duration_ms) {
    /* Tank turn: left tracks reverse, right tracks forward */
    uint32_t spd = ScaledSpeed(TURN_SPEED);
    SetPWM(0, spd, spd, 0);
    if (duration_ms) { HAL_Delay(duration_ms); DRIVE_Stop(); }
}

void DRIVE_Right(uint32_t duration_ms) {
    uint32_t spd = ScaledSpeed(TURN_SPEED);
    SetPWM(spd, 0, 0, spd);
    if (duration_ms) { HAL_Delay(duration_ms); DRIVE_Stop(); }
}

void DRIVE_Stop(void) {
    SetPWM(0, 0, 0, 0);
}

void DRIVE_SetSpeedScale(uint32_t percent) {
    if (percent > 100) percent = 100;
    if (percent < 10)  percent = 10;   /* Never fully slow — robot must be recoverable */
    speed_scale = percent;
}
