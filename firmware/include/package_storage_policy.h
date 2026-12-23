#pragma once
#include <stddef.h>

// Admission limits for a single NEXUS package upload. Keep this policy
// independent of LittleFS so the exact boundary can be exercised on host.
static const size_t NEXUS_MAX_PACKAGE_BYTES = 32768;
static const size_t NEXUS_PACKAGE_RECOVERY_RESERVE_BYTES = 8192;

inline bool nexusPackageStorageAvailable(size_t totalBytes, size_t usedBytes) {
  if (usedBytes > totalBytes) return false;
  const size_t freeBytes = totalBytes - usedBytes;
  return freeBytes >= NEXUS_MAX_PACKAGE_BYTES +
                      NEXUS_PACKAGE_RECOVERY_RESERVE_BYTES;
}

inline bool nexusPackageChunkFits(size_t receivedBytes, size_t chunkBytes) {
  return receivedBytes <= NEXUS_MAX_PACKAGE_BYTES &&
         chunkBytes <= NEXUS_MAX_PACKAGE_BYTES - receivedBytes;
}
