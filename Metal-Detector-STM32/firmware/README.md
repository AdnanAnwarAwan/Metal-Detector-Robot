# Firmware

## Build Requirements

- **IDE:** STM32CubeIDE 1.13+ or VS Code + arm-none-eabi-gcc + CMake
- **HAL:** STM32CubeF4 v1.28.x (auto-installed by CubeMX)
- **Programmer:** ST-Link V2 via SWD (4-wire: SWDIO, SWDCLK, 3.3V, GND)
- **Board:** STM32F407VGT6 Discovery or custom PCB

## Files

| File | Purpose |
|---|---|
| `Core/Src/main.c` | Command router, detection handler, telemetry, battery monitor |
| `Core/Src/pi_sensor.c` | TIM1 pulse, DMA ADC, detection callback |
| `Core/Src/ground_balance.c` | Adaptive Kalman filter — core of industrial upgrade |
| `Core/Src/drive_control.c` | BTS7960 4WD step-control |
| `Core/Src/gsm_sim7600.c` | SIM7600 AT commands: SMS + Firebase HTTP POST |
| `Core/Src/gps.c` | u-blox NEO-M8N NMEA GPRMC parser |

## Key Tuning Constants

| Constant | File | Default | Notes |
|---|---|---|---|
| `threshold` | pi_sensor.c | 150 | ADC counts above baseline for detection |
| `KALMAN_Q` | ground_balance.c | 0.001 | Lower = slower ground tracking |
| `KALMAN_R` | ground_balance.c | 0.5 | Higher = more smoothing |
| `SPIKE_NSIGMA` | ground_balance.c | 3.0 | Spike rejection sensitivity |
| `FULL_SPEED` | drive_control.c | 700 | Motor PWM duty (0–839) |
| `OPERATOR_NUMBER` | gsm_sim7600.c | `+1XXXXXXXXXX` | SMS destination |
| `FIREBASE_HOST` | gsm_sim7600.c | your-project.firebaseio.com | Firebase URL |
| `APN` | gsm_sim7600.c | your-apn | Carrier APN string |

## TIM1 PI Pulse Parameters

```
System clock:   168 MHz
PI frequency:   100 Hz → period = 1,679,999 counts
Pulse width:    50 µs  → CCR1   = 8,400 counts
ADC trigger:    60 µs  → CCR2   = 10,080 counts
Sampling ends: 100 µs  → 40µs window, 96 DMA samples averaged
```

## DTMF Command Reference

| Key | Command |
|---|---|
| 2 | Forward 500ms |
| 4 | Left 500ms |
| 5 | Stop |
| 6 | Right 500ms |
| 8 | Backward 500ms |
| 1 | Increase sensitivity (threshold −10) |
| 3 | Decrease sensitivity (threshold +10) |
| 7 | Camera tilt up |
| 9 | Camera tilt down |
| 0 | Send GPS position SMS |
| * | Reset ground balance (Kalman reseed) |
| # | Emergency stop |

## Flash and Debug

```bash
# Using STM32CubeIDE:
# 1. File → Import → Existing projects into workspace
# 2. Select firmware/ folder
# 3. Build → Debug → Run
# Monitor: Window → Show View → Console (USART1 at 115200 baud)
```
