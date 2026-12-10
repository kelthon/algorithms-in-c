// Test suite for the linked list API declared in linked_list.h.

#include "linked_list.h"

#include <criterion/criterion.h>
#include <criterion/new/assert.h>
#include <errno.h>
#include <stdlib.h>

Test(linked_list, create_list) {
  List* list = list_create();
  cr_assert(ne(list, nullptr), "List should be created successfully");
  cr_expect(eq(u64, list_length(list), 0), "New list should be empty");
  cr_assert(list_is_empty(list) == true, "list_is_empty should return true");
  list_delete(&list);
}

Test(linked_list, push_single_element) {
  List* list = list_create();
  int value = 42;

  bool result = list_push(list, &value);
  cr_assert(result == true, "Push should succeed");
  cr_assert(eq(u64, list_length(list), 1), "List should have 1 element");

  int* retrieved_out = nullptr;
  list_get(list, 0, (void**)&retrieved_out);
  int retrieved = *retrieved_out;

  cr_expect(eq(int, retrieved, 42), "Value should be 42");

  list_delete(&list);
}

Test(linked_list, push_multiple_elements) {
  List* list = list_create();
  int values[] = {10, 20, 30};

  for (int i = 0; i < 3; i++) {
    bool result = list_push(list, &values[i]);
    cr_assert(result == true, "Push should succeed");
  }

  cr_assert(eq(u64, list_length(list), 3), "List should have 3 elements");
  list_delete(&list);
}

Test(linked_list, append_element) {
  List* list = list_create();
  int value1 = 10;
  int value2 = 20;

  list_push(list, &value1);
  list_append(list, &value2);

  cr_assert(eq(u64, list_length(list), 2), "List should have 2 elements");
  list_delete(&list);
}

Test(linked_list, pop_element) {
  List* list = list_create();
  int value = 42;

  list_push(list, &value);
  int* popped_out = nullptr;
  bool result = list_pop(list, (void**)&popped_out);
  int popped = *popped_out;

  cr_expect(result == true, "Pop should succeed");
  cr_assert(eq(int, popped, 42), "Popped value should be 42");
  cr_expect(list_is_empty(list) == true, "List should be empty");

  list_delete(&list);
}

Test(linked_list, get_by_index) {
  List* list = list_create();
  int values[] = {10, 20, 30};

  for (int i = 0; i < 3; i++) {
    list_push(list, &values[i]);
  }

  int* retrieved_out = nullptr;
  bool result = list_get(list, 1, (void**)&retrieved_out);
  cr_expect(result == true, "Get should succeed");

  int retrieved = *retrieved_out;
  cr_assert(eq(int, retrieved, 20), "Value at index 1 should be 20");

  list_delete(&list);
}

Test(linked_list, insert_at_index) {
  List* list = list_create();
  int v1 = 10, v2 = 30, v_insert = 20;

  list_push(list, &v1);
  list_push(list, &v2);
  list_insert(list, 1, &v_insert);

  cr_assert(eq(u64, list_length(list), 3), "List should have 3 elements");

  int* retrieved_out = nullptr;
  list_get(list, 1, (void**)&retrieved_out);
  int retrieved = *retrieved_out;

  cr_assert(eq(int, retrieved, 20), "Inserted value should be at index 1");

  list_delete(&list);
}

// Disabled until list_from/list_copy are implemented (declared in the
// header, but not yet defined in linked_list.c).
/*
Test(linked_list, list_from) {
  int values[] = {5, 10, 15, 20};
  const void *argv[] = {&values[0], &values[1], &values[2], &values[3]};

  List *list = list_from(4, argv);
  cr_assert_not_null(list, "list_from should create a list");
  cr_assert_eq(list_length(list), 4, "List should have 4 elements");

  list_delete(&list);
}

Test(linked_list, list_copy) {
  List *original = list_create();
  int values[] = {1, 2, 3};

  for (int i = 0; i < 3; i++) {
    list_push(original, &values[i]);
  }

  List *copy = list_copy(original);
  cr_assert_not_null(copy, "Copy should be created");
  cr_assert_eq(list_length(copy), list_length(original),
               "Copy should have same length");

  list_delete(&original);
  list_delete(&copy);
}
*/

/// Builds a list holding pointers to values[0..count-1], in that order.
static List* list_from_values(int values[], uint32_t count) {
  List* list = list_create();
  for (uint32_t i = 0; i < count; i++) {
    cr_assert(list_append(list, &values[i]), "list_append(%u) failed", i);
  }
  return list;
}

/// Reads the int stored at position, failing the test if list_get fails.
static int list_get_int(const List* list, int position) {
  int* out = nullptr;
  cr_assert(list_get(list, position, (void**)&out), "list_get(%d) failed",
            position);
  return *out;
}

// Regression: list_append used to compute length - 1 on an empty list
// (wrapping to UINT32_MAX) and never linked the first node.
Test(linked_list, append_to_empty_list) {
  int values[] = {1, 2, 3};
  List* list = list_create();

  for (int i = 0; i < 3; i++) {
    cr_assert(list_append(list, &values[i]));
  }

  cr_assert(eq(u32, list_length(list), 3));
  for (int i = 0; i < 3; i++) {
    cr_expect(eq(int, list_get_int(list, i), values[i]));
  }

  list_delete(&list);
}

// Regression: list_get/list_insert checked errno after index_from_zero
// without clearing it, so a stale EINVAL from an earlier failed call made
// valid operations fail.
Test(linked_list, stale_errno_does_not_break_valid_calls) {
  int values[] = {1, 2, 3};
  int extra = 9;
  List* list = list_from_values(values, 3);
  int* out = nullptr;

  errno = EINVAL;
  cr_expect(list_get(list, 1, (void**)&out));

  errno = EINVAL;
  cr_expect(list_insert(list, 1, &extra));

  list_delete(&list);
}

TestSuite(list_reverse);

Test(list_reverse, multiple_elements) {
  int values[] = {1, 2, 3, 4};
  List* list = list_from_values(values, 4);

  list_reverse(list);

  cr_assert(eq(u32, list_length(list), 4));
  for (int i = 0; i < 4; i++) {
    cr_expect(eq(int, list_get_int(list, i), values[3 - i]));
  }

  list_delete(&list);
}

Test(list_reverse, two_elements) {
  int values[] = {1, 2};
  List* list = list_from_values(values, 2);

  list_reverse(list);

  cr_expect(eq(int, list_get_int(list, 0), 2));
  cr_expect(eq(int, list_get_int(list, 1), 1));

  list_delete(&list);
}

Test(list_reverse, single_element) {
  int value = 42;
  List* list = list_create();
  list_push(list, &value);

  list_reverse(list);

  cr_assert(eq(u32, list_length(list), 1));
  cr_expect(eq(int, list_get_int(list, 0), 42));

  list_delete(&list);
}

// Reversing twice must restore the original order; catches links that are
// lost or duplicated during the first pass.
Test(list_reverse, twice_restores_order) {
  int values[] = {1, 2, 3};
  List* list = list_from_values(values, 3);

  list_reverse(list);
  list_reverse(list);

  for (int i = 0; i < 3; i++) {
    cr_expect(eq(int, list_get_int(list, i), values[i]));
  }

  list_delete(&list);
}

// The list keeps working after a reverse: the new tail must end in nullptr
// so append/pop don't walk into the old links.
Test(list_reverse, list_usable_after_reverse) {
  int values[] = {1, 2, 3};
  int extra = 4;
  List* list = list_from_values(values, 3);

  list_reverse(list);

  cr_assert(list_append(list, &extra));
  cr_expect(eq(int, list_get_int(list, -1), 4));
  cr_expect(eq(int, list_get_int(list, -2), 1));

  int* popped = nullptr;
  cr_assert(list_pop(list, (void**)&popped));
  cr_expect(eq(int, *popped, 3));

  list_delete(&list);
}

Test(list_reverse, empty_list_stays_empty) {
  List* list = list_create();

  list_reverse(list);

  cr_expect(list_is_empty(list));
  cr_expect(eq(u32, list_length(list), 0));

  list_delete(&list);
}

Test(list_reverse, null_list) {
  errno = 0;
  list_reverse(nullptr);
  cr_expect(eq(int, errno, EINVAL));
}

#define MAX_VISITS 8

/// What record_visit saw, passed to list_foreach as its context.
typedef struct {
  uint32_t count;
  int values[MAX_VISITS];
  uint32_t indices[MAX_VISITS];
} Visits;

/// Records each element's value and index into the Visits context.
static void record_visit(void* data, uint32_t index, void* context) {
  Visits* visits = context;
  if (visits->count < MAX_VISITS) {
    visits->values[visits->count] = *(int*)data;
    visits->indices[visits->count] = index;
  }
  visits->count++;
}

/// Adds each element to the int pointed to by context.
static void sum_values(void* data, uint32_t index, void* context) {
  (void)index;
  *(int*)context += *(int*)data;
}

TestSuite(list_foreach);

Test(list_foreach, visits_every_element_in_order) {
  int values[] = {10, 20, 30};
  List* list = list_from_values(values, 3);
  Visits visits = {0};

  list_foreach(list, record_visit, &visits);

  cr_assert(eq(u32, visits.count, 3));
  for (uint32_t i = 0; i < 3; i++) {
    cr_expect(eq(int, visits.values[i], values[i]));
    cr_expect(eq(u32, visits.indices[i], i));
  }

  list_delete(&list);
}

// Two traversals with separate contexts must not share state: the reason
// the context parameter exists instead of file-level variables.
Test(list_foreach, context_is_per_call) {
  int values[] = {1, 2, 3};
  List* list = list_from_values(values, 3);
  int first_sum = 0;
  int second_sum = 100;

  list_foreach(list, sum_values, &first_sum);
  list_foreach(list, sum_values, &second_sum);

  cr_expect(eq(int, first_sum, 6));
  cr_expect(eq(int, second_sum, 106));

  list_delete(&list);
}

Test(list_foreach, single_element) {
  int value = 42;
  List* list = list_create();
  list_push(list, &value);
  Visits visits = {0};

  list_foreach(list, record_visit, &visits);

  cr_assert(eq(u32, visits.count, 1));
  cr_expect(eq(int, visits.values[0], 42));
  cr_expect(eq(u32, visits.indices[0], 0));

  list_delete(&list);
}

Test(list_foreach, does_not_modify_list) {
  int values[] = {1, 2, 3};
  List* list = list_from_values(values, 3);
  Visits visits = {0};

  list_foreach(list, record_visit, &visits);

  cr_assert(eq(u32, list_length(list), 3));
  for (int i = 0; i < 3; i++) {
    cr_expect(eq(int, list_get_int(list, i), values[i]));
  }

  list_delete(&list);
}

Test(list_foreach, empty_list_never_calls_back) {
  List* list = list_create();
  Visits visits = {0};

  list_foreach(list, record_visit, &visits);

  cr_expect(eq(u32, visits.count, 0));

  list_delete(&list);
}

Test(list_foreach, null_list) {
  Visits visits = {0};

  errno = 0;
  list_foreach(nullptr, record_visit, &visits);

  cr_expect(eq(int, errno, EINVAL));
  cr_expect(eq(u32, visits.count, 0));
}

Test(list_foreach, null_callback) {
  int value = 1;
  List* list = list_create();
  list_push(list, &value);

  errno = 0;
  list_foreach(list, nullptr, nullptr);
  cr_expect(eq(int, errno, EINVAL));

  list_delete(&list);
}

/// Counts how many times the destroy callback ran, for ownership checks.
static int destroyed_count;

/// Destroy callback for heap-allocated ints: frees and counts each call.
static void free_and_count(void** data) {
  free(*data);
  *data = nullptr;
  destroyed_count++;
}

/// Heap-allocates an int so the list can own it via a destroy callback.
static int* new_int(int value) {
  int* data = malloc(sizeof(int));
  cr_assert(ne(ptr, data, nullptr));
  // cr_assert already aborts on nullptr; the check keeps -fanalyzer quiet.
  if (data != nullptr) {
    *data = value;
  }
  return data;
}

TestSuite(list_clear);

Test(list_clear, empties_the_list) {
  int values[] = {1, 2, 3};
  List* list = list_from_values(values, 3);

  list_clear(list);

  cr_expect(list_is_empty(list));
  cr_expect(eq(u32, list_length(list), 0));

  list_delete(&list);
}

// Clearing must leave the list reusable: head has to be reset, or the next
// push links to a freed node (use-after-free / double free under valgrind).
Test(list_clear, list_is_reusable_after_clear) {
  int values[] = {1, 2, 3};
  int extra = 42;
  List* list = list_from_values(values, 3);

  list_clear(list);
  cr_assert(list_push(list, &extra));

  cr_expect(eq(u32, list_length(list), 1));
  cr_expect(eq(int, list_get_int(list, 0), 42));

  list_delete(&list);
}

Test(list_clear, empty_list) {
  List* list = list_create();

  list_clear(list);

  cr_expect(list_is_empty(list));
  cr_expect(eq(u32, list_length(list), 0));

  list_delete(&list);
}

Test(list_clear, twice_in_a_row) {
  int values[] = {1, 2};
  List* list = list_from_values(values, 2);

  list_clear(list);
  list_clear(list);

  cr_expect(list_is_empty(list));

  list_delete(&list);
}

Test(list_clear, calls_destroy_for_each_element) {
  List* list = list_create();
  list_set_destroy_callback(list, free_and_count);
  for (int i = 0; i < 3; i++) {
    cr_assert(list_push(list, new_int(i)));
  }

  list_clear(list);

  cr_expect(eq(int, destroyed_count, 3));

  list_delete(&list);
  cr_expect(eq(int, destroyed_count, 3), "delete after clear frees nothing");
}

// Without a destroy callback the caller keeps ownership: clear must free
// only the nodes, never the data.
Test(list_clear, without_destroy_keeps_data) {
  int values[] = {1, 2, 3};
  List* list = list_from_values(values, 3);

  list_clear(list);

  for (int i = 0; i < 3; i++) {
    cr_expect(eq(int, values[i], i + 1));
  }

  list_delete(&list);
}

Test(list_clear, null_list) {
  list_clear(nullptr);  // must not crash
}

TestSuite(list_delete);

Test(list_delete, sets_caller_pointer_to_null) {
  int values[] = {1, 2, 3};
  List* list = list_from_values(values, 3);

  list_delete(&list);

  cr_expect(eq(ptr, list, nullptr));
}

Test(list_delete, empty_list) {
  List* list = list_create();

  list_delete(&list);

  cr_expect(eq(ptr, list, nullptr));
}

Test(list_delete, calls_destroy_for_each_element) {
  List* list = list_create();
  list_set_destroy_callback(list, free_and_count);
  for (int i = 0; i < 4; i++) {
    cr_assert(list_push(list, new_int(i)));
  }

  list_delete(&list);

  cr_expect(eq(int, destroyed_count, 4));
}

// Popping with an output pointer hands ownership back to the caller, so
// delete must destroy only the elements still in the list.
Test(list_delete, popped_data_is_not_destroyed) {
  List* list = list_create();
  list_set_destroy_callback(list, free_and_count);
  for (int i = 0; i < 3; i++) {
    cr_assert(list_push(list, new_int(i)));
  }

  int* popped = nullptr;
  cr_assert(list_pop(list, (void**)&popped));
  list_delete(&list);

  cr_expect(eq(int, destroyed_count, 2));
  cr_expect(eq(int, *popped, 2), "popped value must still be readable");
  free(popped);
}

// A second delete on the same variable is a no-op because the first one
// nulled it; this is the point of taking List** instead of List*.
Test(list_delete, twice_on_same_variable) {
  List* list = list_create();

  list_delete(&list);
  list_delete(&list);

  cr_expect(eq(ptr, list, nullptr));
}

Test(list_delete, null_arguments) {
  List* list = nullptr;

  list_delete(&list);  // *list == nullptr
  list_delete(nullptr);  // list == nullptr
}

TestSuite(list_swap);

Test(list_swap, swaps_two_elements) {
  int values[] = {1, 2, 3};
  List* list = list_from_values(values, 3);

  cr_assert(list_swap(list, 0, 2));

  cr_expect(eq(int, list_get_int(list, 0), 3));
  cr_expect(eq(int, list_get_int(list, 1), 2));
  cr_expect(eq(int, list_get_int(list, 2), 1));

  list_delete(&list);
}

Test(list_swap, adjacent_elements) {
  int values[] = {1, 2, 3};
  List* list = list_from_values(values, 3);

  cr_assert(list_swap(list, 1, 2));

  cr_expect(eq(int, list_get_int(list, 1), 3));
  cr_expect(eq(int, list_get_int(list, 2), 2));

  list_delete(&list);
}

Test(list_swap, negative_indices) {
  int values[] = {1, 2, 3};
  List* list = list_from_values(values, 3);

  cr_assert(list_swap(list, -1, 0));

  cr_expect(eq(int, list_get_int(list, 0), 3));
  cr_expect(eq(int, list_get_int(list, 2), 1));

  list_delete(&list);
}

// -1 and length - 1 name the same element: a no-op that still succeeds.
Test(list_swap, same_element) {
  int values[] = {1, 2, 3};
  List* list = list_from_values(values, 3);

  cr_assert(list_swap(list, 1, 1));
  cr_assert(list_swap(list, -1, 2));

  for (int i = 0; i < 3; i++) {
    cr_expect(eq(int, list_get_int(list, i), values[i]));
  }

  list_delete(&list);
}

// Swapping exchanges data pointers, not values: the caller's variables
// must stay untouched.
Test(list_swap, does_not_touch_caller_data) {
  int values[] = {1, 2};
  List* list = list_from_values(values, 2);

  cr_assert(list_swap(list, 0, 1));

  cr_expect(eq(int, values[0], 1));
  cr_expect(eq(int, values[1], 2));

  list_delete(&list);
}

Test(list_swap, out_of_bounds) {
  int values[] = {1, 2, 3};
  List* list = list_from_values(values, 3);

  errno = 0;
  cr_expect(not(list_swap(list, 0, 3)));
  cr_expect(eq(int, errno, EINVAL));

  // -4 is past the head; index_from_zero maps it to 0, which must not be
  // mistaken for a valid index.
  errno = 0;
  cr_expect(not(list_swap(list, -4, 1)));
  cr_expect(eq(int, errno, EINVAL));

  // Same out-of-bounds index on both sides is still an error.
  errno = 0;
  cr_expect(not(list_swap(list, 7, 7)));
  cr_expect(eq(int, errno, EINVAL));

  for (int i = 0; i < 3; i++) {
    cr_expect(eq(int, list_get_int(list, i), values[i]), "list unchanged");
  }

  list_delete(&list);
}

Test(list_swap, empty_list) {
  List* list = list_create();

  errno = 0;
  cr_expect(not(list_swap(list, 0, 0)));
  cr_expect(eq(int, errno, EINVAL));

  list_delete(&list);
}

Test(list_swap, null_list) {
  errno = 0;
  cr_expect(not(list_swap(nullptr, 0, 1)));
  cr_expect(eq(int, errno, EINVAL));
}
