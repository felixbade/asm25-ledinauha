#include <Arduino.h>
#include <SPI.h>
#include "../utils/apa102.h"
#include "../utils/graphics.h"

const uint16_t NUM_LEDS = 288 * 3;
const uint8_t BRIGHTNESS = 1; // Brightness can go up to 31.

const uint16_t NUM_PARTICLES = 1200;
float particleX[NUM_PARTICLES];  // X position (-1 to +1)
float particleZ[NUM_PARTICLES];  // Z position (0 to +10)
uint32_t particleColors[NUM_PARTICLES];

float flySpeed = 3;  // Speed per second
float centerX = NUM_LEDS / 2.0;  // Center of the strip
float stripWidth = 2.0;  // Strip goes from -1 to +1

uint8_t inByte;

// Graphics buffer
float graphics[NUM_LEDS][3];

// Function declarations
void spawnParticle(uint16_t index);
float mapToPixel(float x, float z);

void setup() {
  Serial.begin(921600);

  setupGraphics();

  // Initialize particles
  for (uint16_t i = 0; i < NUM_PARTICLES; i++) {
    spawnParticle(i);
  }
}

void spawnParticle(uint16_t index) {
  // Spawn at random X position (normal distribution around center)
  float u1 = random(0, 1e6) * 1e-6;
  float u2 = random(0, 1e6) * 1e-6;
  float z = sqrt(-2.0 * log(u1)) * cos(2.0 * PI * u2) * 0.3;  // Normal distribution
  particleX[index] = 20.0 * pow(z, 3);//constrain(z, -1.0, 1.0);

  // Spawn at random Z position (0 to 10)
  float MAX_DISTANCE = 100.0;
  particleZ[index] = random(0, 1e6) * 1e-6 * MAX_DISTANCE;
  // if (millis() > 5000) {
  //   particleZ[index] = MAX_DISTANCE;
  // }

  // Random color (white to blue-white)
  float hue = (6.283 / 360) * ((random(0, 1e6) * 1e-6 - 0.5) * 180 + 200);  // Blue to cyan range
  float brightness = 255 * pow(random(0, 1e6) * 1e-6, 30.0);  // Vary brightness
  uint8_t r = brightness * (cos(hue) * 0.5 + 0.5);
  uint8_t g = brightness * (cos(hue - 6.283/3) * 0.5 + 0.5);
  uint8_t b = brightness * (cos(hue + 6.283/3) * 0.5 + 0.5);
  particleColors[index] = color(r, g, b);
}

float mapToPixel(float x, float z) {
  // Map X from -1..+1 to pixel position with perspective effect
  // As Z decreases (gets closer), the star should appear to move faster
  float MIN_DISTANCE = 0.00001;
  float perspective = 1.0 / (z + MIN_DISTANCE);  // Perspective scaling
  float pixelX = centerX + (x * centerX * perspective);

  return pixelX;
}

void loop() {
  if (Serial.available() > 0) {
    inByte = Serial.read();
  }

  clearGraphics();

  static int prevMillis = 0;
  int now = millis();
  float deltaT = (now - prevMillis) / 1000.0;

  for (uint16_t i = 0; i < NUM_PARTICLES; i++) {
    // Move particles towards viewer (decrease Z)
    particleZ[i] -= flySpeed * deltaT;

    // Check if particle went off-screen (Z < 0)
    if (particleZ[i] < 0) {
      spawnParticle(i);
      continue;
    }

    // Map 3D position to 2D pixel
    float pixelPos = mapToPixel(particleX[i], particleZ[i]);

    // Calculate brightness based on Z distance
    float brightness = 10 / (particleZ[i] + 0.001);
    brightness = constrain(brightness, 0.0, 31.0);  // Clamp brightness

    // Draw particle with brightness scaling
    float r = red(particleColors[i]) * brightness;
    float g = green(particleColors[i]) * brightness;
    float b = blue(particleColors[i]) * brightness;

    // Draw a small trail for moving stars
    float prevZ = particleZ[i] + flySpeed * deltaT;
    float prevPixelPos = mapToPixel(particleX[i], prevZ);

    drawParticle(pixelPos, prevPixelPos, r, g, b);
  }

  drawGraphics();
  prevMillis = now;
}