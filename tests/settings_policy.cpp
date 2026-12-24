#include "../firmware/include/settings.h"
#include <assert.h>

int main() {
  NexusSettings defaults = nexusDefaultSettings();
  assert(nexusSettingsValid(defaults));
  assert(defaults.schemaVersion == 1);
  assert(defaults.screenIdleMs == 60000u);
  assert(defaults.messageCooldownMs == 1500u);
  assert(defaults.maxGuests == 5u);

  bool fallback = false;
  NexusSettings candidate = defaults;
  candidate.screenIdleMs = 10000u;
  candidate.messageCooldownMs = 250u;
  candidate.maxGuests = 1u;
  NexusSettings accepted = nexusValidatedSettings(candidate, fallback);
  assert(!fallback && accepted.screenIdleMs == 10000u);

  candidate = defaults;
  candidate.screenIdleMs = 9999u;
  assert(!nexusSettingsValid(candidate));
  accepted = nexusValidatedSettings(candidate, fallback);
  assert(fallback && accepted.screenIdleMs == defaults.screenIdleMs);

  candidate = defaults; candidate.screenIdleMs = 600001u;
  assert(!nexusSettingsValid(candidate));
  candidate = defaults; candidate.messageCooldownMs = 249u;
  assert(!nexusSettingsValid(candidate));
  candidate = defaults; candidate.messageCooldownMs = 5001u;
  assert(!nexusSettingsValid(candidate));
  candidate = defaults; candidate.maxGuests = 0u;
  assert(!nexusSettingsValid(candidate));
  candidate = defaults; candidate.maxGuests = 6u;
  assert(!nexusSettingsValid(candidate));
  candidate = defaults; candidate.schemaVersion = 2u;
  assert(!nexusSettingsValid(candidate));
  return 0;
}
