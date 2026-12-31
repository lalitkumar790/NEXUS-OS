#include "../firmware/include/ap_credential.h"
#include <assert.h>

int main() {
  assert(nexusApCredentialValid("0123456789abcdef", 16));
  assert(nexusApCredentialValid("ABCDEF0123456789", 16));
  assert(!nexusApCredentialValid(nullptr, 16));
  assert(!nexusApCredentialValid("0123456789abcde", 15));
  assert(!nexusApCredentialValid("0123456789abcdef0", 17));
  assert(!nexusApCredentialValid("0123456789abcdeg", 16));
  assert(!nexusApCredentialValid("0123456789abcd!f", 16));
  return 0;
}
