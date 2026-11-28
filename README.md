# NEXUS OS
Offline pocket application platform for ESP8266, OLED and keypad.

## Milestone 0.1
Firmware: PlatformIO Arduino, captive portal, bounded guest messaging, LittleFS. Simulator: static browser UI with virtual keypad and guest panels. Application bundles and authenticated wireless installer are planned, not yet implemented.

Default hardware target: D1 mini, SSD1306 I2C on GPIO4/5, optional PCF8574 keypad at 0x20. Confirm hardware before wiring.

Open simulator/index.html locally. Firmware: cd firmware; pio run; pio run -t upload. Physical tests pending.
