#pragma once
#include "settings.h"
#include <stddef.h>
#include <stdint.h>

// Two-slot settings journal record. Serialization is explicit so compiler
// padding and target endianness cannot change the on-flash representation.
static const uint32_t NEXUS_SETTINGS_RECORD_MAGIC = 0x4E585354u;
static const size_t NEXUS_SETTINGS_RECORD_SIZE = 21u;

inline uint32_t nexusSettingsCrc32(const uint8_t* data, size_t length) {
  uint32_t crc = 0xFFFFFFFFu;
  for (size_t i = 0; i < length; ++i) {
    crc ^= data[i];
    for (uint8_t bit = 0; bit < 8; ++bit)
      crc = (crc >> 1) ^ ((crc & 1u) ? 0xEDB88320u : 0u);
  }
  return crc ^ 0xFFFFFFFFu;
}

inline void nexusWriteU16(uint8_t* out, uint16_t value) {
  out[0] = uint8_t(value);
  out[1] = uint8_t(value >> 8);
}

inline void nexusWriteU32(uint8_t* out, uint32_t value) {
  out[0] = uint8_t(value);
  out[1] = uint8_t(value >> 8);
  out[2] = uint8_t(value >> 16);
  out[3] = uint8_t(value >> 24);
}

inline uint16_t nexusReadU16(const uint8_t* in) {
  return uint16_t(in[0]) | (uint16_t(in[1]) << 8);
}

inline uint32_t nexusReadU32(const uint8_t* in) {
  return uint32_t(in[0]) | (uint32_t(in[1]) << 8) |
         (uint32_t(in[2]) << 16) | (uint32_t(in[3]) << 24);
}

struct NexusSettingsRecord {
  uint32_t generation;
  NexusSettings settings;
};

inline bool nexusEncodeSettingsRecord(const NexusSettingsRecord& record,
                                      uint8_t out[NEXUS_SETTINGS_RECORD_SIZE]) {
  if (!nexusSettingsValid(record.settings)) return false;
  nexusWriteU32(out, NEXUS_SETTINGS_RECORD_MAGIC);
  nexusWriteU32(out + 4, record.generation);
  nexusWriteU16(out + 8, record.settings.schemaVersion);
  nexusWriteU32(out + 10, record.settings.screenIdleMs);
  nexusWriteU16(out + 14, record.settings.messageCooldownMs);
  out[16] = record.settings.maxGuests;
  nexusWriteU32(out + 17, nexusSettingsCrc32(out, 17));
  return true;
}

inline bool nexusDecodeSettingsRecord(
    const uint8_t in[NEXUS_SETTINGS_RECORD_SIZE], NexusSettingsRecord& record) {
  if (nexusReadU32(in) != NEXUS_SETTINGS_RECORD_MAGIC ||
      nexusReadU32(in + 17) != nexusSettingsCrc32(in, 17))
    return false;
  NexusSettings candidate = {
      nexusReadU16(in + 8), nexusReadU32(in + 10),
      nexusReadU16(in + 14), in[16]};
  if (!nexusSettingsValid(candidate)) return false;
  record.generation = nexusReadU32(in + 4);
  record.settings = candidate;
  return true;
}

// Serial-number arithmetic: valid across uint32 generation wrap, provided
// successive writes never differ by 2^31 or more.
inline bool nexusSettingsGenerationNewer(uint32_t a, uint32_t b) {
  return a != b && uint32_t(a - b) < 0x80000000u;
}
