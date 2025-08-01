#include <Arduino.h>
#include <SPI.h>
#include "utils/apa102.h"
#include "utils/graphics.h"

// Demo selection based on PlatformIO target
#ifdef DEMO
  #if DEMO == particle
    #include "demos/particle_demo.cpp"
  #elif DEMO == rainbow
    #include "demos/rainbow_demo.cpp"
  #elif DEMO == starfield
    #include "demos/starfield_demo.cpp"
  #else
    #error "Unknown demo specified"
  #endif
#else
  // Default to particle demo
  #include "demos/particle_demo.cpp"
#endif