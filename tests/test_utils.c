// Test suites for the helpers declared in utils.h.

#include "utils.h"

#include <criterion/criterion.h>
#include <criterion/new/assert.h>
#include <errno.h>

/// Clears errno so a stale value from setup code can't make a test pass.
static void reset_errno(void) {
  errno = 0;
}

TestSuite(index_from_zero, .init = reset_errno);

Test(index_from_zero, negative_index_valid) {
  uint32_t index = 0;

  cr_assert(index_from_zero(-1, 6, &index));
  cr_expect(eq(u32, index, 5));
  cr_expect(eq(int, errno, 0));
}

// -6 on a 6-element list lands exactly on index 0: the last position
// before the distance from the end would exceed the list length.
Test(index_from_zero, negative_index_at_boundary) {
  uint32_t index = 99;

  cr_assert(index_from_zero(-6, 6, &index));
  cr_expect(eq(u32, index, 0));
  cr_expect(eq(int, errno, 0));
}

// -7 goes one past the head; guards the wrap-around check in
// index_from_zero (distance_from_end > max).
Test(index_from_zero, negative_index_out_of_bounds) {
  uint32_t index = 99;

  cr_assert(not(index_from_zero(-7, 6, &index)));
  cr_expect(eq(u32, index, 99), "output must be left untouched on failure");
  cr_expect(eq(int, errno, EINVAL));
}

Test(index_from_zero, positive_index_valid) {
  uint32_t index = 99;

  cr_assert(index_from_zero(0, 6, &index));
  cr_expect(eq(u32, index, 0));
  cr_expect(eq(int, errno, 0));
}

Test(index_from_zero, positive_index_middle) {
  uint32_t index = 0;

  cr_assert(index_from_zero(3, 6, &index));
  cr_expect(eq(u32, index, 3));
  cr_expect(eq(int, errno, 0));
}

Test(index_from_zero, positive_index_at_boundary) {
  uint32_t index = 0;

  cr_assert(index_from_zero(5, 6, &index));
  cr_expect(eq(u32, index, 5));
  cr_expect(eq(int, errno, 0));
}

// index == max is already out of bounds (valid indices are 0..max-1).
Test(index_from_zero, positive_index_out_of_bounds) {
  uint32_t index = 99;

  cr_assert(not(index_from_zero(6, 6, &index)));
  cr_expect(eq(u32, index, 99), "output must be left untouched on failure");
  cr_expect(eq(int, errno, EINVAL));
}

Test(index_from_zero, max_zero) {
  uint32_t index = 99;

  cr_assert(not(index_from_zero(0, 0, &index)));
  cr_expect(eq(u32, index, 99), "output must be left untouched on failure");
  cr_expect(eq(int, errno, EINVAL));
}

Test(index_from_zero, negative_max_zero) {
  uint32_t index = 99;

  cr_assert(not(index_from_zero(-1, 0, &index)));
  cr_expect(eq(u32, index, 99), "output must be left untouched on failure");
  cr_expect(eq(int, errno, EINVAL));
}

Test(index_from_zero, null_output) {
  cr_assert(not(index_from_zero(0, 6, nullptr)));
  cr_expect(eq(int, errno, EINVAL));
}

// Regression (#4): negating INT32_MIN as signed int32_t is UB; converting
// to uint32_t first keeps the negation well defined under UBSan.
Test(index_from_zero, int32_min_out_of_bounds) {
  uint32_t index = 99;

  cr_assert(not(index_from_zero(INT32_MIN, 6, &index)));
  cr_expect(eq(u32, index, 99), "output must be left untouched on failure");
  cr_expect(eq(int, errno, EINVAL));
}
