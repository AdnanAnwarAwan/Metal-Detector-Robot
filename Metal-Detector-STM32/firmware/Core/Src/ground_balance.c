/**
 * @file    ground_balance.c
 * @brief   Adaptive Kalman filter for PI ground balance
 *
 * Replaces the original Arduino 10-second background subtraction with a
 * continuous Kalman estimator running every 10ms PI cycle.
 *
 * Key insight:
 *   Soil mineralisation changes slowly (time constant ~seconds as robot moves)
 *   Metal target response is a single-cycle spike (10ms)
 *   Setting Q << R makes the filter track SLOW soil, reject FAST metal spikes
 *   → Spike appears fully as the detection signal, not absorbed into baseline
 *
 * @author  Adnan Anwar Awan
 */

#include "ground_balance.h"
#include <math.h>
#include <stdbool.h>
#include <stdio.h>

/* ── Kalman state ──────────────────────────────────────────────────────── */
static float    kx          = 0.0f;    /* Estimated baseline */
static float    kP          = 1.0f;    /* Estimation error covariance */
static bool     seeded      = false;   /* First reading seeds the filter */

/* ── Running variance for spike detection ──────────────────────────────── */
static float    run_var     = 100.0f;  /* Exponential moving average of σ² */

/* ── Tuning constants ──────────────────────────────────────────────────── */
#define KALMAN_Q        0.001f   /* Process noise — lower = slower tracking */
#define KALMAN_R        0.5f     /* Measurement noise — higher = more smooth */
#define SPIKE_NSIGMA    3.0f     /* Spike rejection threshold in sigma units */
#define VAR_ALPHA       0.01f    /* Variance EMA smoothing factor */

/* ─────────────────────────────────────────────────────────────────────────
 * Initialise (or re-initialise after manual reset)
 * ───────────────────────────────────────────────────────────────────────── */
void GROUND_BALANCE_Init(void) {
    kx      = 0.0f;
    kP      = 1.0f;
    run_var = 100.0f;
    seeded  = false;
}

/* ─────────────────────────────────────────────────────────────────────────
 * Update filter with one PI reading
 *
 * Returns: detection signal (reading - estimated baseline)
 *          Near zero  → soil response (baseline updated)
 *          Large positive → metal target (baseline NOT updated)
 * ───────────────────────────────────────────────────────────────────────── */
float GROUND_BALANCE_Update(float raw) {

    /* Seed on first valid reading */
    if (!seeded) {
        kx     = raw;
        seeded = true;
        return 0.0f;
    }

    /* ── Spike detection ── */
    float deviation = fabsf(raw - kx);
    float sigma     = sqrtf(run_var);

    if (deviation > SPIKE_NSIGMA * sigma) {
        /*
         * Fast event detected (metal target or EMI spike).
         * DO NOT update Kalman — keep baseline clean.
         * Return full deviation as detection signal.
         * Main loop will distinguish EMI (single cycle) vs metal (persistent).
         */
        return raw - kx;
    }

    /* ── Kalman predict step ── */
    float P_pred = kP + KALMAN_Q;

    /* ── Kalman update step ── */
    float K  = P_pred / (P_pred + KALMAN_R);
    kx       = kx + K * (raw - kx);
    kP       = (1.0f - K) * P_pred;

    /* ── Update running variance (EMA of squared error) ── */
    float err = raw - kx;
    run_var   = (1.0f - VAR_ALPHA) * run_var + VAR_ALPHA * (err * err);

    /* Signal is near zero — this was a soil response, not a target */
    return raw - kx;
}

/* ─────────────────────────────────────────────────────────────────────────
 * Force reset — reseeds from next reading
 * Called when operator presses DTMF * after moving to new terrain type
 * ───────────────────────────────────────────────────────────────────────── */
void GROUND_BALANCE_Reset(void) {
    seeded  = false;
    run_var = 100.0f;
    kP      = 1.0f;
    printf("Ground balance reset\r\n");
}

float GROUND_BALANCE_GetBaseline(void) { return kx; }
float GROUND_BALANCE_GetVariance(void) { return run_var; }
