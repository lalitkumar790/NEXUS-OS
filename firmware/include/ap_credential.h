#pragma once
#include <stddef.h>

static const size_t NEXUS_AP_CREDENTIAL_LENGTH = 16;

// AP credentials are generated as 16 hexadecimal characters. Reject malformed
// or truncated persisted values instead of silently starting with a weak key.
inline bool nexusApCredentialValid(const char* value, size_t length) {
  if (!value || length != NEXUS_AP_CREDENTIAL_LENGTH) return false;
  for (size_t i = 0; i < length; ++i) {
    const char c = value[i];
    const bool digit = c >= '0' && c <= '9';
    const bool lowerHex = c >= 'a' && c <= 'f';
    const bool upperHex = c >= 'A' && c <= 'F';
    if (!digit && !lowerHex && !upperHex) return false;
  }
  return true;
}
