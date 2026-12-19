#pragma once
#include <stdint.h>

// Package upload policy for the constrained ESP8266 LittleFS volume.
// Keep enough free space for metadata and recovery operations after accepting
// the maximum package payload. This is a preflight policy, not a reservation.
static const uint32_t NEXUS_MAX_PACKAGE_BYTES = 32768u;
static const uint32_t NEXUS_STORAGE_RECOVERY_RESERVE_BYTES = 4096u;

inline bool nexusStorageHasReserve(uint32_t totalBytes,
                                   uint32_t usedBytes,
                                   uint32_t requiredBytes,
                                   uint32_t reserveBytes) {
  if (usedBytes > totalBytes) return false;
  const uint32_t freeBytes = totalBytes - usedBytes;
  if (requiredBytes > freeBytes) return false;
  return reserveBytes <= freeBytes - requiredBytes;
}

inline bool nexusPackageChunkFits(uint32_t receivedBytes,
                                  uint32_t chunkBytes) {
  if (receivedBytes > NEXUS_MAX_PACKAGE_BYTES) return false;
  return chunkBytes <= NEXUS_MAX_PACKAGE_BYTES - receivedBytes;
}
