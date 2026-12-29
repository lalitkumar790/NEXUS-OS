#pragma once
#include "settings_journal.h"
#include <stddef.h>
#include <stdint.h>

// Backend contract: read() returns one complete slot. writeAtomic() must
// preserve the old slot unless the replacement has been fully committed.
template <typename Backend>
class NexusSettingsStore {
 public:
  explicit NexusSettingsStore(Backend& backend) : backend_(backend) {}

  bool load(NexusSettingsRecord& result) {
    NexusSettingsRecord a = {}, b = {};
    const bool validA = readSlot(0, a);
    const bool validB = readSlot(1, b);
    if (!validA && !validB) return false;
    if (validA && !validB) { result = a; return true; }
    if (!validA && validB) { result = b; return true; }
    if (a.generation == b.generation) {
      if (!sameSettings(a.settings, b.settings)) return false;
      result = a;
      return true;
    }
    if (uint32_t(a.generation - b.generation) == 0x80000000u) return false;
    result = nexusSettingsGenerationNewer(a.generation, b.generation) ? a : b;
    return true;
  }

  bool save(const NexusSettings& settings, NexusSettingsRecord& saved) {
    if (!nexusSettingsValid(settings)) return false;
    NexusSettingsRecord a = {}, b = {};
    const bool validA = readSlot(0, a);
    const bool validB = readSlot(1, b);
    uint8_t target = 0;
    uint32_t generation = 1;
    if (validA && validB) {
      if (a.generation == b.generation) {
        if (!sameSettings(a.settings, b.settings)) return false;
        target = 1;
        generation = a.generation + 1u;
      } else if (uint32_t(a.generation - b.generation) == 0x80000000u) {
        return false;
      } else if (nexusSettingsGenerationNewer(a.generation, b.generation)) {
        target = 1;
        generation = a.generation + 1u;
      } else {
        target = 0;
        generation = b.generation + 1u;
      }
    } else if (validA) {
      target = 1;
      generation = a.generation + 1u;
    } else if (validB) {
      target = 0;
      generation = b.generation + 1u;
    }

    NexusSettingsRecord candidate = {generation, settings};
    uint8_t bytes[NEXUS_SETTINGS_RECORD_SIZE] = {};
    if (!nexusEncodeSettingsRecord(candidate, bytes) ||
        !backend_.writeAtomic(target, bytes, sizeof(bytes))) return false;
    NexusSettingsRecord verify = {};
    if (!readSlot(target, verify) || verify.generation != generation ||
        !sameSettings(verify.settings, settings)) return false;
    saved = verify;
    return true;
  }

 private:
  bool readSlot(uint8_t slot, NexusSettingsRecord& record) {
    uint8_t bytes[NEXUS_SETTINGS_RECORD_SIZE] = {};
    return backend_.read(slot, bytes, sizeof(bytes)) &&
           nexusDecodeSettingsRecord(bytes, record);
  }

  static bool sameSettings(const NexusSettings& a, const NexusSettings& b) {
    return a.schemaVersion == b.schemaVersion &&
           a.screenIdleMs == b.screenIdleMs &&
           a.messageCooldownMs == b.messageCooldownMs &&
           a.maxGuests == b.maxGuests;
  }

  Backend& backend_;
};
