# Ultrasonic Smart Cane — Multi-Directional Obstacle Detection

[![Platform](https://img.shields.io/badge/Platform-Arduino%20Uno%20(ATmega328P)-00979D?logo=arduino&logoColor=white)](https://www.arduino.cc/)
[![Sensors](https://img.shields.io/badge/Sensors-3x%20HC--SR04%20Ultrasonic-blue)](#hardware-architecture)
[![Simulation](https://img.shields.io/badge/Simulation-Wokwi%20%7C%20Tinkercad-green)](#simulation--verification)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

A portable, microcontroller-based assistive obstacle detection system designed to enhance situational awareness and independent navigation for visually impaired users. Using three **HC-SR04** ultrasonic sensors mounted for **Front**, **Left**, and **Right** spatial coverage and an **Arduino Uno R3**, the system detects obstacles up to **3 meters (300 cm)** and encodes both **proximity** (beep cadence) and **direction** (pulse count) via a piezo buzzer.

> **Project ID:** B2B ESDI 08 - Obstacle detection  
> **Author:** Harshit Kumar Singh — Vellore Institute of Technology (VIT Chennai)  
> **Program:** Maven Silicon VLSI Training Services

---

## Table of Contents

- [Features](#features)
- [Repository Structure](#repository-structure)
- [Hardware Architecture](#hardware-architecture)
- [Pin Mapping](#pin-mapping)
- [How It Works](#how-it-works)
- [Simulation & Verification](#simulation--verification)
- [Getting Started](#getting-started)
- [Technical Analysis & Findings](#technical-analysis--findings)
- [Future Improvements](#future-improvements)
- [License](#license)

---

## Features

- **3-Directional Spatial Scanning:** Continuously polls **Front**, **Right**, and **Left** ultrasonic sensors sequentially.
- **3-Meter Safety Envelope:** Monitors obstacles within `<= 300 cm` and remains silent beyond `300 cm` (or on `30 ms` echo timeout, returning `999 cm`).
- **Proximity-Scaled Alert Speed:** Six distance tiers (`<= 50` to `<= 300 cm`) dynamically tighten the beep interval from `450 ms` down to `50 ms` as an obstacle gets closer.
- **Directional Auditory Encoding:** Distinguishes which side holds the nearest threat using distinct burst patterns:
  - **Front:** `1` pulse
  - **Left:** `2` pulses (`100 ms` gap)
  - **Right:** `3` pulses (`100 ms` gap)
- **Live Telemetry:** Streams per-sensor distances and nearest obstacle distance over Serial (`9600` baud).

---

## Repository Structure

```text
.
├── src/
│   └── ultrasonic_smart_cane/
│       └── ultrasonic_smart_cane.ino   # Main Arduino Uno firmware
├── docs/
│   └── ANALYSIS.md                     # Detailed firmware, timing & hardware analysis
├── Object Detection Pin Diagram.pdf    # Tinkercad electrical schematic (PDF)
├── Object Detection Schematic.png      # Tinkercad breadboard wiring diagram
├── Obstacle detection report.pdf       # Full 14-page project & testing report
├── .gitignore
├── LICENSE
└── README.md
```

---

## Hardware Architecture

![Object Detection Breadboard Schematic](Object%20Detection%20Schematic.png)

### Bill of Materials

| S. No. | Component | Quantity | Purpose |
| :--- | :--- | :---: | :--- |
| 1 | Arduino Uno R3 (ATmega328P) | 1 | Core controller (16 MHz, 5V logic) |
| 2 | HC-SR04 Ultrasonic Sensor | 3 | Distance measurement (Front, Right, Left) |
| 3 | Piezo Buzzer | 1 | Auditory proximity and direction alert |
| 4 | Breadboard | 1 | Prototype circuit assembly |
| 5 | Jumper Wires | 20–30 | Interconnect wiring |
| 6 | USB A-to-B Cable | 1 | Firmware upload, 5V power, and Serial telemetry |

---

## Pin Mapping

| Peripheral | Direction / Role | Module Pin | Arduino Uno Pin | Mode |
| :--- | :--- | :--- | :--- | :--- |
| **Sensor 1 (`DIST1`)** | Front | `TRIG` | `D5` | `OUTPUT` |
| **Sensor 1 (`DIST1`)** | Front | `ECHO` | `D6` | `INPUT` |
| **Sensor 2 (`DIST2`)** | Right | `TRIG` | `D9` | `OUTPUT` |
| **Sensor 2 (`DIST2`)** | Right | `ECHO` | `D10` | `INPUT` |
| **Sensor 3 (`DIST3`)** | Left | `TRIG` | `D3` | `OUTPUT` |
| **Sensor 3 (`DIST3`)** | Left | `ECHO` | `D11` | `INPUT` |
| **Piezo Buzzer** | Alert Actuator | `+` | `A0` | `OUTPUT` |
| **All Modules** | Common Power / Ground | `VCC` / `GND` | `5V` / `GND` | Power |

---

## How It Works

### 1. Distance Acquisition (`getDistance`)
Each HC-SR04 sensor is triggered with a `2 µs` `LOW` settle pulse followed by a `10 µs` `HIGH` trigger pulse. `pulseIn(echopin, HIGH, 30000)` measures the echo pulse width with a `30 ms` timeout:
- If `duration == 0` (no echo within `30 ms`), the function returns `999` cm.
- Otherwise, distance in centimeters is computed using the speed of sound (`0.0343 cm/µs`):

$$\text{Distance (cm)} = \frac{\text{Duration (µs)} \times 0.0343}{2.0}$$

### 2. Proximity Threshold Tiers (`loop`)
The firmware computes `nearestDistance = min(min(distanceF, distanceR), distanceL)` and maps it to six alert tiers:

| Nearest Distance (`cm`) | `amp` Argument | Half-Period Delay (`dly`) | Alert Behavior |
| :--- | :---: | :---: | :--- |
| `<= 50` | `255` | `50 ms` | Fastest urgent alert |
| `51 – 100` | `230` | `100 ms` | Very fast alert |
| `101 – 150` | `205` | `150 ms` | Fast alert |
| `151 – 200` | `180` | `250 ms` | Medium alert |
| `201 – 250` | `155` | `350 ms` | Slow alert |
| `251 – 300` | `130` | `450 ms` | Slowest boundary alert |
| `> 300` | `0` | — | Silent (`analogWrite(A0, 0)`) |

### 3. Directional Encoding (`getDirection`)
Once an obstacle is within `300 cm`, `getDirection()` identifies which sensor matches `nearest` (tie-break priority: **Front → Left → Right**) and triggers `setFreq(amp, dly)`:

| Nearest Obstacle | Pattern | Description |
| :--- | :--- | :--- |
| **Front** | 1× `setFreq(amp, dly)` | Single burst |
| **Left** | 2× `setFreq(amp, dly)` (`100 ms` pause) | Double burst |
| **Right** | 3× `setFreq(amp, dly)` (`100 ms` pauses) | Triple burst |

---

## Simulation & Verification

- **Wokwi Project:** [https://wokwi.com/projects/467705093110573057](https://wokwi.com/projects/467705093110573057)
- **Tinkercad Circuit:** [https://www.tinkercad.com/things/aJ38NQogriY](https://www.tinkercad.com/things/aJ38NQogriY)
- **Demo Video:** Recorded locally (`Online_simulation.mp4`, excluded from Git due to GitHub's 100 MB file size limit; see Tinkercad/Wokwi links or GitHub Releases if attached).

### System Verification Matrix (from Project Report)

| Test Case | Target Placement | Serial Output (`Nearest`) | Observed Buzzer Behavior | Status |
| :--- | :--- | :--- | :--- | :---: |
| **No Obstacle** | Clear area (`> 300 cm`) | `999.00` | Pin `A0` held `LOW`; silent | **PASSED** |
| **Front Path** | `280 cm` | `280.00` | `450 ms` interval; Single beep | **PASSED** |
| **Left Path** | `120 cm` | `120.00` | `150 ms` interval; Double beep | **PASSED** |
| **Right Path** | `35 cm` | `35.00` | `50 ms` interval; Triple beep | **PASSED** |

---

## Getting Started

1. **Clone the repository:**
   ```bash
   git clone https://github.com/HarshitSinghKumar/ultrasonic-smart-cane.git
   cd ultrasonic-smart-cane
   ```
2. **Open the firmware in Arduino IDE:**
   - Open [`src/ultrasonic_smart_cane/ultrasonic_smart_cane.ino`](src/ultrasonic_smart_cane/ultrasonic_smart_cane.ino).
   - Select **Board:** `Arduino Uno` and the corresponding **Port**.
   - Click **Upload**.
3. **Monitor telemetry:**
   - Open **Serial Monitor** at `9600` baud to view live `Front`, `Right`, `Left`, and `Nearest` readings in centimeters.

---

## Technical Analysis & Findings

A full engineering review of the firmware and hardware design is available in [`docs/ANALYSIS.md`](docs/ANALYSIS.md). Key findings include:

1. **Pin `A0` & `analogWrite()` on Arduino Uno:** `A0` is not a hardware PWM pin on ATmega328P (hardware PWM is available on `D3, D5, D6, D9, D10, D11`). On `A0`, `analogWrite()` acts as a digital threshold (`HIGH` for `>= 128`, `LOW` for `< 128`). Because all six active tiers pass `amp` values from `130` to `255`, `A0` reliably switches `HIGH/LOW`—suitable for an **active** buzzer, whereas a **passive** piezo transducer would benefit from `tone()` or a hardware PWM pin.
2. **Blocking `delay()` Loop Latency:** Long alert patterns (e.g., 3 pulses at `450 ms` = `~2.9 s` total) pause sensor polling until the burst completes. Migrating to a non-blocking `millis()` scheduler would guarantee sub-`30 ms` responsiveness during active alarms.
3. **Echo Timeout Budget:** Three sequential `30 ms` `pulseIn()` timeouts can add up to `~90 ms` when all three directions are clear (`> ~5 m`). Reducing the timeout to `~20,000 µs` (`~3.4 m` range) keeps the polling cycle tighter around the `3 m` design target.

---

## Future Improvements

- **Non-Blocking Alert Scheduler:** Replace `delay()` in `setFreq()` and `getDirection()` with `millis()` state machines so sensors continue sampling continuously.
- **Haptic Feedback Array:** Add three transistor-driven coin vibration motors (Left / Front / Right) for silent tactile directional cues, as outlined in the project requirements and report.
- **Passive Buzzer Pitch Control:** Use `tone(BUZZpin, freq)` or move the buzzer to an unused hardware PWM pin (`D3/D5/D6/D9/D10/D11` after remapping, or `D2/D4/D7/D8/D12/D13` for sensor I/O) if frequency modulation on a passive piezo is desired.
- **Low-Power Sleep Mode:** Put the ATmega328P into idle/sleep mode between scans to extend battery life on a portable cane.

---

## License

This project is licensed under the [MIT License](LICENSE).
