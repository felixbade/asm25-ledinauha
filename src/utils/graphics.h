#ifndef GRAPHICS_H
#define GRAPHICS_H

#include <Arduino.h>
#include "apa102.h"

extern const uint16_t NUM_LEDS;
extern float graphics[][3];

void setupGraphics();
uint32_t color(uint8_t red, uint8_t green, uint8_t blue);
float red(uint32_t color);
float green(uint32_t color);
float blue(uint32_t color);
void clearGraphics();
void drawParticle(float particlePos, float prevParticlePos, float red, float green, float blue);
void drawGraphics();
float smooth(float t);
float smoothIntegral(float t);

#endif