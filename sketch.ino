#include <Arduino_RouterBridge.h>

const int RED_PIN   = 9;
const int GREEN_PIN = 10;
const int BLUE_PIN  = 11;
const int SENSE_PIN = A1; // Dedicated current-sense input (leaving A0 free for oscilloscope)

// Hardware constants (adjust SHUNT_OHMS to match your exact resistor)
const float V_REF      = 3.30f;
const float ADC_MAX    = 4095.0f; // 12-bit STM32U585 ADC
const float SHUNT_OHMS = 10.0f;   // 10-ohm low-side current sense resistor

volatile uint8_t targetR = 0;
volatile uint8_t targetG = 120;
volatile uint8_t targetB = 255;
volatile uint8_t activeR = 0;
volatile uint8_t activeG = 120;
volatile uint8_t activeB = 255;
volatile bool rainbowMode = false;
volatile bool gammaEnabled = true;
volatile int fadeSpeed = 20;

unsigned long lastStepTime = 0;
uint16_t hue = 0;

// Precomputed 256-entry perceptual gamma correction table (gamma = 2.2)
const uint8_t gamma8[256] = {
    0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
    0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  1,  1,  1,  1,
    1,  1,  1,  1,  1,  1,  1,  1,  1,  2,  2,  2,  2,  2,  2,  2,
    2,  3,  3,  3,  3,  3,  3,  3,  4,  4,  4,  4,  4,  5,  5,  5,
    5,  6,  6,  6,  6,  7,  7,  7,  7,  8,  8,  8,  9,  9,  9, 10,
   10, 10, 11, 11, 11, 12, 12, 13, 13, 13, 14, 14, 15, 15, 16, 16,
   17, 17, 18, 18, 19, 19, 20, 20, 21, 21, 22, 22, 23, 24, 24, 25,
   25, 26, 27, 27, 28, 29, 29, 30, 31, 32, 32, 33, 34, 35, 35, 36,
   37, 38, 39, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 50,
   51, 52, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 66, 67, 68,
   69, 70, 72, 73, 74, 75, 77, 78, 79, 81, 82, 83, 85, 86, 87, 89,
   90, 92, 93, 95, 96, 98, 99,101,102,104,105,107,109,110,112,114,
  115,117,119,120,122,124,126,127,129,131,133,135,137,138,140,142,
  144,146,148,150,152,154,156,158,160,162,164,167,169,171,173,175,
  177,180,182,184,186,189,191,193,196,198,200,203,205,208,210,213,
  215,218,220,223,225,228,231,233,236,239,241,244,247,249,252,255
};

void applyRGB(uint8_t r, uint8_t g, uint8_t b) {
  activeR = gammaEnabled ? gamma8[r] : r;
  activeG = gammaEnabled ? gamma8[g] : g;
  activeB = gammaEnabled ? gamma8[b] : b;

  analogWrite(RED_PIN, activeR);
  analogWrite(GREEN_PIN, activeG);
  analogWrite(BLUE_PIN, activeB);
}

void setHue(uint16_t h) {
  uint8_t region = h / 60;
  uint8_t remainder = (h % 60) * 255 / 60;
  uint8_t p = 0;
  uint8_t q = 255 - remainder;
  uint8_t t = remainder;

  switch (region) {
    case 0:  applyRGB(255, t, p); break;
    case 1:  applyRGB(q, 255, p); break;
    case 2:  applyRGB(p, 255, t); break;
    case 3:  applyRGB(p, q, 255); break;
    case 4:  applyRGB(t, p, 255); break;
    default: applyRGB(255, p, q); break;
  }
}

String set_rgb(int r, int g, int b, int rainbow, int gammaOn, int speedMs) {
  targetR = constrain(r, 0, 255);
  targetG = constrain(g, 0, 255);
  targetB = constrain(b, 0, 255);
  rainbowMode = (rainbow != 0);
  gammaEnabled = (gammaOn != 0);
  fadeSpeed = constrain(speedMs, 5, 100);

  if (!rainbowMode) {
    applyRGB(targetR, targetG, targetB);
  }
  return "OK";
}

// Returns CSV: "shunt_mv,current_ma,power_mw,activeR,activeG,activeB"
String get_telemetry() {
  uint32_t sum = 0;
  const int samples = 64;
  for (int i = 0; i < samples; i++) {
    sum += analogRead(SENSE_PIN);
  }
  float avgCounts = (float)sum / samples;
  float shuntVolts = (avgCounts / ADC_MAX) * V_REF;
  float currentMa  = (shuntVolts / SHUNT_OHMS) * 1000.0f;
  float powerMw    = V_REF * currentMa;

  char buf[64];
  snprintf(buf, sizeof(buf), "%.1f,%.2f,%.1f,%d,%d,%d",
           shuntVolts * 1000.0f, currentMa, powerMw, activeR, activeG, activeB);
  return String(buf);
}

void setup() {
  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);
  analogReadResolution(12); // Enable full 12-bit ADC resolution on STM32U585

  applyRGB(targetR, targetG, targetB);

  Bridge.begin();
  Bridge.provide("set_rgb", set_rgb);
  Bridge.provide("get_telemetry", get_telemetry);
}

void loop() {
  if (rainbowMode) {
    unsigned long now = millis();
    if (now - lastStepTime >= (unsigned long)fadeSpeed) {
      lastStepTime = now;
      setHue(hue);
      hue = (hue + 1) % 360;
    }
  }
}
