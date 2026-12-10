// Implementation of the helpers declared in utils.h.

#include "utils.h"

#include <errno.h>
#include <stdint.h>

/// Converts a possibly negative position into a zero-based index.
uint32_t index_from_zero(int32_t position, uint32_t max) {
  if (max == 0) {
    errno = EINVAL;
    return 0;
  }

  if (position >= 0) {
    if ((uint32_t)position >= max) {
      errno = EINVAL;
      return max;
    }

    return (uint32_t)position;
  }

  uint32_t distance_from_end = (uint32_t)(-position);

  // Prevents wrap around and invalid access.
  if (distance_from_end > max) {
    errno = EINVAL;
    return 0;
  };

  return max - distance_from_end;
}

/// Swaps the pointers stored at left and right using XOR, without a temporary.
void xor_swap_pointers(void** left, void** right) {
  if ((left == nullptr || *left == nullptr) ||
      (right == nullptr || *right == nullptr)) {
    errno = EINVAL;
    return;
  }

  *left = (void*)((uintptr_t)*left ^ (uintptr_t)*right);
  *right = (void*)((uintptr_t)*right ^ (uintptr_t)*left);
  *left = (void*)((uintptr_t)*left ^ (uintptr_t)*right);
}
