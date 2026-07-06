// Implementation of the index helper declared in utils.h.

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
