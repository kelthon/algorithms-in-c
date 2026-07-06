// Test suite for the index_from_zero helper declared in utils.h.

#include "utils.h"
#include <criterion/criterion.h>
#include <errno.h>

void setup(void) { errno = 0; }

void teardown(void) {}

TestSuite(index_from_zero, .init = setup, .fini = teardown);

Test(index_from_zero, negative_index_valid) {
  errno = 0;
  cr_assert_eq(index_from_zero(-1, 6), 5, "");
  cr_assert_eq(errno, 0, "");
}

// -6 on a 6-element list lands exactly on index 0: the last position
// before the distance from the end would exceed the list length.
Test(index_from_zero, negative_index_at_boundary) {
  errno = 0;
  cr_assert_eq(index_from_zero(-6, 6), 0, "");
  cr_assert_eq(errno, 0, "");
}

// -7 goes one past the head; guards the wrap-around check in
// index_from_zero (distance_from_end > max).
Test(index_from_zero, negative_index_out_of_bounds) {
  errno = 0;
  cr_assert_eq(index_from_zero(-7, 6), 0, "");
  cr_assert_eq(errno, EINVAL, "");
}

Test(index_from_zero, positive_index_valid) {
  errno = 0;
  cr_assert_eq(index_from_zero(0, 6), 0, "");
  cr_assert_eq(errno, 0, "");
}

Test(index_from_zero, positive_index_middle) {
  errno = 0;
  cr_assert_eq(index_from_zero(3, 6), 3, "");
  cr_assert_eq(errno, 0, "");
}

Test(index_from_zero, positive_index_at_boundary) {
  errno = 0;
  cr_assert_eq(index_from_zero(5, 6), 5, "");
  cr_assert_eq(errno, 0, "");
}

// index == max is already out of bounds (valid indices are 0..max-1); the
// function still returns max instead of clamping, callers must check errno.
Test(index_from_zero, positive_index_out_of_bounds) {
  errno = 0;
  cr_assert_eq(index_from_zero(6, 6), 6, "");
  cr_assert_eq(errno, EINVAL, "");
}

Test(index_from_zero, max_zero) {
  errno = 0;
  cr_assert_eq(index_from_zero(0, 0), 0, "");
  cr_assert_eq(errno, EINVAL, "");
}

Test(index_from_zero, negative_max_zero) {
  errno = 0;
  cr_assert_eq(index_from_zero(-1, 0), 0, "");
  cr_assert_eq(errno, EINVAL, "");
}
