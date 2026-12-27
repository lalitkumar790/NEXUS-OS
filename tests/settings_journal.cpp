#include "../firmware/include/settings_journal.h"
#include <assert.h>
#include <string.h>

static void testRoundTrip() {
  NexusSettingsRecord source = {42u, {1u, 120000u, 2000u, 3u}};
  uint8_t bytes[NEXUS_SETTINGS_RECORD_SIZE] = {};
  assert(nexusEncodeSettingsRecord(source, bytes));
  NexusSettingsRecord decoded = {};
  assert(nexusDecodeSettingsRecord(bytes, decoded));
  assert(decoded.generation == 42u);
  assert(decoded.settings.schemaVersion == 1u);
  assert(decoded.settings.screenIdleMs == 120000u);
  assert(decoded.settings.messageCooldownMs == 2000u);
  assert(decoded.settings.maxGuests == 3u);
}

static void testCorruptionAndInvalidValues() {
  NexusSettingsRecord source = {7u, nexusDefaultSettings()};
  uint8_t bytes[NEXUS_SETTINGS_RECORD_SIZE] = {};
  assert(nexusEncodeSettingsRecord(source, bytes));
  bytes[10] ^= 0x01u;
  NexusSettingsRecord decoded = {};
  assert(!nexusDecodeSettingsRecord(bytes, decoded));

  assert(nexusEncodeSettingsRecord(source, bytes));
  bytes[0] ^= 0x80u;
  assert(!nexusDecodeSettingsRecord(bytes, decoded));

  NexusSettingsRecord invalid = {8u, nexusDefaultSettings()};
  invalid.settings.maxGuests = 0u;
  assert(!nexusEncodeSettingsRecord(invalid, bytes));
}

static void testGenerationOrdering() {
  assert(nexusSettingsGenerationNewer(2u, 1u));
  assert(nexusSettingsGenerationNewer(0u, 0xFFFFFFFFu));
  assert(!nexusSettingsGenerationNewer(1u, 2u));
  assert(!nexusSettingsGenerationNewer(5u, 5u));
}

int main() {
  testRoundTrip();
  testCorruptionAndInvalidValues();
  testGenerationOrdering();
  return 0;
}
