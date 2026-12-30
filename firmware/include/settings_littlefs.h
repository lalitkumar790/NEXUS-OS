#pragma once

#include <FS.h>
#include "settings_store.h"

// ESP8266 LittleFS adapter for the two-slot settings journal.
// A write is staged and verified before replacing one slot. The other slot
// remains untouched throughout, so interruption can at worst lose the
// candidate generation; it cannot remove the last previously committed slot.
class NexusLittleFsSettingsBackend {
 public:
  explicit NexusLittleFsSettingsBackend(fs::FS& filesystem)
      : filesystem_(filesystem) {}

  bool read(uint8_t slot, uint8_t* out, size_t length) {
    if (slot > 1 || !out || length != NEXUS_SETTINGS_RECORD_SIZE) return false;
    File file = filesystem_.open(slotPath(slot), "r");
    if (!file || file.size() != length) {
      if (file) file.close();
      return false;
    }
    const size_t count = file.read(out, length);
    const bool exact = count == length && file.available() == 0;
    file.close();
    return exact;
  }

  bool writeAtomic(uint8_t slot, const uint8_t* bytes, size_t length) {
    if (slot > 1 || !bytes || length != NEXUS_SETTINGS_RECORD_SIZE) return false;
    const char* target = slotPath(slot);
    const char* temporary = tempPath(slot);

    if (filesystem_.exists(temporary) && !filesystem_.remove(temporary)) return false;
    File file = filesystem_.open(temporary, "w");
    if (!file) return false;
    const size_t written = file.write(bytes, length);
    file.flush();
    file.close();
    if (written != length) {
      filesystem_.remove(temporary);
      return false;
    }

    uint8_t verify[NEXUS_SETTINGS_RECORD_SIZE] = {};
    if (!readPath(temporary, verify, sizeof(verify))) {
      filesystem_.remove(temporary);
      return false;
    }
    for (size_t i = 0; i < length; ++i) {
      if (verify[i] != bytes[i]) {
        filesystem_.remove(temporary);
        return false;
      }
    }

    // LittleFS rename does not replace an existing destination consistently
    // across supported core versions. Remove only the older target slot;
    // the opposite slot remains a valid recovery copy during this window.
    if (filesystem_.exists(target) && !filesystem_.remove(target)) {
      filesystem_.remove(temporary);
      return false;
    }
    if (!filesystem_.rename(temporary, target)) {
      filesystem_.remove(temporary);
      return false;
    }
    return true;
  }

 private:
  static const char* slotPath(uint8_t slot) {
    return slot == 0 ? "/settings.a" : "/settings.b";
  }

  static const char* tempPath(uint8_t slot) {
    return slot == 0 ? "/settings.a.tmp" : "/settings.b.tmp";
  }

  bool readPath(const char* path, uint8_t* out, size_t length) {
    File file = filesystem_.open(path, "r");
    if (!file || file.size() != length) {
      if (file) file.close();
      return false;
    }
    const size_t count = file.read(out, length);
    const bool exact = count == length && file.available() == 0;
    file.close();
    return exact;
  }

  fs::FS& filesystem_;
};
