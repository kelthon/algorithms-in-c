// Test suite for the sorting algorithms declared in sort.h.

#include "sort.h"

#include <criterion/criterion.h>
#include <criterion/new/assert.h>
#include <stdint.h>
#include <string.h>

typedef struct {
  bool descending;
  uint32_t comparisons;
} IntCompareContext;

typedef struct {
  void** items;
  uint32_t count;
} Slice;

/// Compares two int pointers in ascending order (or descending if configured in
/// IntCompareContext).
static int compare_ints(const void* left_value, const void* right_value,
                        void* context) {
  const int left = *(const int*)left_value;
  const int right = *(const int*)right_value;

  int diff = (left > right) - (left < right);

  if (context != nullptr) {
    IntCompareContext* ctx = (IntCompareContext*)context;
    ctx->comparisons++;
    if (ctx->descending) {
      diff = -diff;
    }
  }

  return diff;
}

/// Compares two C-string pointers lexicographically.
static int compare_strings(const void* left_value, const void* right_value,
                           void* context) {
  (void)context;
  return strcmp((const char*)left_value, (const char*)right_value);
}

/// Counts invocations to verify compare is not called when sorting is a no-op.
static int compare_counting_only(const void* left_value,
                                 const void* right_value, void* context) {
  (void)left_value;
  (void)right_value;
  uint32_t* calls = (uint32_t*)context;
  (*calls)++;
  return 0;
}

/// Sorts each Slice internally via qsort_adapter before comparing their
/// smallest elements, exercising nested (reentrant) qsort_adapter calls.
static int compare_slices_reentrant(const void* left_value,
                                    const void* right_value, void* context) {
  const Slice* left = (const Slice*)left_value;
  const Slice* right = (const Slice*)right_value;

  // Nested calls must not clobber the outer adapter state.
  qsort_adapter(left->items, left->count, compare_ints, nullptr);
  qsort_adapter(right->items, right->count, compare_ints, nullptr);

  int left_min = *(const int*)left->items[0];
  int right_min = *(const int*)right->items[0];
  int diff = (left_min > right_min) - (left_min < right_min);

  if (context != nullptr) {
    uint32_t* outer_calls = (uint32_t*)context;
    (*outer_calls)++;
  }

  return diff;
}

TestSuite(qsort_adapter);

Test(qsort_adapter, sorts_unsorted_integers_ascending) {
  int values[] = {42, -7, 0, 15, -3, 99, 8};
  void* argv[] = {&values[0], &values[1], &values[2], &values[3],
                  &values[4], &values[5], &values[6]};
  const int expected[] = {-7, -3, 0, 8, 15, 42, 99};
  const uint32_t argc = sizeof(argv) / sizeof(argv[0]);

  void* result = qsort_adapter(argv, argc, compare_ints, nullptr);

  cr_assert(eq(ptr, result, argv));
  for (uint32_t i = 0; i < argc; i++) {
    cr_expect(eq(int, *(const int*)argv[i], expected[i]));
  }
}

Test(qsort_adapter, preserves_already_sorted_array) {
  int values[] = {-10, 0, 5, 12, 30};
  void* argv[] = {&values[0], &values[1], &values[2], &values[3], &values[4]};
  const int expected[] = {-10, 0, 5, 12, 30};
  const uint32_t argc = sizeof(argv) / sizeof(argv[0]);

  void* result = qsort_adapter(argv, argc, compare_ints, nullptr);

  cr_assert(eq(ptr, result, argv));
  for (uint32_t i = 0; i < argc; i++) {
    cr_expect(eq(int, *(const int*)argv[i], expected[i]));
  }
}

Test(qsort_adapter, sorts_reverse_ordered_array) {
  int values[] = {50, 40, 30, 20, 10};
  void* argv[] = {&values[0], &values[1], &values[2], &values[3], &values[4]};
  const int expected[] = {10, 20, 30, 40, 50};
  const uint32_t argc = sizeof(argv) / sizeof(argv[0]);

  void* result = qsort_adapter(argv, argc, compare_ints, nullptr);

  cr_assert(eq(ptr, result, argv));
  for (uint32_t i = 0; i < argc; i++) {
    cr_expect(eq(int, *(const int*)argv[i], expected[i]));
  }
}

Test(qsort_adapter, handles_duplicate_values) {
  int values[] = {3, 1, 2, 1, 3, 2};
  void* argv[] = {&values[0], &values[1], &values[2],
                  &values[3], &values[4], &values[5]};
  const int expected[] = {1, 1, 2, 2, 3, 3};
  const uint32_t argc = sizeof(argv) / sizeof(argv[0]);

  void* result = qsort_adapter(argv, argc, compare_ints, nullptr);

  cr_assert(eq(ptr, result, argv));
  for (uint32_t i = 0; i < argc; i++) {
    cr_expect(eq(int, *(const int*)argv[i], expected[i]));
  }
}

Test(qsort_adapter, handles_all_equal_elements) {
  int values[] = {7, 7, 7, 7};
  void* argv[] = {&values[0], &values[1], &values[2], &values[3]};
  const uint32_t argc = sizeof(argv) / sizeof(argv[0]);

  void* result = qsort_adapter(argv, argc, compare_ints, nullptr);

  cr_assert(eq(ptr, result, argv));
  for (uint32_t i = 0; i < argc; i++) {
    cr_expect(eq(int, *(const int*)argv[i], 7));
  }
}

Test(qsort_adapter, forwards_context_for_descending_sort) {
  int values[] = {4, 1, 9, -2, 7};
  void* argv[] = {&values[0], &values[1], &values[2], &values[3], &values[4]};
  const int expected[] = {9, 7, 4, 1, -2};
  const uint32_t argc = sizeof(argv) / sizeof(argv[0]);
  IntCompareContext ctx = {.descending = true, .comparisons = 0};

  void* result = qsort_adapter(argv, argc, compare_ints, &ctx);

  cr_assert(eq(ptr, result, argv));
  cr_expect(gt(u32, ctx.comparisons, 0));
  for (uint32_t i = 0; i < argc; i++) {
    cr_expect(eq(int, *(const int*)argv[i], expected[i]));
  }
}

Test(qsort_adapter, sorts_strings) {
  char s0[] = "delta";
  char s1[] = "alpha";
  char s2[] = "charlie";
  char s3[] = "bravo";
  void* argv[] = {s0, s1, s2, s3};
  char* expected[] = {s1, s3, s2, s0};
  const uint32_t argc = sizeof(argv) / sizeof(argv[0]);

  void* result = qsort_adapter(argv, argc, compare_strings, nullptr);

  cr_assert(eq(ptr, result, argv));
  for (uint32_t i = 0; i < argc; i++) {
    cr_expect(eq(str, (char*)argv[i], expected[i]));
  }
}

Test(qsort_adapter, single_element_is_noop) {
  int value = 99;
  void* argv[] = {&value};
  uint32_t calls = 0;

  void* result = qsort_adapter(argv, 1, compare_counting_only, &calls);

  cr_assert(eq(ptr, result, argv));
  cr_expect(eq(ptr, argv[0], &value));
  cr_expect(eq(u32, calls, 0));
}

Test(qsort_adapter, zero_elements_is_noop) {
  int value = 99;
  void* argv[] = {&value};
  uint32_t calls = 0;

  void* result = qsort_adapter(argv, 0, compare_counting_only, &calls);

  cr_assert(eq(ptr, result, argv));
  cr_expect(eq(ptr, argv[0], &value));
  cr_expect(eq(u32, calls, 0));
}

Test(qsort_adapter, null_argv_returns_null) {
  uint32_t calls = 0;

  void* result = qsort_adapter(nullptr, 5, compare_counting_only, &calls);

  cr_expect(eq(ptr, result, nullptr));
  cr_expect(eq(u32, calls, 0));
}

Test(qsort_adapter, null_compare_leaves_array_untouched) {
  int values[] = {30, 10, 20};
  void* argv[] = {&values[0], &values[1], &values[2]};

  void* result = qsort_adapter(argv, 3, nullptr, nullptr);

  cr_assert(eq(ptr, result, argv));
  cr_expect(eq(int, *(const int*)argv[0], 30));
  cr_expect(eq(int, *(const int*)argv[1], 10));
  cr_expect(eq(int, *(const int*)argv[2], 20));
}

Test(qsort_adapter, supports_nested_reentrant_calls) {
  int a_vals[] = {30, 10, 20};
  int b_vals[] = {5, 1, 9};
  int c_vals[] = {100, 4, 50};

  void* a_items[] = {&a_vals[0], &a_vals[1], &a_vals[2]};
  void* b_items[] = {&b_vals[0], &b_vals[1], &b_vals[2]};
  void* c_items[] = {&c_vals[0], &c_vals[1], &c_vals[2]};

  Slice slices[] = {
      {.items = a_items, .count = 3},
      {.items = b_items, .count = 3},
      {.items = c_items, .count = 3},
  };
  void* argv[] = {&slices[0], &slices[1], &slices[2]};
  uint32_t outer_calls = 0;

  void* result =
      qsort_adapter(argv, 3, compare_slices_reentrant, &outer_calls);

  cr_assert(eq(ptr, result, argv));
  cr_expect(gt(u32, outer_calls, 0));

  // Outer order by minimum element: b (1), c (4), a (10).
  cr_expect(eq(ptr, argv[0], &slices[1]));
  cr_expect(eq(ptr, argv[1], &slices[2]));
  cr_expect(eq(ptr, argv[2], &slices[0]));

  // Each inner slice must also be sorted ascending.
  cr_expect(eq(int, *(const int*)slices[1].items[0], 1));
  cr_expect(eq(int, *(const int*)slices[1].items[1], 5));
  cr_expect(eq(int, *(const int*)slices[1].items[2], 9));

  cr_expect(eq(int, *(const int*)slices[2].items[0], 4));
  cr_expect(eq(int, *(const int*)slices[2].items[1], 50));
  cr_expect(eq(int, *(const int*)slices[2].items[2], 100));

  cr_expect(eq(int, *(const int*)slices[0].items[0], 10));
  cr_expect(eq(int, *(const int*)slices[0].items[1], 20));
  cr_expect(eq(int, *(const int*)slices[0].items[2], 30));
}

Test(qsort_adapter, matches_sort_algorithm_callback_signature) {
  SortAlgorithmCallback* algorithm = qsort_adapter;
  int values[] = {3, 1, 2};
  void* argv[] = {&values[0], &values[1], &values[2]};

  void* result = algorithm(argv, 3, compare_ints, nullptr);

  cr_assert(eq(ptr, result, argv));
  cr_expect(eq(int, *(const int*)argv[0], 1));
  cr_expect(eq(int, *(const int*)argv[1], 2));
  cr_expect(eq(int, *(const int*)argv[2], 3));
}
