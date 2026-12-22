#pragma once
#include <stdint.h>

// Tracks PCF8574 scan health independently of Arduino/I2C for host tests.
class KeypadIoStatus {
  uint32_t failures_;
  bool online_;

 public:
  KeypadIoStatus() : failures_(0), online_(false) {}

  void success() { online_ = true; }

  void failure() {
    online_ = false;
    if (failures_ != UINT32_MAX) ++failures_;
  }

  bool online() const { return online_; }
  uint32_t failures() const { return failures_; }
};
