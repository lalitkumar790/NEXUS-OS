#pragma once
#include <stdint.h>

// Versioned, fixed-size settings model. This policy is deliberately independent
// of Arduino/LittleFS so validation can run in host CI before persistence wiring.
struct NexusSettings {
  uint16_t schemaVersion;
  uint32_t screenIdleMs;
  uint16_t messageCooldownMs;
  uint8_t maxGuests;
};

static const uint16_t NEXUS_SETTINGS_SCHEMA = 1;

inline NexusSettings nexusDefaultSettings() {
  return {NEXUS_SETTINGS_SCHEMA, 60000u, 1500u, 5u};
}

inline bool nexusSettingsValid(const NexusSettings &settings) {
  return settings.schemaVersion == NEXUS_SETTINGS_SCHEMA &&
         settings.screenIdleMs >= 10000u &&
         settings.screenIdleMs <= 600000u &&
         settings.messageCooldownMs >= 250u &&
         settings.messageCooldownMs <= 5000u &&
         settings.maxGuests >= 1u &&
         settings.maxGuests <= 5u;
}

// Invalid or unknown-version records fail closed to safe defaults. Callers
// should report the fallback through diagnostics and persist only deliberately.
inline NexusSettings nexusValidatedSettings(const NexusSettings &candidate,
                                            bool &usedDefaults) {
  if (nexusSettingsValid(candidate)) {
    usedDefaults = false;
    return candidate;
  }
  usedDefaults = true;
  return nexusDefaultSettings();
}
