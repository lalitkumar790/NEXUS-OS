#pragma once

// Host-testable recovery for a staged package uninstall.
// The filesystem adapter supplies exists(path) and rename(from, to).
enum PackageRemovalRecoveryResult {
  PackageRemovalRecoveryClean,
  PackageRemovalRecoveryRestored,
  PackageRemovalRecoveryFailed,
  PackageRemovalRecoveryAmbiguous
};

template <typename FileSystem>
PackageRemovalRecoveryResult recoverPackageRemoval(FileSystem& fs,
                                                    const char* active,
                                                    const char* marker) {
  const bool hasActive = fs.exists(active);
  const bool hasMarker = fs.exists(marker);

  if (!hasMarker) return PackageRemovalRecoveryClean;
  if (hasActive) return PackageRemovalRecoveryAmbiguous;
  if (!fs.rename(marker, active)) return PackageRemovalRecoveryFailed;
  return PackageRemovalRecoveryRestored;
}
