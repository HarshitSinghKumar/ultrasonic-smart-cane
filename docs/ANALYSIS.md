# Technical Analysis — Ultrasonic Smart Cane (B2B ESDI 08)

This document provides an engineering analysis of the firmware ([`ultrasonic_smart_cane.ino`](../src/ultrasonic_smart_cane/ultrasonic_smart_cane.ino)), circuit design ([`Object Detection Pin Diagram.pdf`](../Object%20Detection%20Pin%20Diagram.pdf), [`Object Detection Schematic.png`](../Object%20Detection%20Schematic.png)), and system specifications ([`Obstacle detection report.pdf`](../Obstacle%20detection%20report.pdf)).

---

## 1. Firmware Architecture & Execution Flow

The firmware runs a single-threaded polling loop on an **Arduino Uno R3 (ATmega328P @ 16 MHz)**:

```text
setup()
  ├─ Serial.begin(9600)
  ├─ Configure TRIG pins (D5, D9, D3) as OUTPUT
  ├─ Configure ECHO pins (D6, D10, D11) as INPUT
  └─ Configure BUZZpin (A0) as OUTPUT, set LOW (analogWrite(A0, 0))

loop()
  ├─ distanceF = getDistance(D5, D6)
  ├─ distanceR = getDistance(D9, D10)
  ├─ distanceL = getDistance(D3, D11)
  ├─ nearestDistance = min(min(distanceF, distanceR), distanceL)
  ├─ Print Front, Right, Left, Nearest over Serial @ 9600 baud
  └─ If nearestDistance <= 300 cm:
       ├─ Select (amp, dly) from 6 proximity tiers
       └─ getDirection() -> 1, 2, or 3 buzzer bursts via setFreq()
     Else:
       └─ analogWrite(A0, 0)
```

### 1.1 Ultrasonic Timing & Math (`getDistance`)
- **Trigger Pulse:** `2 µs LOW` → `10 µs HIGH` → `LOW`, matching the HC-SR04 datasheet trigger specification (`>= 10 µs` pulse).
- **Timeout:** `pulseIn(echopin, HIGH, 30000)` waits up to `30,000 µs` (`30 ms`).
  - Maximum measurable distance before timeout at `0.0343 cm/µs`:
    $$\frac{30000 \times 0.0343}{2} = 514.5\text{ cm}$$
  - If `pulseIn()` returns `0` (timeout / out-of-range), `getDistance()` returns `999` cm so it will not trigger the `<= 300 cm` threshold or win `min()`.
- **Speed of Sound:** Uses `0.0343 cm/µs` (approx. `343 m/s` at `20 °C`). Across the specified `0 °C – 60 °C` operating range, speed of sound varies from `~331.3 m/s` (`0 °C`) to `~366.0 m/s` (`60 °C`), introducing roughly `±3.5%` to `+6.7%` uncompensated distance variance (~`±10–20 cm` at `3 m`)—acceptable for obstacle warning tiers of `50 cm` width.

---

## 2. Timing, Latency & Responsiveness Analysis

### 2.1 Sensor Polling Cycle Time
Each `loop()` iteration samples 3 sensors sequentially plus Serial print overhead:
- **Best case (close obstacles, e.g., `50 cm` each):** `3 × ~2.9 ms ≈ 8.7 ms` sensor time + `~35 ms` Serial output (`~35–40 chars` @ `9600 baud`, ~`1.04 ms/char`, buffered up to `64 bytes` hardware TX buffer).
- **Worst case (no obstacles / all 3 time out at `30 ms`):** `3 × 30 ms = 90 ms` before `nearestDistance` is evaluated.
- **Implication for `30 ms` NFR:** The report specifies a non-functional requirement of triggering within `30 ms` at `3 m`. At `3 m` on a single sensor (`~17.5 ms` echo), if the other two sensors are clear (`30 ms` timeout each), total acquisition time is `~77.5 ms`. Lowering the `pulseIn()` timeout to `19,000 µs` (`~326 cm` max range) reduces worst-case 3-sensor clear-sky polling from `90 ms` to `57 ms`.

### 2.2 Blocking Alert Duration (`setFreq` & `getDirection`)
Each `setFreq(amp, dly)` call executes two `delay(dly)` calls (`2 × dly` total duration). Combined with `100 ms` inter-burst pauses in `getDirection()`:

| Tier (`cm`) | `dly` (`ms`) | Front (1 burst) | Left (2 bursts + 100 ms) | Right (3 bursts + 200 ms) |
| :--- | :---: | :---: | :---: | :---: |
| `<= 50` | `50` | `100 ms` | `300 ms` | `500 ms` |
| `51 – 100` | `100` | `200 ms` | `500 ms` | `800 ms` |
| `101 – 150` | `150` | `300 ms` | `700 ms` | `1100 ms` |
| `151 – 200` | `250` | `500 ms` | `1100 ms` | `1700 ms` |
| `201 – 250` | `350` | `700 ms` | `1500 ms` | `2300 ms` |
| `251 – 300` | `450` | `900 ms` | `1900 ms` | `2900 ms` |

Because `delay()` blocks execution, a sudden close-range hazard appearing right after a `251–300 cm` Right alert begins will wait up to `~2.9 s` before the next sensor read. Refactoring to a `millis()`-based state machine eliminates this blocking window.

---

## 3. Hardware & Pinout Review

### 3.1 `analogWrite(A0, amp)` Behavior on ATmega328P
- **Observation:** On the Arduino Uno R3, hardware PWM timers only drive digital pins **`D3, D5, D6, D9, D10, D11`**. Pin **`A0`** (`PC0`) does not have a hardware PWM channel.
- **What `analogWrite(A0, amp)` actually does:** In Arduino AVR core (`wiring_analog.c`), calling `analogWrite()` on a non-PWM pin falls back to `digitalWrite(pin, val < 128 ? LOW : HIGH)`.
- **Why the current tiers still work:** The firmware passes `amp` values `255, 230, 205, 180, 155, 130`—every single value is `>= 128`, so `A0` reliably switches `HIGH` during the ON phase and `LOW` during `analogWrite(A0, 0)`.
- **Active vs. Passive Buzzer Note:**
  - An **active piezo buzzer** (internal oscillator) sounds cleanly whenever `A0` is driven `HIGH`.
  - A **passive piezo buzzer** (as listed in the report BOM) normally requires an AC square wave (e.g., via `tone(BUZZpin, frequency)`) to produce sustained tones rather than single clicks on rising/falling edges. In Tinkercad/Wokwi, `tone()` or moving the buzzer to a PWM pin (and freeing a PWM pin from an HC-SR04 `TRIG`/`ECHO`, which only need standard digital pins like `D2, D4, D7, D8, D12, D13`) allows true pitch/volume control.

### 3.2 Ultrasonic Crosstalk & Tie-Breaking
- **Sequential Triggering:** Triggering Front → Right → Left sequentially prevents simultaneous ultrasonic pulses. However, if a late multi-path echo from one sensor bounces back `5–15 ms` after `pulseIn()` returns, it could overlap the next sensor if both face reflective surfaces. Adding a `10–20 ms` quiet interval between sensors (or alternating Left/Right before Front) improves noise immunity in indoor corridors.
- **Tie-Breaking:** In `getDirection()`:
  ```cpp
  if (nearest == distanceF) ...
  else if (nearest == distanceL) ...
  else ...
  ```
  If two sensors measure identical float distances (e.g., both `999`—though guarded by `nearestDistance <= 300`—or both at exact simulation values), priority resolves as **Front > Left > Right**.

### 3.3 Functional Requirement Gap: Haptic Vibration Output
- The report's Functional Requirements (page 1) mention generating *"3 different vibrations based on the nearest obstacle direction"*, while the implemented circuit and Future Work section (page 14) use a single piezo buzzer and list **Haptic Interface Integration** (mini vibration motor drivers) as future work.
- Three unused PWM pins (`D3, D5, D6, D9, D10, D11` are currently occupied by the 3 HC-SR04 sensors; moving the HC-SR04s to `D2, D4, D7, D8, D12, D13` frees **all 6 hardware PWM pins** for 3 vibration motors + a PWM/tone buzzer).

---

## 4. Summary of Recommended Next-Version Enhancements

1. **Reassign HC-SR04s to non-PWM digital pins (`D2, D4, D7, D8, D12, D13`)** to free `D3, D5, D6, D9, D10, D11` for hardware PWM / vibration motors.
2. **Use `tone()` for passive piezo buzzers** (e.g., mapping proximity tiers to pitch `500 Hz – 2500 Hz`) or explicitly specify an active buzzer in the BOM.
3. **Adopt a non-blocking `millis()` state machine** for alert bursts so sensor sampling remains continuous (`< 30–60 ms` update cycle).
4. **Add median/moving-average filtering** (3-sample window) to reject occasional single-frame ultrasonic spikes.
