# NEXUS package SDK v1

Packages are self-contained HTML/CSS/JavaScript files with the .nex extension, up to 32768 bytes. IDs contain 1–20 lowercase ASCII letters, digits or hyphens. Scripts run in an opaque-origin browser sandbox, not on the ESP8266. No hardware, privileged API, network, persistent storage or parent-page access is granted by the package contract. Inline scripts and styles and data images are supported. Browser enforcement must be verified before release.

GET /api/sdk exposes capability metadata to the host portal. Packages cannot call this endpoint from the sandbox. POST /install, /remove and /rollback require the short-lived host-issued X-Nexus-Token. The current open AP and HTTP transport are development-only; token confidentiality is not guaranteed. Do not use sensitive data. Native firmware extensions and signed OTA are separate from this SDK.
