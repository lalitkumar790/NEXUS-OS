#pragma once
#include <stdint.h>

// Fixed-capacity cooperative timer service. Handles are invalidated on removal,
// clear(), and slot reuse. A run() pass never executes tasks created mid-pass.
class Scheduler {
 public:
  using Callback = void (*)();
  using TaskId = uint32_t;
  static const TaskId InvalidTask = 0;

 private:
  struct Task {
    Callback fn;
    uint32_t period;
    uint32_t last;
    uint32_t generation;
    bool active;
  };

  Task tasks[8] = {};
  uint8_t count = 0;
  uint32_t nextGeneration = 1;

  uint32_t generation() {
    // The upper 24 bits of a handle carry the generation.
    if (nextGeneration == 0 || nextGeneration > 0x00ffffffu) {
      nextGeneration = 1;
    }
    return nextGeneration++;
  }

 public:
  // Returns a stable handle, or InvalidTask when arguments/capacity are invalid.
  TaskId addTask(Callback fn, uint32_t period, uint32_t now) {
    if (!fn || !period) return InvalidTask;
    for (uint8_t i = 0; i < 8; ++i) {
      if (!tasks[i].active) {
        const uint32_t gen = generation();
        tasks[i] = {fn, period, now, gen, true};
        ++count;
        return (gen << 8) | static_cast<uint32_t>(i + 1);
      }
    }
    return InvalidTask;
  }

  // Compatibility API for existing callers that only need success/failure.
  bool add(Callback fn, uint32_t period, uint32_t now) {
    return addTask(fn, period, now) != InvalidTask;
  }

  bool remove(TaskId id) {
    const uint8_t slot = static_cast<uint8_t>(id & 0xffu);
    const uint32_t gen = id >> 8;
    if (slot == 0 || slot > 8 || gen == 0) return false;
    Task &task = tasks[slot - 1];
    if (!task.active || task.generation != gen) return false;
    task.active = false;
    task.fn = nullptr;
    task.generation = generation();
    --count;
    return true;
  }

  void clear() {
    for (uint8_t i = 0; i < 8; ++i) {
      tasks[i].active = false;
      tasks[i].fn = nullptr;
      tasks[i].generation = generation();
    }
    count = 0;
  }

  void run(uint32_t now) {
    uint32_t passGeneration[8];
    for (uint8_t i = 0; i < 8; ++i) {
      passGeneration[i] = tasks[i].active ? tasks[i].generation : 0;
    }
    for (uint8_t i = 0; i < 8; ++i) {
      Task &task = tasks[i];
      if (passGeneration[i] == 0 || !task.active ||
          task.generation != passGeneration[i]) continue;
      if (static_cast<uint32_t>(now - task.last) >= task.period) {
        Callback callback = task.fn;
        task.last = now;  // No unbounded catch-up after a delayed loop.
        if (callback) callback();
      }
    }
  }

  uint8_t size() const { return count; }
};
