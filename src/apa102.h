#ifndef APA102_H
#define APA102_H

#include <SPI.h>

void beginLEDS();
void sendStartFrame();
void sendEndFrame(uint16_t num_leds);
void sendPixel(uint8_t red, uint8_t green, uint8_t blue, uint8_t brightness);

#endif