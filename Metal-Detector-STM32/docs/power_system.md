# Power System Design

## Four-Rail Architecture

The original design used a single LiPo rail causing two critical problems:
1. SIM7600 2A TX bursts causing STM32 brownout resets
2. DC motor switching noise appearing as "motor lines" on camera video

Solution: Four completely isolated power rails.

```
LiPo 3S (11.1V / 5000mAh)
    │
    ├── Rail 1: BTS7960 H-bridges (direct battery, 11.1V)
    │           4× DC gear motors — high current, fully isolated
    │
    ├── Rail 2: LM2596 → 5V / 3A  (STM32 logic)
    │           ├── 2200µF bulk cap  (holds through transients)
    │           ├── STM32F407 (3.3V via onboard LDO)
    │           ├── GPS NEO-M8N
    │           ├── MT8870 DTMF decoder
    │           └── OLED, LEDs, buzzer
    │
    ├── Rail 3: LM2596 → 4V / 3A  (SIM7600 dedicated)
    │           ├── 2200µF + 100µF tantalum  (GSM TX burst buffer)
    │           └── SIM7600 only
    │               (2A peak during GSM transmission — isolated!)
    │
    └── Rail 4: LM2596 → 12V / 1A  (Camera isolated)
                ├── π-filter: 100µH + 470µF + 100µH
                └── 4G IP Camera
                    (motor noise π-filtered → clean video)
```

## Power Budget

| Component | Rail | Avg current | Peak current |
|---|---|---|---|
| STM32F407 | 5V logic | 120 mA | 250 mA |
| GPS NEO-M8N | 5V logic | 25 mA | 35 mA |
| MT8870 + OLED | 5V logic | 50 mA | 80 mA |
| SIM7600 | 4V dedicated | 200 mA | 2000 mA (TX) |
| 4× DC motors | 11.1V direct | 2000 mA | 12000 mA (stall) |
| 4G Camera | 12V isolated | 300 mA | 500 mA |
| **Total** | | **~2.7A avg** | **~15A peak** |

## SIM7600 Brownout — Root Cause and Fix

Original Arduino design: SIM800L shared 5V rail with Arduino.
During GSM TX burst: SIM800L draws 2A for 577µs (TDMA slot).
LM2596 cannot respond in 577µs → voltage drops → Arduino resets.

Fix:
- Dedicated LM2596 for SIM7600 only
- 2200µF electrolytic + 100µF tantalum on SIM7600 rail
- Hold-up calculation: C×ΔV/I = 0.0022×0.5/2 = 0.55ms ✅ covers burst

## Camera "Motor Lines" — Root Cause and Fix

DC motor PWM generates broadband conducted noise on battery rail.
Camera power supply inadequately filtered → noise appears on video as
horizontal lines synced to motor PWM frequency.

Fix:
- Dedicated LM2596 switching regulator for camera
- π-filter (100µH + 470µF + 100µH) between LM2596 and camera
- Attenuation at 25kHz motor PWM: >40dB

## Battery Monitoring (STM32 ADC1_IN1)

```
Voltage divider: R1=100kΩ, R2=33kΩ
Vbatt_max = 12.6V (fully charged 3S LiPo)
Vadc_max  = 12.6 × 33/133 = 3.13V ✅ (within 3.3V ADC reference)

Thresholds:
  > 11.4V  Green LED — good
  10.8V    Yellow warning SMS
  10.2V    Red alert SMS + reduce speed to save current
   9.9V    Emergency stop + SMS — protect LiPo from over-discharge
```
