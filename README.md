# Mixed-Signal RGB PWM Controller & Current Telemetry System

A web-controlled, 3-channel hardware PWM RGB LED driver and real-time current-sensing telemetry system built on the dual-processor **Arduino UNO Q** (**STM32U585** Cortex-M33 MCU + **Debian Linux** MPU).

<img width="772" height="711" alt="image" src="https://github.com/user-attachments/assets/30a4d4d7-9e37-4c8e-b044-9ffcb1326279" />


## Overview

This project bridges real-time microcontroller peripheral control with a containerized Python REST backend and live HTML5 `<canvas>` instrumentation over RPC (`Arduino_RouterBridge`).

### Key Features
* **3-Channel Hardware PWM Color Mixing:** Drives Red (`D9`), Green (`D10`), and Blue (`D11`) channels with 8-bit duty-cycle resolution ($0\text{–}100\%$) and non-blocking HSV-to-RGB spectrum cycling.
* **Perceptual Gamma Correction ($\gamma = 2.2$):** Implements a 256-entry lookup table in embedded C++ to linearize human logarithmic brightness perception, toggleable live from the browser.
* **Low-Side Shunt Current & Power Telemetry (`A1`):** Measures voltage drop across a $10\ \Omega$ low-side current-sense resistor using 64-sample digital oversampling on the STM32's 12-bit ADC ($0.806\text{ mV/LSB}$ at $3.3\text{ V}$ reference) to compute real-time shunt voltage ($\text{mV}$), total stage current ($\text{mA}$), and power dissipation ($\text{mW}$).
* **Live 3-Channel PWM `<canvas>` Visualizer:** Renders synchronized square-wave duty-cycle traces reflecting the actual post-gamma PWM signals applied to `D9`–`D11`.

---

## System Architecture

```text
[Firefox Web UI (assets/index.html)]
        │  HTTP POST /rgb  &  GET /telemetry (Port 7000)
        ▼
[Docker Container: Python WebUI + REST API (python/main.py)]
        │  Arduino_RouterBridge (MsgPack RPC)
        ▼
[STM32U585 Microcontroller (sketch/sketch.ino)]
   ├── D9  (PWM) ──► 330 Ω ──► Red Anode   ─┐
   ├── D10 (PWM) ──► 220 Ω ──► Green Anode ─┼──► Common Cathode ──┬──► 10 Ω Shunt ──► GND
   └── D11 (PWM) ──► 220 Ω ──► Blue Anode  ─┘                   └──► A1 (12-Bit ADC Sense)
