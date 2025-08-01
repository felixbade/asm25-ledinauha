#include <Arduino.h>
#include <SPI.h>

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
void setupGraphics();
void beginLEDS();
void sendStartFrame();
void sendEndFrame(uint16_t num_leds);
void sendPixel(uint8_t red, uint8_t green, uint8_t blue, uint8_t brightness);
uint32_t color(uint8_t red, uint8_t green, uint8_t blue);
float red(uint32_t color);
float green(uint32_t color);
float blue(uint32_t color);
void clearGraphics();
void drawParticle(float particlePos, float prevParticlePos, float red, float green, float blue);
void drawGraphics();
float smooth(float t);
float smoothIntegral(float t);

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

void beginLEDS() {
  SPI.begin();
  SPI.beginTransaction(SPISettings(8000000, MSBFIRST, SPI_MODE0));
}

void sendStartFrame() {
  // Send start frame (32 bits of zeros)
  for (uint8_t i = 0; i < 4; ++i) {
    SPI.transfer(0x00);
  }
}

void sendEndFrame(uint16_t num_leds) {
  // Send end frame. The number of end-frame bytes depends on the number of LEDs.
  // https://hackaday.com/2014/12/09/digging-into-the-apa102-serial-led-protocol/
  // half bit per led needed = n/16
  for (uint16_t i = 0; i < (num_leds + 15) / 16; ++i) {
    SPI.transfer(0x00);
  }
}

void sendPixel(uint8_t red, uint8_t green, uint8_t blue, uint8_t brightness) {
  SPI.transfer(0xe0 | brightness);
  SPI.transfer(blue);
  SPI.transfer(green);
  SPI.transfer(red);
}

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