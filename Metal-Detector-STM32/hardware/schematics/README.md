# Schematics

## PI Sensor Front-End

```
STM32 PA8 (TIM1_CH1)
    │
   100Ω gate resistor
    │
   IRF9640 P-MOSFET
   Source ──── +12V
   Drain  ──── Search coil top (25cm, 300µH)
               │
               ├── 1N4148 (anode→coil, cathode→+5V)  ← clamp up
               ├── 1N4148 (anode→GND,  cathode→coil)  ← clamp down
               │
              150Ω damping resistor ──── GND
               │
              TL072 Stage 1  gain=100×  (Vfb=10k, Rin=100R)
               │
              HPF:  R=10kΩ, C=100pF → fc = 159kHz
              (attenuates GSM 900/1800MHz by >60dB)
               │
              TL072 Stage 2  gain=10×  (total chain = 1000×)
               │
              PA0 — STM32 ADC1_IN0
```

## MT8870 DTMF Decoder Connection

```
SIM7600 speaker output (3.5mm audio tap)
    │ shielded aux cable
    ▼
MT8870 IN+ (pin 2) ── 10kΩ ── +5V
MT8870 IN- (pin 3) ── GND
MT8870 Vref (pin 12) ── 100nF ── GND
MT8870 StD (pin 15) ── PD3 (EXTI3 interrupt)
MT8870 Q1 (pin 11) ── PD4
MT8870 Q2 (pin 12) ── PD5
MT8870 Q3 (pin 13) ── PD6
MT8870 Q4 (pin 14) ── PD7
```

## Battery Monitor

```
LiPo+ ── 100kΩ ──┬── 33kΩ ── GND
                  │
                PA1 (ADC1_IN1)
Vbatt_max = 12.6V → Vadc = 12.6 × 33/133 = 3.13V ✅
```

## Complete Pin Map

| STM32 Pin | Function | Connected to |
|---|---|---|
| PA0 | ADC1_IN0 | TL072 Stage 2 output |
| PA1 | ADC1_IN1 | Battery voltage divider |
| PA8 | TIM1_CH1 | IRF9640 gate (100Ω) |
| PA9 | USART1_TX | Debug UART / HC-05 RX |
| PA10 | USART1_RX | HC-05 TX |
| PB3 | SPI1_SCK | SD card CLK |
| PB4 | SPI1_MISO | SD card DO |
| PB5 | SPI1_MOSI | SD card DI |
| PB6 | I2C1_SCL | OLED SSD1306 |
| PB7 | I2C1_SDA | OLED SSD1306 |
| PC6 | TIM3_CH1 | BTS7960 Left RPWM |
| PC7 | TIM3_CH2 | BTS7960 Left LPWM |
| PC8 | TIM3_CH3 | BTS7960 Right RPWM |
| PC9 | TIM3_CH4 | BTS7960 Right LPWM |
| PC10 | USART3_TX | GPS NEO-M8N RX |
| PC11 | USART3_RX | GPS NEO-M8N TX |
| PD0 | GPIO out | Buzzer (active high) |
| PD1 | GPIO out | Detection LED red |
| PD2 | GPIO out | Status LED green |
| PD3 | EXTI3 | MT8870 StD |
| PD4–7 | GPIO in | MT8870 Q1–Q4 |
| PD8 | USART2_TX | SIM7600 RX |
| PD9 | USART2_RX | SIM7600 TX |
