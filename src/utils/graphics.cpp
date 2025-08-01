#include "graphics.h"

void setupGraphics() {
  beginLEDS();
  clearGraphics();
}

uint32_t color(uint8_t red, uint8_t green, uint8_t blue) {
  return (red << 16) | (green << 8) | blue;
}

float red(uint32_t color) {
  return float((color >> 16) & 0xff) / 255.0;
}

float green(uint32_t color) {
  return float((color >> 8) & 0xff) / 255.0;
}

float blue(uint32_t color) {
  return float(color & 0xff) / 255.0;
}

void clearGraphics() {
  for (int i = 0; i < NUM_LEDS; i++) {
    graphics[i][0] = 0;
    graphics[i][1] = 0;
    graphics[i][2] = 0;
  }
}

void drawParticle(float particlePos, float prevParticlePos, float red, float green, float blue) {
  int pixel1 = floor(particlePos);
  int pixel2 = pixel1 + 1;
  float t = particlePos - pixel1;

  if (abs(particlePos - prevParticlePos) < 1e-3) {
    if (pixel1 >= 0 && pixel1 < NUM_LEDS) {
      float brightness = smooth(1 - t);
      graphics[pixel1][0] += red * brightness;
      graphics[pixel1][1] += green * brightness;
      graphics[pixel1][2] += blue * brightness;
    }
    if (pixel2 >= 0 && pixel2 < NUM_LEDS) {
      float brightness = smooth(t);
      graphics[pixel2][0] += red * brightness;
      graphics[pixel2][1] += green * brightness;
      graphics[pixel2][2] += blue * brightness;
    }
    return;
  }

  int prevPixel1 = floor(prevParticlePos);
  int prevPixel2 = prevPixel1 + 1;
  float prevT = prevParticlePos - prevPixel1;

  int rangeStart, rangeEnd;
  float tStart, tEnd;
  if (prevParticlePos < particlePos) {
    rangeStart = prevPixel1;
    rangeEnd = pixel2;
    tStart = prevT;
    tEnd = t;
  } else {
    rangeStart = pixel1;
    rangeEnd = prevPixel2;
    tStart = t;
    tEnd = prevT;
  }
  float multiplier = 1 / abs(particlePos - prevParticlePos);

  // tStart = 0 -> 0.5
  // tStart = 1 -> 1 (nothing left)
  // tStart = 0.5 -> over 0.75
  float firstPixelIntegralSubtraction = 1 - smoothIntegral(1 - tStart);

  // tStart = 0 -> 0
  // tStart = 1 -> 0.5
  // tStart = 0.5 -> under 0.25
  float secondPixelIntegralSubtraction = smoothIntegral(tStart);

  // tEnd = 0 -> 1
  // tEnd = 1 -> 0.5
  // tEnd = 0.5 -> over 0.75
  float lastPixelIntegralSubtraction = 1 - smoothIntegral(tEnd);

  // tEnd = 0 -> 0.5
  // tEnd = 1 -> 0
  // tEnd = 0.5 -> under 0.25
  float secondLastPixelIntegralSubtraction = smoothIntegral(1 - tEnd);

  for (int i = rangeStart; i <= rangeEnd; ++i) {
    if (i < 0 || i >= NUM_LEDS) continue;
    float proportion = 0;

    proportion = 1;
    if (i == rangeStart) {
      proportion -= firstPixelIntegralSubtraction;
    } else if (i == rangeStart + 1) {
      proportion -= secondPixelIntegralSubtraction;
    }
    if (i == rangeEnd) {
      proportion -= lastPixelIntegralSubtraction;
    } else if (i == rangeEnd - 1) {
      proportion -= secondLastPixelIntegralSubtraction;
    }
    proportion *= multiplier;
    graphics[i][0] += proportion * red;
    graphics[i][1] += proportion * green;
    graphics[i][2] += proportion * blue;
  }
}

void drawGraphics() {
  sendStartFrame();
  for (uint16_t i = 0; i < NUM_LEDS; ++i) {
    uint8_t gbc = min(31, ceil(max(graphics[i][0], max(graphics[i][1], graphics[i][2]))));
    uint8_t r = int(255 * graphics[i][0] / gbc);
    uint8_t g = int(255 * graphics[i][1] / gbc);
    uint8_t b = int(255 * graphics[i][2] / gbc);
    sendPixel(r, g, b, gbc);
  }
  sendEndFrame(NUM_LEDS);
}

float smooth(float t) {
  return t * t * (3 - 2 * t); // bicubic, integral x^3-0.5*x^4
  // return t; // linear, integral 0.5*x^2
  // return t > 0.5 ? 1 : 0; // nearest neighbour
}

// integral from 0 to t
// t = 0 -> 0
// t = 1 -> 0.5
// t = 0.5 -> 0.09
float smoothIntegral(float t) {
  return t * t * t * (1 - 0.5 * t);
  // return 0.5 * t * t;
  // return t < 0.5 ? 0 : (t - 0.5);
}