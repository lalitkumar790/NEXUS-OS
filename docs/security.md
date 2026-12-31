# NEXUS security model

The access point uses a generated 16-character hexadecimal WPA2 password. Firmware no longer prints this password to serial. When LittleFS is available it persists the password in `/wifi.key`; without storage it changes on reboot. The current firmware does not yet provide a documented, user-accessible trusted provisioning or retrieval channel. Do not assume a fresh device can be joined until that flow is implemented and physically verified.

The captive portal and administration endpoints use HTTP. WPA2 protects the radio link with a shared network credential; it is not end-to-end transport security and does not establish individual identity. Package administration uses a short-lived token explicitly issued through the local serial console, expires after 60 seconds, requires at most one connected station and can be revoked locally with X. The token is sent in an HTTP header, so it is not safe on an untrusted network. This is a development-only physical-presence gate, not production-secure remote administration.

The firmware contains an optional signed OTA path behind `NEXUS_SIGNED_OTA`. CI compiles that path using a disposable key pair. This does not prove production key custody, a provisioned production public key, anti-downgrade protection or physical recovery. Never put private signing keys in the repository. ESP8266 hardware secure boot and guaranteed dual-slot rollback are not available.

Host tests, browser tests, firmware compilation and CI signing-path compilation are software evidence only. Physical NodeMCU, OLED, keypad, flash-interruption and recovery testing remain separate release requirements.
