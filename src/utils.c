// Implementation of the helpers declared in utils.h.

#include "utils.h"

#include <errno.h>
#include <stdint.h>

/// Converts a possibly negative position into a zero-based index.
bool index_normalize(int32_t position, uint32_t max, uint32_t* index) {
  if (index == nullptr) {
    errno = EINVAL;
    return false;
  }

  if (max == 0) {
    errno = ERANGE;
    return false;
  }

  if (position >= 0) {
    if ((uint32_t)position >= max) {
      errno = ERANGE;
      return false;
    }
    *index = (uint32_t)position;
    return true;
  }

  uint32_t distance_from_end = -(uint32_t)position;

  // Prevents wrap around and invalid access.
  if (distance_from_end > max) {
    errno = ERANGE;
    return false;
  }

  *index = max - distance_from_end;
  return true;
}
