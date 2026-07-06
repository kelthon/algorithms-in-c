/**
 * @file linked_list.c
 * @brief Implementation of utils functions.
 *
 * This file contains the implementation of the linked list operations,
 * including insertion, removal, swapping, sorting, and iteration.
 */

#include "utils.h"

#include <errno.h>
#include <stdint.h>

/**
 * @brief Normalizes a negative index into a positive index relative to the
 * list head.
 *
 * This function returns a zero-based positive index or 0 if the index is
 * out of bounds.
 *
 * @param index The possibly negative index.
 * @param max The maximum index (i.e., the list length).
 * @returns A normalized zero-based index, or 0 if out of bounds (errno
 * set).
 */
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
