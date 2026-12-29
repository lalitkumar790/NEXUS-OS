#include "../firmware/include/settings_store.h"
#include <assert.h>
#include <string.h>

struct FakeSlots {
  bool present[2];
  uint8_t data[2][NEXUS_SETTINGS_RECORD_SIZE];
  bool failWrite;
  FakeSlots() : present{false, false}, data{}, failWrite(false) {}
  bool read(uint8_t slot, uint8_t* out, size_t length) {
    if (slot > 1 || !present[slot] || length != NEXUS_SETTINGS_RECORD_SIZE) return false;
    memcpy(out, data[slot], length);
    return true;
  }
  bool writeAtomic(uint8_t slot, const uint8_t* in, size_t length) {
    if (slot > 1 || failWrite || length != NEXUS_SETTINGS_RECORD_SIZE) return false;
    uint8_t staged[NEXUS_SETTINGS_RECORD_SIZE];
    memcpy(staged, in, length);
    memcpy(data[slot], staged, length);
    present[slot] = true;
    return true;
  }
};

static void testFirstSaveAndReload() {
  FakeSlots fs;
  NexusSettingsStore<FakeSlots> store(fs);
  NexusSettingsRecord saved = {};
  NexusSettings settings = nexusDefaultSettings();
  settings.screenIdleMs = 120000;
  assert(store.save(settings, saved));
  assert(saved.generation == 1 && fs.present[0] && !fs.present[1]);
  NexusSettingsRecord loaded = {};
  assert(store.load(loaded));
  assert(loaded.generation == 1 && loaded.settings.screenIdleMs == 120000);
}

static void testAlternatingSlotsAndNewestWins() {
  FakeSlots fs;
  NexusSettingsStore<FakeSlots> store(fs);
  NexusSettingsRecord saved = {};
  NexusSettings settings = nexusDefaultSettings();
  assert(store.save(settings, saved) && saved.generation == 1);
  settings.screenIdleMs = 90000;
  assert(store.save(settings, saved) && saved.generation == 2);
  assert(fs.present[0] && fs.present[1]);
  settings.screenIdleMs = 180000;
  assert(store.save(settings, saved) && saved.generation == 3);
  NexusSettingsRecord loaded = {};
  assert(store.load(loaded));
  assert(loaded.generation == 3 && loaded.settings.screenIdleMs == 180000);
}

static void testFailedWritePreservesPreviousRecord() {
  FakeSlots fs;
  NexusSettingsStore<FakeSlots> store(fs);
  NexusSettingsRecord saved = {};
  NexusSettings settings = nexusDefaultSettings();
  assert(store.save(settings, saved));
  fs.failWrite = true;
  settings.screenIdleMs = 300000;
  assert(!store.save(settings, saved));
  fs.failWrite = false;
  NexusSettingsRecord loaded = {};
  assert(store.load(loaded));
  assert(loaded.generation == 1 && loaded.settings.screenIdleMs == 60000);
}

static void testCorruptionAndAmbiguousGenerations() {
  FakeSlots fs;
  NexusSettingsStore<FakeSlots> store(fs);
  NexusSettingsRecord saved = {};
  assert(store.save(nexusDefaultSettings(), saved));
  fs.data[0][0] ^= 0x01;
  NexusSettingsRecord loaded = {};
  assert(!store.load(loaded));
  fs.data[0][0] ^= 0x01;
  uint8_t bytes[NEXUS_SETTINGS_RECORD_SIZE] = {};
  NexusSettingsRecord conflict = {77u, nexusDefaultSettings()};
  assert(nexusEncodeSettingsRecord(conflict, bytes));
  memcpy(fs.data[0], bytes, sizeof(bytes)); fs.present[0] = true;
  conflict.settings.screenIdleMs = 120000;
  assert(nexusEncodeSettingsRecord(conflict, bytes));
  memcpy(fs.data[1], bytes, sizeof(bytes)); fs.present[1] = true;
  assert(!store.load(loaded));
  assert(!store.save(nexusDefaultSettings(), saved));
}

static void testGenerationWrap() {
  FakeSlots fs;
  NexusSettingsRecord older = {0xFFFFFFFFu, nexusDefaultSettings()};
  NexusSettingsRecord newer = {0u, nexusDefaultSettings()};
  uint8_t bytes[NEXUS_SETTINGS_RECORD_SIZE] = {};
  assert(nexusEncodeSettingsRecord(older, bytes));
  memcpy(fs.data[0], bytes, sizeof(bytes)); fs.present[0] = true;
  assert(nexusEncodeSettingsRecord(newer, bytes));
  memcpy(fs.data[1], bytes, sizeof(bytes)); fs.present[1] = true;
  NexusSettingsStore<FakeSlots> store(fs);
  NexusSettingsRecord loaded = {};
  assert(store.load(loaded) && loaded.generation == 0u);
}

static void testHalfRangeGenerationIsAmbiguous() {
  FakeSlots fs;
  uint8_t bytes[NEXUS_SETTINGS_RECORD_SIZE] = {};
  NexusSettingsRecord a = {0u, nexusDefaultSettings()};
  NexusSettingsRecord b = {0x80000000u, nexusDefaultSettings()};
  assert(nexusEncodeSettingsRecord(a, bytes));
  memcpy(fs.data[0], bytes, sizeof(bytes)); fs.present[0] = true;
  assert(nexusEncodeSettingsRecord(b, bytes));
  memcpy(fs.data[1], bytes, sizeof(bytes)); fs.present[1] = true;
  NexusSettingsStore<FakeSlots> store(fs);
  NexusSettingsRecord loaded = {};
  NexusSettingsRecord saved = {};
  assert(!store.load(loaded));
  assert(!store.save(nexusDefaultSettings(), saved));
}

int main() {
  testFirstSaveAndReload();
  testAlternatingSlotsAndNewestWins();
  testFailedWritePreservesPreviousRecord();
  testCorruptionAndAmbiguousGenerations();
  testGenerationWrap();
  testHalfRangeGenerationIsAmbiguous();
}
