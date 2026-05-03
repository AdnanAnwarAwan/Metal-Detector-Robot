# PCB Design Notes

## Board Overview

- Size: 120 × 100mm (fits standard robot chassis mounting plate)
- Layers: 4 (Top signal, GND plane, PWR plane, Bottom power)
- Copper weight: 2oz top/bottom, 1oz inner
- Conformal coat recommended (outdoor/field deployment)

## Critical Layout Rules

### 1. PI Analog Section — Completely Isolated Island

The TL072 op-amp and HPF components must be on a separate PCB ground island:
- Surround with ground guard ring connected to analog GND only
- Zero digital traces crossing this island
- ADC input trace (PA0) — keep under 20mm, add ground shield trace each side
- Physical separation from SIM7600 and motor drivers: minimum 40mm

### 2. Coil Connection

- Use shielded twisted pair from coil to PCB entry point
- Shield connected to PCB GND at PCB end only (not at coil end)
- Enter PCB at edge nearest to TL072 stage — minimise unshielded trace length
- Add ferrite bead on coil wire at PCB entry point

### 3. SIM7600 Placement

- Mount SIM7600 at rear edge of robot chassis
- Antenna connector at board edge — no metal nearby
- GSM antenna at least 150mm from ESP32/camera Wi-Fi antenna
- SIM7600 ground pour: 2mm+ trace to battery negative (2A burst return path)

### 4. Motor Driver (BTS7960) Placement

- Bottom layer only — directly above chassis mounting points
- Thermal vias to chassis ground plane
- Motor wires exit board at edge closest to motors
- 100nF ceramic snubber caps soldered directly across motor terminals

### 5. Power Rail Routing

```
Battery+ ──thick trace──► BTS7960 RPWM/LPWM power input
Battery+ ──thick trace──► BUCK1 (5V logic)
Battery+ ──thick trace──► BUCK2 (4V SIM7600)
Battery+ ──thick trace──► BUCK3 (12V camera)
```
Each rail isolated — no shared return paths until battery negative.

### 6. Ground Strategy

- L2 (inner) = solid, unbroken digital ground plane
- Analog GND island on top layer, connected to digital GND at single star point
- Motor return current: direct trace to battery negative (never through logic GND)
- SIM7600 return: separate trace to battery negative

## Test Points (Required)

| TP | Signal | Use |
|---|---|---|
| TP1 | PA8 — PI pulse | Verify 100Hz / 50µs on oscilloscope |
| TP2 | TL072 Stage 2 out | Verify decay tail waveform |
| TP3 | 5V logic rail | Power-on check |
| TP4 | 4V SIM7600 rail | Brownout check during TX |
| TP5 | PA0 — ADC in | Verify signal level |
| TP6 | GND | Ground reference |
