// Test suites for the helpers declared in utils.h.

#include "utils.h"

#include <criterion/criterion.h>
#include <criterion/new/assert.h>
#include <errno.h>

/// Clears errno so a stale value from setup code can't make a test pass.
static void reset_errno(void) { errno = 0; }

TestSuite(index_from_zero, .init = reset_errno);

Test(index_from_zero, negative_index_valid) {
  cr_assert(eq(u32, index_from_zero(-1, 6), 5));
  cr_assert(eq(int, errno, 0));
}

// -6 on a 6-element list lands exactly on index 0: the last position
// before the distance from the end would exceed the list length.
Test(index_from_zero, negative_index_at_boundary) {
  cr_assert(eq(u32, index_from_zero(-6, 6), 0));
  cr_assert(eq(int, errno, 0));
}

// -7 goes one past the head; guards the wrap-around check in
// index_from_zero (distance_from_end > max).
Test(index_from_zero, negative_index_out_of_bounds) {
  cr_assert(eq(u32, index_from_zero(-7, 6), 0));
  cr_assert(eq(int, errno, EINVAL));
}

Test(index_from_zero, positive_index_valid) {
  cr_assert(eq(u32, index_from_zero(0, 6), 0));
  cr_assert(eq(int, errno, 0));
}

Test(index_from_zero, positive_index_middle) {
  cr_assert(eq(u32, index_from_zero(3, 6), 3));
  cr_assert(eq(int, errno, 0));
}

Test(index_from_zero, positive_index_at_boundary) {
  cr_assert(eq(u32, index_from_zero(5, 6), 5));
  cr_assert(eq(int, errno, 0));
}

// index == max is already out of bounds (valid indices are 0..max-1); the
// function still returns max instead of clamping, callers must check errno.
Test(index_from_zero, positive_index_out_of_bounds) {
  cr_assert(eq(u32, index_from_zero(6, 6), 6));
  cr_assert(eq(int, errno, EINVAL));
}

Test(index_from_zero, max_zero) {
  cr_assert(eq(u32, index_from_zero(0, 0), 0));
  cr_assert(eq(int, errno, EINVAL));
}

Test(index_from_zero, negative_max_zero) {
  cr_assert(eq(u32, index_from_zero(-1, 0), 0));
  cr_assert(eq(int, errno, EINVAL));
}

TestSuite(xor_swap_pointers, .init = reset_errno);

Test(xor_swap_pointers, valid_values) {
  int left_value = 8;
  int right_value = 1;
  int* left = &left_value;
  int* right = &right_value;

  xor_swap_pointers((void**)&left, (void**)&right);

  cr_expect(eq(int, errno, 0));
  cr_expect(eq(ptr, left, &right_value));
  cr_expect(eq(ptr, right, &left_value));
}

Test(xor_swap_pointers, null_left) {
  int value = 5;
  int* pointer = &value;

  xor_swap_pointers(nullptr, (void**)&pointer);

  cr_expect(eq(int, errno, EINVAL));
  cr_expect(eq(ptr, pointer, &value), "right must be left untouched");
}

Test(xor_swap_pointers, null_right) {
  int value = 5;
  int* pointer = &value;

  xor_swap_pointers((void**)&pointer, nullptr);

  cr_expect(eq(int, errno, EINVAL));
  cr_expect(eq(ptr, pointer, &value), "left must be left untouched");
}

// The XOR trick zeroes the value when both arguments alias the same
// variable (x ^= x), so the function must detect it and do nothing.
Test(xor_swap_pointers, same_address) {
  int value = 5;
  int* pointer = &value;

  xor_swap_pointers((void**)&pointer, (void**)&pointer);

  cr_expect(eq(ptr, pointer, &value));
}

// Distinct variables holding the same address: swapping is a no-op, and
// must not corrupt either pointer.
Test(xor_swap_pointers, equal_values) {
  int value = 5;
  int* left = &value;
  int* right = &value;

  xor_swap_pointers((void**)&left, (void**)&right);

  cr_expect(eq(ptr, left, &value));
  cr_expect(eq(ptr, right, &value));
}
