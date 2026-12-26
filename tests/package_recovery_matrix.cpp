#include "../firmware/include/package_recovery.h"
#include <assert.h>
#include <string.h>

// Minimal in-memory filesystem that preserves package identity across renames.
struct RecoveryFs {
  char active[8];
  char backup[8];
  char swap[8];
  unsigned renameCalls;
  unsigned failAt;

  RecoveryFs(const char* a, const char* b, const char* s, unsigned fail = 0)
      : renameCalls(0), failAt(fail) {
    copy(active, a); copy(backup, b); copy(swap, s);
  }

  static void copy(char* out, const char* in) {
    strncpy(out, in, 7);
    out[7] = 0;
  }

  bool exists(const char* path) const {
    return strcmp(path, "active") == 0 ? active[0] != 0 :
           strcmp(path, "backup") == 0 ? backup[0] != 0 :
           strcmp(path, "swap") == 0 ? swap[0] != 0 : false;
  }

  bool rename(const char* from, const char* to) {
    ++renameCalls;
    if (failAt && renameCalls == failAt) return false;
    char* source = strcmp(from, "active") == 0 ? active :
                   strcmp(from, "backup") == 0 ? backup :
                   strcmp(from, "swap") == 0 ? swap : nullptr;
    char* target = strcmp(to, "active") == 0 ? active :
                   strcmp(to, "backup") == 0 ? backup :
                   strcmp(to, "swap") == 0 ? swap : nullptr;
    if (!source || !target || !source[0] || target[0]) return false;
    copy(target, source);
    source[0] = 0;
    return true;
  }
};

static void assertContains(const RecoveryFs& fs, const char* identity) {
  assert(strcmp(fs.active, identity) == 0 ||
         strcmp(fs.backup, identity) == 0 ||
         strcmp(fs.swap, identity) == 0);
}

static void testEveryMarkerCombination() {
  // Without a swap marker, recovery must be a no-op for all active/backup states.
  for (unsigned mask = 0; mask < 4; ++mask) {
    RecoveryFs fs((mask & 1) ? "A" : "", (mask & 2) ? "B" : "", "");
    assert(recoverPackageRollback(fs, "active", "backup", "swap") ==
           PackageRecoveryClean);
    assert(fs.renameCalls == 0);
  }

  RecoveryFs noCopies("", "", "S");
  assert(recoverPackageRollback(noCopies, "active", "backup", "swap") ==
         PackageRecoveryAmbiguous);
  assert(strcmp(noCopies.swap, "S") == 0);

  RecoveryFs backupOnly("", "B", "S");
  assert(recoverPackageRollback(backupOnly, "active", "backup", "swap") ==
         PackageRecoveryCompleted);
  assert(strcmp(backupOnly.active, "B") == 0);
  assert(strcmp(backupOnly.backup, "S") == 0);
  assert(backupOnly.swap[0] == 0);

  RecoveryFs activeOnly("A", "", "S");
  assert(recoverPackageRollback(activeOnly, "active", "backup", "swap") ==
         PackageRecoveryCompleted);
  assert(strcmp(activeOnly.active, "A") == 0);
  assert(strcmp(activeOnly.backup, "S") == 0);
  assert(activeOnly.swap[0] == 0);

  RecoveryFs both("A", "B", "S");
  assert(recoverPackageRollback(both, "active", "backup", "swap") ==
         PackageRecoveryAmbiguous);
  assert(strcmp(both.active, "A") == 0);
  assert(strcmp(both.backup, "B") == 0);
  assert(strcmp(both.swap, "S") == 0);
}

static void testRenameFailureAndRetry() {
  RecoveryFs failFirst("", "B", "S", 1);
  assert(recoverPackageRollback(failFirst, "active", "backup", "swap") ==
         PackageRecoveryFailed);
  assert(failFirst.active[0] == 0);
  assert(strcmp(failFirst.backup, "B") == 0);
  assert(strcmp(failFirst.swap, "S") == 0);
  assertContains(failFirst, "B");
  assertContains(failFirst, "S");

  RecoveryFs failSecond("", "B", "S", 2);
  assert(recoverPackageRollback(failSecond, "active", "backup", "swap") ==
         PackageRecoveryFailed);
  assert(strcmp(failSecond.active, "B") == 0);
  assert(failSecond.backup[0] == 0);
  assert(strcmp(failSecond.swap, "S") == 0);
  assertContains(failSecond, "B");
  assertContains(failSecond, "S");

  failSecond.failAt = 0;
  assert(recoverPackageRollback(failSecond, "active", "backup", "swap") ==
         PackageRecoveryCompleted);
  assert(strcmp(failSecond.active, "B") == 0);
  assert(strcmp(failSecond.backup, "S") == 0);
  assert(failSecond.swap[0] == 0);
}

int main() {
  testEveryMarkerCombination();
  testRenameFailureAndRetry();
  return 0;
}
