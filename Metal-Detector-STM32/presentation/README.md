# Presentation

Original presentation included:
`GSM-Controlled_Metal_Detector_Robotic_Vehicle_.pptx`

## Industrial Upgrade Topics (documented in this repo)

| Topic | Original | Upgraded |
|---|---|---|
| MCU | Arduino Mega 2560 | STM32F407VGT6 @ 168MHz |
| PI timing | Software delay ±2µs | TIM1 hardware <10ns |
| ADC | 10-bit | 16-bit effective (256× oversample) |
| Ground balance | 10s background subtraction | Adaptive Kalman filter |
| GSM module | SIM800L (2G) | SIM7600 (4G LTE) |
| Motor driver | L298N (2A) | BTS7960 (43A) |
| Power rails | Single shared | Four isolated rails |
| Detection alert | Serial print | SMS + buzzer + Firebase |
| Telemetry | None | GPS + battery + signal → Firebase |
| Detection logging | None | GPS-tagged CSV on SD card |
| Safety | None | IWDG hardware watchdog |
