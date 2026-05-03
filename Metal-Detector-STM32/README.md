# GSM Metal Detector Robotic Vehicle — STM32 Industrial Upgrade
### STM32F407 | Pulse Induction Sensor | Dual-Link Cellular | GPS Logging | Kalman Ground Balance

![License](https://img.shields.io/badge/license-MIT-blue.svg)
![MCU](https://img.shields.io/badge/MCU-STM32F407VGT6-brightgreen)
![Sensor](https://img.shields.io/badge/Sensor-Pulse%20Induction-orange)
![Comms](https://img.shields.io/badge/Comms-GSM%20DTMF%20%7C%204G%20LTE-red)
![Drive](https://img.shields.io/badge/Drive-4WD%20BTS7960-purple)

---

## Overview

An **industrial-grade remote-controlled metal detection robot** upgraded from the original
Arduino Mega design to an STM32F407VGT6 platform. Designed for landmine detection,
buried utility survey, and security screening in denied or hazardous areas.

The system uses a **Pulse Induction (PI)** coil for deep, soil-independent metal detection,
a **dual-link cellular architecture** (GSM voice/DTMF for low-latency control + 4G LTE for
FPV video), and an **STM32F407** running precision PI pulse timing in hardware timers with
DMA-accelerated ADC sampling and an adaptive Kalman filter for ground balance.

---

## Industrial Upgrade Summary

| Feature | Original (Arduino Mega) | Industrial (STM32F407) |
|---|---|---|
| MCU | ATmega2560 @ 16MHz (8-bit) | STM32F407 @ 168MHz (32-bit Cortex-M4F + FPU) |
| PI pulse timing | Software `delay()` ±2µs jitter | TIM1 hardware timer <10ns jitter |
| ADC resolution | 10-bit, 15µs/sample | 12-bit + 256× oversampling → 16-bit effective |
| Ground balance | 10-second background subtraction | Adaptive Kalman filter (continuous, real-time) |
| GSM module | SIM800L (2G only) | SIM7600 (4G LTE: SMS + HTTP + voice DTMF) |
| Motor driver | L298N (2A, slow switching) | BTS7960 (43A, 25kHz PWM, current feedback) |
| EMI protection | None | Hardware HPF (160kHz) + shielded coil + domain isolation |
| Detection alert | Serial print only | SMS + buzzer + LED + Firebase push notification |
| Telemetry | None | GPS coordinates + battery + signal → Firebase |
| Detection logging | None | GPS-tagged CSV on SD card + Firebase map |
| Safety | None | IWDG hardware watchdog + low-battery cutoff |

---

## Key Specifications

| Parameter | Value |
|---|---|
| MCU | STM32F407VGT6 @ 168MHz, FPU |
| PI pulse frequency | 100 Hz (10 ms period) |
| PI pulse width | 50 µs |
| ADC sample delay | 60 µs after pulse start |
| ADC effective resolution | 16-bit (256× oversampling) |
| Ground balance | Adaptive Kalman (Q=0.001, R=0.5) |
| Detection depth — coin | ~15 cm |
| Detection depth — landmine | ~20–60 cm |
| Drive motors | 4× DC gear motor via 2× BTS7960 |
| GSM module | SIM7600 4G LTE |
| Camera | 4G LTE IP camera (independent SIM) |
| GPS | u-blox NEO-M8N (2.5 m CEP) |
| Battery | 3S LiPo 5000 mAh |
| Operating time | ~90 minutes |
| Control range | Global (cellular) |

---

## System Architecture

```
┌─────────────────────────────────────────────────────────┐
│                  OPERATOR STATION                        │
│  Android GCS / Web Browser                               │
│  Firebase Dashboard (detections map, telemetry)          │
└──────────────┬──────────────────────────┬───────────────┘
               │ GSM voice call           │ 4G cellular data
               │ (DTMF tones)             │ (MJPEG video)
               ▼                          ▼
   ┌───────────────────┐       ┌────────────────────────┐
   │  SIM7600 4G LTE   │       │  4G LTE IP Camera      │
   │  Voice + SMS +    │       │  Independent SIM card  │
   │  HTTP (Firebase)  │       │  Pan/Tilt servo mount  │
   └─────────┬─────────┘       └────────────────────────┘
             │ UART AT commands
             ▼
┌────────────────────────────────────────────────────────────┐
│                  STM32F407VGT6 @ 168MHz                     │
│                                                             │
│  TIM1 ISR (100Hz)   PI pulse generation + ADC trigger       │
│  ADC1 + DMA         Coil signal sampling (256× oversample)  │
│  Kalman filter      Continuous ground balance               │
│  TIM3 (25kHz)       Motor PWM — 4× BTS7960 channels         │
│  USART2             SIM7600 AT commands                     │
│  USART3             GPS NEO-M8N NMEA sentences              │
│  USART1             Debug / HC-05 Bluetooth                 │
│  I2C1               OLED display SSD1306                    │
│  SPI1               SD card detection logging               │
│  IWDG               Hardware watchdog (2s timeout)          │
│  GPIO               Buzzer + LEDs + DTMF MT8870             │
└──────────────┬───────────────────┬─────────────────────────┘
               │                   │
    ┌──────────▼──────┐   ┌────────▼──────────────┐
    │   PI Sensor     │   │   4WD Drive            │
    │   IRF9640 FET   │   │   2× BTS7960 H-bridge  │
    │   TL072 × 2     │   │   4× DC gear motors    │
    │   HPF 160kHz    │   │   Current feedback     │
    │   25cm coil     │   └────────────────────────┘
    └─────────────────┘
```

---

## PI Sensor — Why Timing Precision Matters

```
PI decay tail duration:
  No metal present:  signal dies in ~10µs after collapse
  Metal present:     signal dies in ~15–30µs (eddy currents slow decay)
  Detection window:  5–20µs difference

Arduino jitter:      ±2µs  →  consumes up to 40% of detection window
STM32 TIM1 jitter:  <10ns  →  200× more precise → reliable detection
```

---

## Repository Structure

```
Metal-Detector-STM32/
├── README.md
├── LICENSE
├── .gitignore
├── docs/
│   ├── system_overview.md
│   ├── pi_sensor_design.md
│   ├── ground_balancing.md
│   ├── communication_architecture.md
│   ├── power_system.md
│   └── test_procedure.md
├── hardware/
│   ├── schematics/README.md
│   ├── bom/BOM.csv
│   └── pcb/pcb_design_notes.md
├── firmware/
│   ├── Core/Src/
│   │   ├── main.c
│   │   ├── pi_sensor.c
│   │   ├── ground_balance.c
│   │   ├── drive_control.c
│   │   ├── gsm_sim7600.c
│   │   └── gps.c
│   ├── Core/Inc/
│   │   └── *.h
│   └── README.md
├── software/firebase/
│   └── firebase_schema.json
└── presentation/
    └── GSM-Controlled_Metal_Detector_Robotic_Vehicle_.pptx
```

---

## STM32 Pin Assignment

| Pin | Peripheral | Function |
|---|---|---|
| PA0 | ADC1_IN0 | PI coil decay tail signal |
| PA1 | ADC1_IN1 | Battery voltage (R-divider) |
| PA8 | TIM1_CH1 | PI pulse output → IRF9640 gate |
| PA9 | USART1_TX | Debug serial output |
| PA10 | USART1_RX | Debug / HC-05 Bluetooth |
| PB3 | SPI1_SCK | SD card clock |
| PB4 | SPI1_MISO | SD card data out |
| PB5 | SPI1_MOSI | SD card data in |
| PB6 | I2C1_SCL | OLED SSD1306 |
| PB7 | I2C1_SDA | OLED SSD1306 |
| PC6 | TIM3_CH1 | Motor PWM — Front Left |
| PC7 | TIM3_CH2 | Motor PWM — Front Right |
| PC8 | TIM3_CH3 | Motor PWM — Rear Left |
| PC9 | TIM3_CH4 | Motor PWM — Rear Right |
| PC10 | USART3_TX | GPS NEO-M8N |
| PC11 | USART3_RX | GPS NEO-M8N |
| PD0 | GPIO out | Detection buzzer |
| PD1 | GPIO out | Detection LED (red) |
| PD2 | GPIO out | Status LED (green) |
| PD3 | EXTI3 | MT8870 StD interrupt |
| PD4–PD7 | GPIO in | MT8870 Q1–Q4 DTMF data |
| PD8 | USART2_TX | SIM7600 AT commands |
| PD9 | USART2_RX | SIM7600 AT commands |

---

## License

MIT License — see [LICENSE](LICENSE)

## Author

**Adnan Anwar Awan**
Electrical Engineer — Embedded Systems | Precision Analog | RF Sensor Design
GitHub: [@AdnanAnwarAwan](https://github.com/AdnanAnwarAwan)
