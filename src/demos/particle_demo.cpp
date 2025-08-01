#include <Arduino.h>
#include <SPI.h>
#include "../utils/apa102.h"
#include "../utils/graphics.h"

const uint16_t NUM_LEDS = 288 * 3;
const uint8_t BRIGHTNESS = 1; // Brightness can go up to 31.

const uint16_t NUM_PARTICLES = 150;
float particles[NUM_PARTICLES];
float particleVs[NUM_PARTICLES];
uint32_t particleColors[NUM_PARTICLES];

float bpm = 140;
float time0 = 0;

uint8_t inByte;

// Graphics buffer
float graphics[NUM_LEDS][3];

// Function declarations

void setup() {
  Serial.begin(921600);

  setupGraphics();
  // Serial.begin(921600);
  for (uint16_t i = 0; i < NUM_PARTICLES; i++) {
    // particles[i] = NUM_LEDS / 2;// + random(-1e6, 1e6) * 5e-5;
    particleVs[i] = random(-1e6, 1e6) * 2e-4;
    particles[i] = NUM_LEDS / 2;// - particleVs[i] * 30;
    // particleColors[i] = random(0, 0xffffff);
    float hue = (6.283 / 360) * ((random(0, 1e6) * 1e-6 - 0.5) * 180 + 60);
    float brightness = 32;
    uint8_t r = brightness * (cos(hue) * 0.5 + 0.5);
    uint8_t g = brightness * (cos(hue - 6.283/3) * 0.5 + 0.5);
    uint8_t b = brightness * (cos(hue + 6.283/3) * 0.5 + 0.5);
    particleColors[i] = color(r, g, b);
  }
}

float prevParticlePos = 0;
int prevMillis = 0;

void loop() {
  if (Serial.available() > 0) {
    // get incoming byte:
    inByte = Serial.read();
    float timeDelta = (millis() - time0) / 1000;
    float bpm = 60 / timeDelta;
    Serial.println(bpm);
    time0 = millis();
  }

  float beats = (millis() - time0) / 1000 * bpm / 60;
  float beat = 1 - fmod(beats, 1);
  float barSize = 72 * beat;

  clearGraphics();

  int now = millis();
  float deltaT = (now - prevMillis) / 1000.0;
  float decay = exp(-deltaT * 0.3);
  for (uint16_t i = 0; i < NUM_PARTICLES; i++) {
    float prevPos = particles[i];
    particleVs[i] *= decay;
    particleVs[i] -= deltaT * 50;
    particles[i] += particleVs[i] * deltaT;
    if (particles[i] < 0) {
      particles[i] = -particles[i];
      particleVs[i] = -particleVs[i] * 1.2 * exp((random(0, 1e6) * 1e-6 - 0.5) * 2);
    }
    drawParticle(particles[i], prevPos, 10*red(particleColors[i]), 4*green(particleColors[i]), 1.5*blue(particleColors[i]));
  }

  drawGraphics();
  prevMillis = now;
}



