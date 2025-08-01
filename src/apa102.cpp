#include "apa102.h"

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