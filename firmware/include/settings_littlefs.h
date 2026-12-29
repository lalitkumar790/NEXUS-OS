#pragma once
#include <LittleFS.h>
#include "settings_store.h"
#include <string.h>

// LittleFS adapter for the two-slot settings journal. Each update is staged in
// a temporary file and verified before the older/invalid target slot is
// replaced. The other slot remains the recovery copy across interruption.
template <typename Fs>
class NexusLittleFsSettingsBackend {
 public:
  explicit NexusLittleFsSettingsBackend(Fs& fs) : fs_(fs) {}

  bool read(uint8_t slot, uint8_t* out, size_t length) {
    if (slot > 1 || length != NEXUS_SETTINGS_RECORD_SIZE) return false;
    const char* path = slot == 0 ? "/settings.a" : "/settings.b";
    File file = fs_.open(path, "r");
    if (!file || file.size() != length) {
      if (file) file.close();
      return false;
    }
    const size_t count = file.read(out, length);
    file.close();
    return count == length;
  }

  bool writeAtomic(uint8_t slot, const uint8_t* data, size_t length) {
    if (slot > 1 || length != NEXUS_SETTINGS_RECORD_SIZE) return false;
    const char* path = slot == 0 ? "/settings.a" : "/settings.b";
    const char* temp = slot == 0 ? "/settings.a.tmp" : "/settings.b.tmp";
    if (fs_.exists(temp) && !fs_.remove(temp)) return false;

    File file = fs_.open(temp, "w");
    if (!file) return false;
    const size_t written = file.write(data, length);
    file.flush();
    file.close();
    if (written != length) {
      fs_.remove(temp);
      return false;
    }

    uint8_t check[NEXUS_SETTINGS_RECORD_SIZE] = {};
    File verify = fs_.open(temp, "r");
    const bool verified = verify && verify.size() == length &&
                          verify.read(check, length) == length &&
                          memcmp(check, data, length) == 0;
    if (verify) verify.close();
    if (!verified) {
      fs_.remove(temp);
      return false;
    }

    // The settings store always writes the older or invalid slot. The other
    // slot therefore remains intact if removal or rename is interrupted.
    if (fs_.exists(path) && !fs_.remove(path)) {
      fs_.remove(temp);
      return false;
    }
    if (!fs_.rename(temp, path)) {
      fs_.remove(temp);
      return false;
    }
    return true;
  }

 private:
  Fs& fs_;
};
