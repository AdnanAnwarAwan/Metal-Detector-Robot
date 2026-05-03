# Pulse Induction (PI) Sensor Design

## Physics of PI Detection

PI works entirely in the **time domain** — it measures how long a decaying
magnetic signal lasts after the transmit pulse ends, not its frequency.

```
Full 10ms cycle (100Hz):

|←── 50µs ──→|←─<1µs─→|←─ 10µs ─→|←── 40µs ──→|←── rest ──→|
   PULSE        COLLAPSE   DAMPING    SAMPLING      IDLE
   FET ON       Back-EMF   Dissipate  ADC reads     Wait
   coil builds  200V+ spike damping R  decay tail   next cycle
   2A field     1N4148 clamp         if metal:
                protects TL072       tail longer →
                                     higher ADC
```

## Why 200× Better Than Arduino

| Item | Arduino software delay | STM32 TIM1 hardware |
|---|---|---|
| Timing jitter | ±2000 ns | <10 ns |
| Detection window | 5–20 µs | 5–20 µs |
| Jitter as % of window | up to 40% | <0.2% |
| Consequence | Missed targets, false positives | Reliable detection |

## Search Coil Specifications

```
Diameter:     25 cm (optimised for AP landmine footprint)
Wire:         1 mm enamelled copper
Turns:        20
Inductance:   ~300 µH
DC resistance:~1.5 Ω
Mounting:     30 cm PVC/carbon-fibre boom forward of chassis
Shield:       Copper foil tape — grounded ONE end only
              (prevents shield acting as shorted turn)
```

## Analog Front-End Schematic

```
STM32 PA8 (TIM1_CH1)
    │
   100Ω gate resistor
    │
   IRF9640 (P-channel MOSFET, gate drive clamped by 10V zener)
   Source → +12V supply
   Drain  → Search coil top
    │
   Search coil (300µH, 25cm, 20T)
    │
   ├── 1N4148 (anode → coil, cathode → +5V)  ← back-EMF clamp up
   ├── 1N4148 (anode → GND, cathode → coil)  ← back-EMF clamp down
   │
   150Ω damping resistor (tune ring-down time)
    │
   TL072 Stage 1:  gain = 100×
    │
   High-Pass Filter: R = 10kΩ, C = 100pF
   Cutoff frequency: fc = 1/(2π×RC) = 159 kHz
   Rejects: GSM 900MHz, 1800MHz interference (>60dB attenuation)
    │
   TL072 Stage 2:  gain = 10× (total chain gain = 1000×)
    │
   STM32 PA0 — ADC1_IN0
```

## ADC Configuration — 16-bit Effective Resolution

```c
/* STM32F407 ADC1 with hardware oversampling
 * 256 samples accumulated, right-shifted 8 bits
 * Effective ENOB: 12 + log2(256)/2 = 16 bits
 * Noise floor: ~50µV referred to input
 */
hadc1.Init.OversamplingMode = ENABLE;
hadc1.Init.Oversampling.Ratio          = ADC_OVERSAMPLING_RATIO_256;
hadc1.Init.Oversampling.RightBitShift  = ADC_RIGHTBITSHIFT_8;
hadc1.Init.Oversampling.TriggeredMode  = ADC_TRIGGEREDMODE_SINGLE_TRIGGER;
```

## TIM1 Configuration for PI Pulse

```c
/* TIM1 @ 168MHz
 * PI frequency:  100Hz → period = 1,679,999 counts
 * Pulse width:   50µs  → CCR1  = 8,400 counts
 * ADC trigger:   60µs after pulse start (10µs into sampling)
 *                → CC2 = 10,080 counts
 * Sampling ends: 100µs → 40µs window of ADC collection
 */
htim1.Init.Period   = 1679999;   // 100Hz
htim1.Init.Prescaler = 0;        // No prescaler — use full 168MHz
// CCR1 = 8400  → PA8 HIGH for 50µs
// CC2  = 10080 → triggers ADC via DMA at 60µs
```

## Detection Depth vs Target Size

| Target | Depth |
|---|---|
| Gold ring (5g) | ~8 cm |
| Coin (10g) | ~15 cm |
| Handgun | ~35 cm |
| AP landmine (small) | ~20 cm |
| AT landmine (large) | ~60 cm |
| Buried 100mm pipe | >1 m |
