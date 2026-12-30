# Signed OTA release gate

An optional signed OTA implementation exists behind the `NEXUS_SIGNED_OTA` compile-time flag. It uses the ESP8266 Arduino core update-signature verification path with an RSA public key and SHA-256. The CI workflow generates a disposable key pair and compiles this configuration; the private key is deleted during the job. This is compile-path evidence only, not production signing or update acceptance.

Before release, provision a stable production public key through trusted USB firmware, establish offline private-key custody, require local administrator approval, enforce image size and version policy, and test valid, tampered, unsigned, oversized and interrupted images. Verify recovery with an actual device and a known-good USB recovery image.

ESP8266 does not provide hardware secure boot or guaranteed dual-slot rollback. Do not claim protection against physical flash modification or downgrade without a separately verified design. Keep USB recovery available and document the exact recovery procedure.
