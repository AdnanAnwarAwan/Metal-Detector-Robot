# Test & Validation Procedure

## Equipment Required
- Digital multimeter (DMM)
- Oscilloscope ≥100MHz, 2 channel
- Known metal targets: coin, steel ring, steel plate 150mm
- Tape measure
- Android phone (operator GCS)
- Second SIM card (for robot SIM7600)
- Bag of mineralised soil (red clay or wet soil)

---

## Step 1 — Power Rail Verification
- [ ] Apply fully charged LiPo (12.6V)
- [ ] Rail 2 (5V logic): **4.75–5.25V** ✅
- [ ] Rail 3 (4V SIM7600): **3.8–4.2V** ✅
- [ ] Rail 4 (12V camera): **11.8–12.2V** ✅
- [ ] STM32 boots — USART1 debug shows startup banner ✅
- [ ] No brownout resets during BTS7960 motor stall test ✅

## Step 2 — PI Pulse Verification (Oscilloscope)
- [ ] CH1 on PA8 (TIM1_CH1): **100Hz, 50µs width** ✅
- [ ] CH2 on IRF9640 drain: back-EMF spike visible after pulse ✅
- [ ] CH2 on TL072 Stage 2 output: decay tail visible, 5–20µs duration ✅
- [ ] ADC sampling window begins at 60µs after pulse start ✅

## Step 3 — Bench Metal Detection Test
- [ ] Coil in air, 60 seconds — zero false triggers ✅
- [ ] 50mm steel plate at 5cm — detection ✅
- [ ] 50mm steel plate at 10cm — detection ✅
- [ ] Coin at 5cm — detection ✅
- [ ] Coin at 15cm — detection ✅

## Step 4 — Ground Balance (Kalman) Validation
- [ ] Coil on dry sand — zero false positives for 30s ✅
- [ ] Coil on wet mineralised clay — false positives settle within **3 cycles (30ms)** ✅
- [ ] Move coil rapidly dry→wet→dry — false positive window < 30ms ✅
- [ ] Bury coin 10cm in mineralised soil — detected ✅ (Kalman distinguishes target from soil)
- [ ] Press DTMF * — manual ground balance reset — Kalman reseeds ✅

## Step 5 — EMI Rejection Test
- [ ] SIM7600 making active GSM call (maximum TX power)
- [ ] PI sensor running simultaneously — zero false positives ✅
- [ ] BTS7960 motors at full PWM — zero false positives from motor noise ✅
- [ ] All three noise sources active simultaneously — sensor clean ✅

## Step 6 — DTMF Command Test
- [ ] Call robot SIM from operator phone
- [ ] Key 2 — Forward 500ms then stops ✅
- [ ] Key 4 — Left 500ms ✅
- [ ] Key 5 — Stop ✅
- [ ] Key 6 — Right 500ms ✅
- [ ] Key 8 — Backward 500ms ✅
- [ ] Key # — Emergency stop ✅
- [ ] MT8870 StD interrupt only fires on valid DTMF — no ghost commands ✅

## Step 7 — SMS and Firebase Alert Test
- [ ] Trigger detection (lower threshold temporarily)
- [ ] SMS received on operator phone within **10 seconds** ✅
- [ ] SMS contains GPS coordinates ✅
- [ ] Firebase dashboard shows new detection marker ✅
- [ ] SD card CSV log contains new entry ✅

## Step 8 — GPS Logging Test
- [ ] Cold start GPS fix acquired within 60 seconds ✅
- [ ] Drive robot 20m — GPS track logged to SD card ✅
- [ ] Detection event — GPS coordinate in CSV matches physical location ±5m ✅

## Step 9 — Battery Life Test
- [ ] Start fully charged (12.6V)
- [ ] Run: drive + PI scan + GSM call + camera
- [ ] Time to 10.8V (warning): **>60 min** ✅
- [ ] Time to 9.9V (cutoff): **>90 min** ✅
- [ ] Battery cutoff SMS received by operator ✅

## Step 10 — Full Mission Simulation
- [ ] Bury 3 coins at 8cm depth, 3m apart
- [ ] Operator navigates robot over buried area via DTMF only (no Wi-Fi)
- [ ] All 3 coins detected ✅
- [ ] 3 SMS alerts received with GPS coordinates ✅
- [ ] CSV log contains 3 entries with correct coordinates ✅
- [ ] Zero false positives during full mission ✅
- [ ] Zero Arduino resets, watchdog triggers, or fault conditions ✅
