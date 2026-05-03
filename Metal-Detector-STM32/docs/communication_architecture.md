# Communication Architecture — Dual-Link Cellular

## Design Problem

A single 4G data link cannot serve both control and video simultaneously:
- Video stream consumes 1–4 Mbps → saturates link → control commands delayed
- Delayed control over a moving robot in hazardous terrain is dangerous

## Solution — Two Completely Independent Cellular Paths

```
Path A (Control):   GSM voice call → DTMF tones → MT8870 decoder → STM32
Path B (Video):     4G IP camera → cloud server → operator browser
Path C (Alerts):    SIM7600 SMS → operator phone (detection events)
Path D (Telemetry): SIM7600 HTTP → Firebase (GPS, battery, signal every 5s)
```

## Path A — GSM Voice DTMF Control

```
Operator phone
    │ GSM voice call to robot SIM
    ▼
SIM7600 module (receives call)
    │ 3.5mm audio out → shielded cable → MT8870 input
    ▼
MT8870 DTMF decoder
    │ StD rising edge → STM32 EXTI3 interrupt
    │ Q1–Q4 binary → STM32 PD4–PD7
    ▼
STM32 ISR processes command within 100µs
```

**Latency:** 150–300ms (GSM voice channel)
**Reliability:** Dedicated voice channel, completely unaffected by data congestion

## Path B — 4G LTE FPV Video

```
4G IP Camera (own SIM card, independent of SIM7600)
    │ MJPEG/H.264 stream over 4G data
    ▼
Cloud relay server (or direct P2P)
    │
    ▼
Operator browser/app (1–2 second lag — acceptable for slow terrain robot)
```

**Bandwidth:** 1–4 Mbps (720p video)
**Independence:** Camera failure does not affect robot control

## DTMF Command Map (MT8870 → STM32)

| Key | Q4:Q3:Q2:Q1 | Binary | Command |
|---|---|---|---|
| 2 | 0:0:1:0 | 2 | Forward (500ms burst) |
| 4 | 0:1:0:0 | 4 | Turn Left (500ms) |
| 5 | 0:1:0:1 | 5 | Stop all motors |
| 6 | 0:1:1:0 | 6 | Turn Right (500ms) |
| 8 | 1:0:0:0 | 8 | Backward (500ms) |
| 1 | 0:0:0:1 | 1 | Increase sensitivity (+10) |
| 3 | 0:0:1:1 | 3 | Decrease sensitivity (-10) |
| 7 | 0:1:1:1 | 7 | Camera tilt up |
| 9 | 1:0:0:1 | 9 | Camera tilt down |
| 0 | 1:0:1:0 | 10 | Request GPS SMS |
| * | 1:0:1:1 | 11 | Reset ground balance |
| # | 1:1:0:0 | 12 | Emergency stop |

## Step-Control Algorithm (Anti-Over-Steering)

The 4G camera feed has 1–2s lag. If the robot moves continuously, the operator
is always steering blind into the future. Solution:

```
Each DTMF keypress → exactly 500ms movement → automatic stop
Operator must re-press key to continue movement
Effect: maximum 500ms of unseen travel per command
```

## SMS Alert Format

```
METAL DETECTED #3
Lat: 33.684422  Lon: 73.047882
Signal strength: HIGH (287 counts)
Battery: 11.4V
```

## Firebase Telemetry Schema

```json
{
  "telemetry": {
    "battery_v": 11.4,
    "lat": 33.684422,
    "lon": 73.047882,
    "detection_count": 3,
    "pi_threshold": 150,
    "signal_dbm": -72,
    "mode": "SCANNING"
  },
  "detections": {
    "001": {
      "lat": 33.684422,
      "lon": 73.047882,
      "signal_strength": 287,
      "timestamp": 1746230400
    }
  }
}
```
