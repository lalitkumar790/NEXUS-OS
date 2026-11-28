# NEXUS OS

Offline pocket application platform for NodeMCU ESP8266 (ESP-12E/F), SSD1306 OLED and 4x4 keypad.

## Development preview 0.7

The firmware includes an offline password-protected access point, captive portal, bounded event queue and scheduler, Ghost Chat, Live Poll, Matrix Display, LittleFS package installation and recovery, and diagnostics. Browser packages are sandboxed HTML/CSS/JS, not native firmware applications.

## Hardware

| Signal | NodeMCU | Peripheral |
|---|---|---|
| SDA | D2 / GPIO4 | OLED and PCF8574 SDA |
| SCL | D1 / GPIO5 | OLED and PCF8574 SCL |
| GND | GND | Common ground |
| 3.3 V | 3V3 | Compatible OLED and PCF8574 |

OLED address 0x3C; PCF8574 address 0x20. Verify module voltage and pull-ups. Keypad rows P0–P3, columns P4–P7; verify the actual connector pinout. Use USB power for initial testing.

## Build and run

```sh
cd firmware
pio run
pio run -t upload
pio device monitor -b 115200
```

Join NEXUS using the password printed on serial. If captive portal does not appear, browse http://192.168.4.1/. Serial keys 1/2/3/D select apps; I opens package administration and X revokes it. A blank LittleFS may require initial provisioning; automatic formatting is disabled to protect existing data.

Open simulator/index.html for the browser-only simulator. It does not emulate ESP8266 timing, radio, flash failures or electrical behavior.

## Release status

See [core gates](docs/core-roadmap.md), [SDK](docs/sdk.md), [security](docs/security.md) and [OTA](docs/ota.md). Signed OTA is not implemented. Physical validation and release acceptance remain outstanding. Do not treat this preview as production-secure.
