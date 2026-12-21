#pragma once
#include <stdint.h>

// Debounces a single-key matrix scan without depending on Arduino or I2C.
// update() reports both press and release transitions; transition == 0 is release.
class KeypadDebouncer {
  char candidate_;
  char stable_;
  uint32_t changedAt_;

 public:
  static const uint32_t DebounceMs = 35;

  KeypadDebouncer() : candidate_(0), stable_(0), changedAt_(0) {}

  bool update(char raw, uint32_t now, char& transition) {
    transition = 0;
    if (raw != candidate_) {
      candidate_ = raw;
      changedAt_ = now;
      return false;
    }
    if (candidate_ == stable_ ||
        static_cast<uint32_t>(now - changedAt_) < DebounceMs) {
      return false;
    }
    stable_ = candidate_;
    transition = stable_;
    return true;
  }

  char stableKey() const { return stable_; }
};
