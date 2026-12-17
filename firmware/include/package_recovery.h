#pragma once

// Shared, host-testable recovery state machine for package rollback.
// The filesystem adapter must provide exists(path) and rename(from, to).
enum PackageRecoveryResult {
  PackageRecoveryClean,
  PackageRecoveryCompleted,
  PackageRecoveryFailed,
  PackageRecoveryAmbiguous
};

template <typename FileSystem>
PackageRecoveryResult recoverPackageRollback(FileSystem& fs,
                                             const char* active,
                                             const char* backup,
                                             const char* swap) {
  bool hasActive = fs.exists(active);
  bool hasBackup = fs.exists(backup);
  bool hasSwap = fs.exists(swap);

  if (!hasSwap) return PackageRecoveryClean;

  // A swap marker is meaningful only alongside one unambiguous package copy.
  // Restore the backup first, then rotate the displaced version into backup.
  if (!hasActive && hasBackup) {
    if (!fs.rename(backup, active)) return PackageRecoveryFailed;
    hasActive = true;
    hasBackup = false;
  }

  if (hasActive && !hasBackup && hasSwap) {
    if (!fs.rename(swap, backup)) return PackageRecoveryFailed;
    hasBackup = true;
    hasSwap = false;
  }

  if (hasActive && hasBackup && !hasSwap) return PackageRecoveryCompleted;

  // Never delete or overwrite an ambiguous marker: it may be the last copy.
  return PackageRecoveryAmbiguous;
}
