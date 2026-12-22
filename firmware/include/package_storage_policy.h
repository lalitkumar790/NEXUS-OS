#pragma once
#include <stddef.h>
#include <stdint.h>

// Admission policy only: this does not reserve filesystem blocks.
// Keep arithmetic subtraction-based so corrupt counters cannot wrap.
static const size_t NEXUS_MAX_PACKAGE_BYTES = 32768u;
static const size_t NEXUS_PACKAGE_RECOVERY_RESERVE_BYTES = 4096u;

inline bool nexusPackageUploadAllowed(size_t totalBytes,
                                      size_t usedBytes,
                                      size_t incomingBytes,
                                      size_t maxPackageBytes = NEXUS_MAX_PACKAGE_BYTES,
                                      size_t recoveryReserveBytes = NEXUS_PACKAGE_RECOVERY_RESERVE_BYTES) {
  if (usedBytes > totalBytes || incomingBytes > maxPackageBytes) return false;
  const size_t freeBytes = totalBytes - usedBytes;
  if (recoveryReserveBytes > freeBytes) return false;
  return incomingBytes <= freeBytes - recoveryReserveBytes;
}

inline bool nexusPackageChunkAllowed(size_t receivedBytes, size_t chunkBytes,
                                     size_t maxPackageBytes = NEXUS_MAX_PACKAGE_BYTES) {
  return receivedBytes <= maxPackageBytes && chunkBytes <= maxPackageBytes - receivedBytes;
}
