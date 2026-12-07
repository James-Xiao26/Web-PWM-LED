# RGB PWM LED Controller

A lightweight, hardware-agnostic firmware and driver implementation for controlling common-cathode and common-anode RGB LEDs using Pulse Width Modulation (PWM). This project supports smooth color transitions, HSV-to-RGB color space conversion, gamma correction for human eye perception, and preset lighting effects.

---

## Features

- **24-bit True Color Support:** 8-bit resolution (0–255) per Red, Green, and Blue channel (16.7 million colors).
- **Common-Cathode & Common-Anode Support:** Configurable output inversion via a single macro or initialization flag.
- **Gamma Correction:** Built-in CIE 1931 / power-law lookup table ($\gamma = 2.2$) for perceptually linear brightness fading.
- **HSV Color Space API:** Set hues ($0^\circ\text{–}360^\circ$), saturation, and value directly for smooth rainbow fades.
- **Non-Blocking Effects Engine:** Built-in breathing, color cycle, and strobe modes using timer ticks instead of blocking delays.

---

## Hardware Requirements

- **Microcontroller:** Any MCU with at least 3 independent PWM channels (e.g., Arduino/ATmega328P, ESP32, STM32, Raspberry Pi Pico).
- **LED:** 5mm or SMD 5050 RGB LED (4-pin: R, G, B, and Common).
- **Current-Limiting Resistors:** 3x resistors matched to your supply voltage and LED forward voltage ($V_f$):
  - **Red channel ($V_f \approx 2.0\text{V}$):** $150\,\Omega \text{ to } 220\,\Omega$ (at $5\text{V}$) or $68\,\Omega \text{ to } 100\,\Omega$ (at $3.3\text{V}$)
  - **Green & Blue channels ($V_f \approx 3.2\text{V}$):** $100\,\Omega$ (at $5\text{V}$) or $10\,\Omega \text{ to } 33\,\Omega$ (at $3.3\text{V}$)
- **Breadboard & Jumper Wires**

---

## Wiring Diagram

### Common Cathode Configuration (Active High)
Connect the longest pin (Common Cathode) to **GND**.

| RGB LED Pin | Resistor | MCU Pin (Example: Arduino Uno / ESP32) |
| :--- | :--- | :--- |
| **Red (R)** | $220\,\Omega$ | `D9` (GPIO 25 on ESP32) |
| **Common (-)** | None | `GND` |
| **Green (G)** | $100\,\Omega$ | `D10` (GPIO 26 on ESP32) |
| **Blue (B)** | $100\,\Omega$ | `D11` (GPIO 27 on ESP32) |

> **Note for Common Anode LEDs:** Connect the longest pin to **3.3V / 5V** instead of GND, and set `COMMON_ANODE` to `true` in the configuration to invert the PWM duty cycle (`255 - value`).

---

## Project Structure

```text
rgb-pwm-led/
├── src/
│   ├── rgb_led.h          # Public API, structs, and configuration macros
│   ├── rgb_led.c          # Core PWM, gamma correction, and HSV logic
│   └── main.c             # Example application demonstrating effects
├── examples/
│   └── arduino_demo/      # Ready-to-flash Arduino sketch (.ino)
├── docs/
│   └── wiring_diagram.png # Reference schematic
├── LICENSE
└── README.md
```

---

## Getting Started

### 1. Clone the Repository
```bash
git clone https://github.com/yourusername/rgb-pwm-led.git
cd rgb-pwm-led
```

### 2. Configure Pinout & LED Type
Open `src/rgb_led.h` and adjust the hardware mapping and polarity:

```c
#define PIN_RED          9
#define PIN_GREEN        10
#define PIN_BLUE         11

#define LED_COMMON_ANODE 0   // 0 = Common Cathode, 1 = Common Anode
#define USE_GAMMA_CORR   1   // 1 = Enable gamma 2.2 lookup table
#define PWM_FREQ_HZ      1000 // Recommended: 500 Hz - 5 kHz to avoid flicker
```

### 3. Build & Flash
* **Arduino IDE / PlatformIO:** Open `examples/arduino_demo/arduino_demo.ino`, select your board/port, and click **Upload**.
* **CMake / Bare-Metal (STM32 / ESP-IDF / Pico SDK):**
  ```bash
  mkdir build && cd build
  cmake ..
  make
  ```

---

## API Reference & Usage

### Basic RGB Control
```c
#include "rgb_led.h"

int main(void) {
    rgb_led_t status_led = {
        .pin_r = PIN_RED,
        .pin_g = PIN_GREEN,
        .pin_b = PIN_BLUE,
        .common_anode = false
    };

    rgb_init(&status_led);

    // Set pure cyan (R=0, G=255, B=255)
    rgb_set_color(&status_led, 0, 255, 255);

    // Set color via 24-bit hex code (Warm Orange)
    rgb_set_hex(&status_led, 0xFF5500);

    return 0;
}
```

### Smooth Rainbow Fade (HSV)
```c
uint16_t hue = 0;

while (1) {
    // Hue: 0-359, Saturation: 255 (100%), Value/Brightness: 200 (~78%)
    rgb_set_hsv(&status_led, hue, 255, 200);
    
    hue = (hue + 1) % 360;
    delay_ms(15);
}
```

### Core Functions

| Function | Description |
| :--- | :--- |
| `rgb_init(rgb_led_t *led)` | Initializes PWM timers and configures GPIO pins as outputs. |
| `rgb_set_color(led, r, g, b)` | Sets raw 8-bit RGB values (`0–255`), applying gamma and polarity rules. |
| `rgb_set_hex(led, uint32_t hex)` | Sets color using standard `0xRRGGBB` format. |
| `rgb_set_hsv(led, h, s, v)` | Converts HSV (`h: 0–359`, `s: 0–255`, `v: 0–255`) to RGB and updates output. |
| `rgb_set_brightness(led, uint8_t pct)` | Scales master brightness (`0–100%`) without altering hue. |
| `rgb_off(led)` | Turns off all three channels cleanly. |

---

## Troubleshooting

- **Colors look washed out or white at low brightness:** Ensure `USE_GAMMA_CORR` is enabled. Without gamma correction, PWM duty cycles between 1% and 20% appear disproportionately bright to the human eye.
- **Red overpowers Green and Blue:** Red LEDs have a lower forward voltage ($\sim 2.0\text{V}$) than Green/Blue ($\sim 3.2\text{V}$). Use a slightly higher resistor value on the Red pin (e.g., $220\,\Omega$ vs. $100\,\Omega$) to balance white point accuracy.
- **Visible flickering on camera or peripheral vision:** Increase `PWM_FREQ_HZ` to at least `1000 Hz` (1 kHz).

---

## License

This project is licensed under the MIT License. See the `LICENSE` file for details.
