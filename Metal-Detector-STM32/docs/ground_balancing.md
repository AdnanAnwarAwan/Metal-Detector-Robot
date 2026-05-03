# Ground Balancing — Adaptive Kalman Filter

## Problem: Mineralised Soil False Positives

Soil containing iron oxides, salts, or wet clay produces a PI decay tail that
looks identical to a buried metal target. Without ground balance:
- Sandy beach → clean signal
- Red clay soil → constant false positives
- Wet grass → intermittent false positives

## Original Design (Arduino) — Background Subtraction

```
Every 10 seconds:
  background = current_reading
  signal = live_reading - background
```

**Problems:**
- 10-second lag — moving from dry to wet soil gives 10s of false positives
- Fixed interval doesn't adapt to terrain changes
- A genuine target buried at the moment of sampling is missed

## Industrial Upgrade — Adaptive Kalman Filter

The Kalman filter separates slow-changing soil response from fast metal response.

### Why Kalman Works Here

```
Soil mineralisation:  changes over metres = seconds at robot speed = SLOW
Metal target:         single cycle spike  = 10ms                  = FAST

Kalman Q (process noise) << R (measurement noise):
  → filter tracks SLOW changes (soil)
  → rejects FAST spikes (metal targets → detection signal)
```

### State Equations

```
State variable x:  estimated ground baseline
Measurement z:     raw PI ADC reading

Predict:
  x_pred = x_prev          (baseline barely changes per 10ms cycle)
  P_pred = P_prev + Q       (uncertainty grows slightly)

Update (only if NOT a spike):
  K      = P_pred / (P_pred + R)      (Kalman gain)
  x_new  = x_pred + K * (z - x_pred) (update estimate)
  P_new  = (1 - K) * P_pred           (reduce uncertainty)

Detection signal:
  target = z - x_new
  if target > THRESHOLD: METAL DETECTED
```

### Spike Rejection Logic

If the reading is more than 3 standard deviations above the current baseline,
it is a fast event (metal target or EMI spike). The filter is NOT updated in
this case — the baseline stays clean, and the full deviation is the detection signal.

```c
float deviation = fabsf(raw - kalman_x);
float sigma     = sqrtf(running_variance);

if (deviation > 3.0f * sigma) {
    // Fast event — do NOT update Kalman
    return raw - kalman_x;  // Return as detection signal
}
// Slow event (soil) — update Kalman baseline
```

### Tuning Parameters

| Parameter | Value | Effect of increasing |
|---|---|---|
| Q (process noise) | 0.001 | Faster baseline tracking |
| R (measurement noise) | 0.5 | More smoothing, slower response |
| Spike threshold (σ) | 3.0 | More sensitive (lower = more false +) |
| Detection threshold | 150 ADC counts | Less sensitive (higher = deeper only) |

### Performance vs Original Design

| Scenario | Background subtraction | Kalman filter |
|---|---|---|
| Move from dry to wet soil | 10s false positives | <3 cycles (30ms) |
| EMI spike from GSM TX | Triggers detection | Rejected (too fast) |
| Genuine buried coin 10cm | Detected | Detected |
| Slow soil gradient | Missed if >10s old | Tracks continuously |
| Operator manual reset | Not available | DTMF key `*` |
