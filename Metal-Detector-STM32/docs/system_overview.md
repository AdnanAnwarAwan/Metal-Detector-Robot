# System Overview

## Mission Profiles

This robot is designed for three primary missions:

**1. Landmine Detection (primary)**
Post-conflict demining — operator controls robot from safe distance via GSM.
Every detection is GPS-tagged and logged, building a minefield map.

**2. Buried Utility Survey**
Detecting underground pipes, cables, and conduits before excavation.
Slow systematic scan pattern, GPS-tagged detections uploaded to GIS.

**3. Security Screening**
Vehicle undercarriage and perimeter search. Robot navigates under vehicles
and around perimeters scanning for concealed metal objects.

## Industrial Upgrade Philosophy

The original Arduino Mega design proved the concept but had three fundamental
limitations that prevented real-world deployment:

### Limitation 1: PI Timing Jitter
Arduino `delayMicroseconds()` has ±2µs of jitter from interrupt interference.
The PI detection window is only 5–20µs wide.
→ Result: missed targets and false positives on any soil other than dry sand.
→ Fix: STM32 TIM1 hardware timer with <10ns jitter.

### Limitation 2: No Ground Balance
The 10-second background subtraction is too slow for a moving robot.
→ Result: constant false positives when crossing soil boundaries.
→ Fix: Adaptive Kalman filter running every 10ms cycle.

### Limitation 3: Power Domain Mixing
SIM800L and Arduino on same 5V rail → GSM TX resets Arduino.
→ Result: robot freezes mid-operation when sending SMS.
→ Fix: Dedicated isolated rail for SIM7600.

## GPS Detection Mapping

Every detection event is stored as:
```csv
detection_id, timestamp, latitude, longitude, signal_strength, battery_v
001, 2026-05-03T10:14:22Z, 33.684422, 73.047882, 287, 11.4
002, 2026-05-03T10:16:45Z, 33.684511, 73.047901, 312, 11.3
```

This CSV is written to SD card and simultaneously uploaded to Firebase,
where it can be overlaid on a Google Maps view in the operator dashboard.
