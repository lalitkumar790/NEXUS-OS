#include "../firmware/include/package_storage_policy.h"
#include <assert.h>
#include <stddef.h>

int main() {
  const size_t minimum = NEXUS_MAX_PACKAGE_BYTES +
                         NEXUS_PACKAGE_RECOVERY_RESERVE_BYTES;
  assert(nexusPackageStorageAvailable(minimum, 0));
  assert(nexusPackageStorageAvailable(minimum + 100, 100));
  assert(!nexusPackageStorageAvailable(minimum - 1, 0));
  assert(!nexusPackageStorageAvailable(100, 101));
  assert(nexusPackageChunkFits(0, NEXUS_MAX_PACKAGE_BYTES));
  assert(nexusPackageChunkFits(NEXUS_MAX_PACKAGE_BYTES, 0));
  assert(!nexusPackageChunkFits(NEXUS_MAX_PACKAGE_BYTES, 1));
  assert(!nexusPackageChunkFits(NEXUS_MAX_PACKAGE_BYTES + 1, 0));
  assert(nexusPackageChunkFits(32760, 8));
  assert(!nexusPackageChunkFits(32760, 9));
  return 0;
}
