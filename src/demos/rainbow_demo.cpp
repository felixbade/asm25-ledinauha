#include <Arduino.h>
#include <SPI.h>
#include "../utils/apa102.h"
#include "../utils/graphics.h"

const uint16_t NUM_LEDS = 288 * 3;
float graphics[NUM_LEDS][3];

void setup() {
  Serial.begin(921600);
  setupGraphics();
}

void loop() {
  clearGraphics();

  // Create a moving rainbow effect
  float time = millis() / 1000.0;
  float speed = 0.5; // Rainbow speed

  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    float hue = (i / float(NUM_LEDS) * 20.0 + time * speed) * 6.283; // 2*PI
    float brightness = 1;

    float r = brightness * (cos(hue) * 0.5 + 0.5) * 1.5;
    float g = brightness * (cos(hue + 6.283/3) * 0.5 + 0.5) * 0.5;
    float b = brightness * (cos(hue - 6.283/3) * 0.5 + 0.5) * 0.2;

    graphics[i][0] = r;
    graphics[i][1] = g;
    graphics[i][2] = b;
  }

  drawGraphics();
  delay(50); // 20 FPS
}