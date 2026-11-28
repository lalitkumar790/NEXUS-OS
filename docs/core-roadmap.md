# NEXUS OS 1.0 core release gates
Target NodeMCU ESP8266, SSD1306, PCF8574 keypad. No new apps until core software gates pass.
1. Registry and lifecycle: bounded registry, explicit transitions, input dispatch, host tests.
2. Hardware: optional OLED/keypad, serial fallback, debouncing, diagnostics; physical validation separate.
3. Network: offline AP, captive portal, bounded requests, explicit guest/admin separation.
4. Storage: mount diagnostics, quotas, atomic package updates, recovery, remove and rollback.
5. SDK: versioned capability-limited interface; untrusted packages isolated.
6. Security: authenticated administration, physical approval, no secrets over open HTTP; OTA authenticity and recovery design.
7. Reliability: CI firmware build, host tests, heap and flash budget, simulator parity and browser tests.
8. Release: documented installation, recovery, wiring and known limitations. Physical verification requires hardware.
Ghost Chat is the reference app; defer additional app features until these gates are met.
