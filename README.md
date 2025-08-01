# Assembly 2025 LED Strip

## Hardware
- Teensy 4.0
- APA102/DotStar LED strip

## Installation

1. **Install PlatformIO** (if not already installed):
   ```bash
   pip install platformio
   ```

3. **Install Teensy platform**:
   ```bash
   pio platform install teensy
   ```

## Building and Uploading

1. **Build the project**:
   ```bash
   pio run
   ```

2. **Upload to Teensy 4.0**:
   ```bash
   pio run --target upload
   ```

3. **Monitor serial output**:
   ```bash
   pio device monitor
   ```

## Demos

- `pio run -e particle` - Particle animation demo
- `pio run -e rainbow` - Rainbow effect demo
- `pio run -e starfield` - Starfield fly-through demo