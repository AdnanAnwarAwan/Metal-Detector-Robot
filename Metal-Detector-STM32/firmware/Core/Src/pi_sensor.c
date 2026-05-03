/**
 * @file    pi_sensor.c
 * @brief   Pulse Induction sensor — STM32F407 precision implementation
 *
 * Architecture:
 *   TIM1 generates 100Hz PI cycle:
 *     CCR1  = 8,400    → PA8 HIGH for 50µs  (coil energise)
 *     CCR2  = 10,080   → triggers ADC via DMA at 60µs (sample decay tail)
 *     Period = 1,679,999 → TIM1 update ISR fires at end of 10ms cycle
 *
 *   ADC1 with 256× hardware oversampling:
 *     Raw 12-bit × 256 → right-shift 8 → 16-bit effective
 *     DMA collects 96 samples across 40µs sampling window
 *     ISR averages 96 samples → one reading per 10ms cycle
 *
 *   Kalman ground balance applied to each reading
 *   Detection when balanced signal exceeds threshold
 *
 * @author  Adnan Anwar Awan
 */

#include "pi_sensor.h"
#include "ground_balance.h"
#include "main.h"

extern TIM_HandleTypeDef htim1;
extern ADC_HandleTypeDef hadc1;

/* ── DMA sample buffer ──────────────────────────────────────────────────── */
#define DMA_SAMPLES     96
static volatile uint32_t dma_buf[DMA_SAMPLES];

/* ── Detection threshold (balanced ADC counts above baseline) ──────────── */
static int32_t threshold = 150;

/* ── Detection callback declared in main.c ─────────────────────────────── */
extern void PI_DetectionCallback(uint32_t strength);

/* ─────────────────────────────────────────────────────────────────────────
 * Initialise — start ADC DMA (always running in background)
 * ───────────────────────────────────────────────────────────────────────── */
void PI_Init(void) {
    HAL_ADC_Start_DMA(&hadc1, (uint32_t*)dma_buf, DMA_SAMPLES);
}

/* ─────────────────────────────────────────────────────────────────────────
 * Start PI pulse generation (enable TIM1)
 * ───────────────────────────────────────────────────────────────────────── */
void PI_Start(void) {
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);   /* PA8 — PI pulse */
    HAL_TIM_Base_Start_IT(&htim1);               /* Enable update ISR */
}

void PI_Stop(void) {
    HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_1);
    HAL_TIM_Base_Stop_IT(&htim1);
    /* Ensure PA8 is LOW — FET off — coil de-energised */
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_RESET);
}

/* ─────────────────────────────────────────────────────────────────────────
 * TIM1 Update ISR — fires every 10ms (100Hz)
 * This is the core PI processing loop
 * ───────────────────────────────────────────────────────────────────────── */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
    if (htim->Instance != TIM1) return;

    /* Average all DMA-collected samples into one reading */
    uint64_t acc = 0;
    for (uint32_t i = 0; i < DMA_SAMPLES; i++) {
        acc += dma_buf[i];
    }
    uint32_t pi_reading = (uint32_t)(acc / DMA_SAMPLES);

    /* Apply Kalman ground balance — returns target signal above baseline */
    float balanced = GROUND_BALANCE_Update((float)pi_reading);

    /* Detection check */
    if (balanced > (float)threshold) {
        PI_DetectionCallback((uint32_t)balanced);
    }
}

/* ─────────────────────────────────────────────────────────────────────────
 * Threshold control — called from DTMF commands 1 (lower) and 3 (raise)
 * ───────────────────────────────────────────────────────────────────────── */
void PI_AdjustThreshold(int32_t delta) {
    threshold += delta;
    if (threshold < 30)  threshold = 30;   /* Min: very sensitive */
    if (threshold > 600) threshold = 600;  /* Max: large targets only */
    printf("PI threshold: %ld\r\n", threshold);
}

int32_t PI_GetThreshold(void) {
    return threshold;
}
