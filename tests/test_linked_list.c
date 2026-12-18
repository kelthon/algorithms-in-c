// Test suite for the linked list API declared in linked_list.h.

#include "linked_list.h"

#include <criterion/criterion.h>
#include <criterion/new/assert.h>
#include <errno.h>
#include <stdlib.h>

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

Test(linked_list, create_list) {
  List* list = list_create();

  cr_assert(ne(ptr, list, nullptr));
  cr_expect(eq(u32, list_length(list), 0));
  cr_expect(list_is_empty(list));

  list_delete(&list);
}

Test(linked_list, push_single_element) {
  int value = 42;
  List* list = list_create();

  cr_assert(list_push(list, &value));

  cr_assert(eq(u32, list_length(list), 1));
  cr_expect(eq(int, list_get_int(list, 0), 42));

  list_delete(&list);
}

// list_push inserts at the head, so the last pushed value comes first.
Test(linked_list, push_multiple_elements) {
  int values[] = {10, 20, 30};
  List* list = list_create();

  for (int i = 0; i < 3; i++) {
    cr_assert(list_push(list, &values[i]));
  }

  cr_assert(eq(u32, list_length(list), 3));
  cr_expect(eq(int, list_get_int(list, 0), 30));
  cr_expect(eq(int, list_get_int(list, 1), 20));
  cr_expect(eq(int, list_get_int(list, 2), 10));

  list_delete(&list);
}

Test(linked_list, append_element) {
  int first = 10;
  int second = 20;
  List* list = list_create();

  cr_assert(list_push(list, &first));
  cr_assert(list_append(list, &second));

  cr_assert(eq(u32, list_length(list), 2));
  cr_expect(eq(int, list_get_int(list, 0), 10));
  cr_expect(eq(int, list_get_int(list, 1), 20));

  list_delete(&list);
}

Test(linked_list, pop_element) {
  int value = 42;
  List* list = list_create();
  cr_assert(list_push(list, &value));

  int* popped = nullptr;
  cr_assert(list_pop(list, (void**)&popped));

  cr_expect(eq(ptr, popped, &value));
  cr_expect(list_is_empty(list));
  cr_expect(eq(u32, list_length(list), 0));

  list_delete(&list);
}

Test(linked_list, get_by_index) {
  int values[] = {10, 20, 30};
  List* list = list_from_values(values, 3);

  int* got = nullptr;
  cr_assert(list_get(list, 1, (void**)&got));
  cr_expect(eq(ptr, got, &values[1]));

  list_delete(&list);
}

Test(linked_list, insert_at_index) {
  int values[] = {10, 30};
  int inserted = 20;
  List* list = list_from_values(values, 2);

  cr_assert(list_insert(list, 1, &inserted));

  cr_assert(eq(u32, list_length(list), 3));
  cr_expect(eq(int, list_get_int(list, 0), 10));
  cr_expect(eq(int, list_get_int(list, 1), 20));
  cr_expect(eq(int, list_get_int(list, 2), 30));

  list_delete(&list);
}

Test(linked_list, list_from) {
  int values[] = {5, 10, 15, 20};
  void* const argv[] = {&values[0], &values[1], &values[2], &values[3]};

  List* list = list_from(4, argv);
  cr_assert(ne(ptr, list, nullptr));
  cr_assert(eq(u32, list_length(list), 4));
  for (int i = 0; i < 4; i++) {
    cr_expect(eq(int, list_get_int(list, i), values[i]));
  }

  list_delete(&list);
}

Test(linked_list, list_copy_shallow) {
  int values[] = {1, 2, 3};
  List* original = list_from_values(values, 3);

  List* copy = list_copy(original, nullptr, nullptr);
  cr_assert(ne(ptr, copy, nullptr));
  cr_assert(eq(u32, list_length(copy), list_length(original)));
  for (int i = 0; i < 3; i++) {
    cr_expect(eq(int, list_get_int(copy, i), values[i]));
  }

  list_delete(&original);
  list_delete(&copy);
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

// Regression: list_get/list_insert checked errno after index_normalize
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
  errno = 0;
  list_clear(nullptr);  // must not crash
  cr_expect(eq(int, errno, EINVAL));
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

  list_delete(&list);    // *list == nullptr
  list_delete(nullptr);  // list == nullptr
}

TestSuite(list_swap);

// Regression (#5): list_swap mutates the list, so its parameter must be
// non-const List*.
static_assert(_Generic(&list_swap,
              bool (*)(List*, int, int): true,
              default: false),
              "list_swap must take non-const List*");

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
  cr_expect(eq(int, errno, ERANGE));

  // -4 is past the head; index_normalize maps it to 0, which must not be
  // mistaken for a valid index.
  errno = 0;
  cr_expect(not(list_swap(list, -4, 1)));
  cr_expect(eq(int, errno, ERANGE));

  // Same out-of-bounds index on both sides is still an error.
  errno = 0;
  cr_expect(not(list_swap(list, 7, 7)));
  cr_expect(eq(int, errno, ERANGE));

  for (int i = 0; i < 3; i++) {
    cr_expect(eq(int, list_get_int(list, i), values[i]), "list unchanged");
  }

  list_delete(&list);
}

Test(list_swap, empty_list) {
  List* list = list_create();

  errno = 0;
  cr_expect(not(list_swap(list, 0, 0)));
  cr_expect(eq(int, errno, ENOENT));

  list_delete(&list);
}

Test(list_swap, null_list) {
  errno = 0;
  cr_expect(not(list_swap(nullptr, 0, 1)));
  cr_expect(eq(int, errno, EINVAL));
}

TestSuite(list_get);

Test(list_get, negative_index) {
  int values[] = {1, 2, 3};
  List* list = list_from_values(values, 3);

  cr_expect(eq(int, list_get_int(list, -1), 3));
  cr_expect(eq(int, list_get_int(list, -3), 1));

  list_delete(&list);
}

Test(list_get, out_of_bounds) {
  int values[] = {1, 2, 3};
  List* list = list_from_values(values, 3);
  int* out = nullptr;

  errno = 0;
  cr_expect(not(list_get(list, 3, (void**)&out)));
  cr_expect(eq(int, errno, ERANGE));

  errno = 0;
  cr_expect(not(list_get(list, -4, (void**)&out)));
  cr_expect(eq(int, errno, ERANGE));

  cr_expect(eq(ptr, out, nullptr), "output must be left untouched");

  list_delete(&list);
}

Test(list_get, empty_list) {
  List* list = list_create();
  int* out = nullptr;

  errno = 0;
  cr_expect(not(list_get(list, 0, (void**)&out)));
  cr_expect(eq(int, errno, ENOENT));

  list_delete(&list);
}

Test(list_get, null_arguments) {
  int value = 1;
  List* list = list_create();
  cr_assert(list_push(list, &value));
  int* out = nullptr;

  errno = 0;
  cr_expect(not(list_get(list, 0, nullptr)));
  cr_expect(eq(int, errno, EINVAL));

  errno = 0;
  cr_expect(not(list_get(nullptr, 0, (void**)&out)));
  cr_expect(eq(int, errno, EINVAL));

  list_delete(&list);
}

TestSuite(list_insert_edges);

Test(list_insert_edges, at_head) {
  int values[] = {2, 3};
  int first = 1;
  List* list = list_from_values(values, 2);

  cr_assert(list_insert(list, 0, &first));

  cr_expect(eq(int, list_get_int(list, 0), 1));
  cr_expect(eq(u32, list_length(list), 3));

  list_delete(&list);
}

// -1 names the current last element, so the new value lands before it.
Test(list_insert_edges, negative_position) {
  int values[] = {1, 3};
  int middle = 2;
  List* list = list_from_values(values, 2);

  cr_assert(list_insert(list, -1, &middle));

  for (int i = 0; i < 3; i++) {
    cr_expect(eq(int, list_get_int(list, i), i + 1));
  }

  list_delete(&list);
}

Test(list_insert_edges, negative_position_at_head) {
  int values[] = {2, 3};
  int first = 1;
  List* list = list_from_values(values, 2);

  errno = 0;
  cr_assert(list_insert(list, -2, &first));
  cr_expect(eq(int, errno, 0));
  cr_expect(eq(u32, list_length(list), 3));
  for (int i = 0; i < 3; i++) {
    cr_expect(eq(int, list_get_int(list, i), i + 1));
  }

  list_delete(&list);
}

Test(list_insert_edges, at_end) {
  int values[] = {1, 2};
  int last = 3;
  List* list = list_from_values(values, 2);

  errno = 0;
  cr_assert(list_insert(list, 2, &last));
  cr_expect(eq(int, errno, 0));
  cr_expect(eq(u32, list_length(list), 3));
  for (int i = 0; i < 3; i++) {
    cr_expect(eq(int, list_get_int(list, i), i + 1));
  }

  list_delete(&list);
}

Test(list_insert_edges, into_empty_list) {
  int value = 1;
  List* list = list_create();

  errno = 0;
  cr_assert(list_insert(list, 0, &value));
  cr_expect(eq(int, errno, 0));
  cr_expect(eq(u32, list_length(list), 1));
  cr_expect(eq(int, list_get_int(list, 0), 1));

  list_delete(&list);
}

Test(list_insert_edges, into_empty_list_out_of_bounds) {
  int value = 1;
  List* list = list_create();

  errno = 0;
  cr_expect(not(list_insert(list, 1, &value)));
  cr_expect(eq(int, errno, ERANGE));

  errno = 0;
  cr_expect(not(list_insert(list, -1, &value)));
  cr_expect(eq(int, errno, ERANGE));

  cr_expect(list_is_empty(list));

  list_delete(&list);
}

Test(list_insert_edges, out_of_bounds) {
  int values[] = {1, 2};
  int extra = 9;
  List* list = list_from_values(values, 2);

  errno = 0;
  cr_expect(not(list_insert(list, 3, &extra)));
  cr_expect(eq(int, errno, ERANGE));

  errno = 0;
  cr_expect(not(list_insert(list, 5, &extra)));
  cr_expect(eq(int, errno, ERANGE));

  errno = 0;
  cr_expect(not(list_insert(list, -3, &extra)));
  cr_expect(eq(int, errno, ERANGE));

  cr_expect(eq(u32, list_length(list), 2));

  list_delete(&list);
}

TestSuite(null_arguments);

Test(null_arguments, push_append_insert) {
  int value = 1;
  List* list = list_create();

  errno = 0;
  cr_expect(not(list_push(list, nullptr)));
  cr_expect(eq(int, errno, EINVAL));

  errno = 0;
  cr_expect(not(list_append(list, nullptr)));
  cr_expect(eq(int, errno, EINVAL));

  errno = 0;
  cr_expect(not(list_insert(list, 0, nullptr)));
  cr_expect(eq(int, errno, EINVAL));

  errno = 0;
  cr_expect(not(list_push(nullptr, &value)));
  cr_expect(eq(int, errno, EINVAL));

  cr_expect(list_is_empty(list));

  list_delete(&list);
}

Test(null_arguments, length_and_is_empty) {
  errno = 0;
  cr_expect(eq(u32, list_length(nullptr), 0));
  cr_expect(eq(int, errno, EINVAL));

  cr_expect(list_is_empty(nullptr));
}

Test(null_arguments, set_destroy_callback) {
  errno = 0;
  list_set_destroy_callback(nullptr, free_and_count);  // must not crash
  cr_expect(eq(int, errno, EINVAL));
}

TestSuite(list_pop);

Test(list_pop, pops_in_head_order) {
  int values[] = {1, 2, 3};
  List* list = list_from_values(values, 3);
  int* popped = nullptr;

  for (int i = 0; i < 3; i++) {
    cr_assert(list_pop(list, (void**)&popped));
    cr_expect(eq(int, *popped, values[i]));
  }
  cr_expect(list_is_empty(list));

  list_delete(&list);
}

Test(list_pop, empty_list) {
  List* list = list_create();
  int* popped = nullptr;

  errno = 0;
  cr_expect(not(list_pop(list, (void**)&popped)));
  cr_expect(eq(int, errno, ENOENT));

  list_delete(&list);
}

// Without an output pointer the caller can't take the data back, so the
// destroy callback frees it.
Test(list_pop, without_output_destroys_data) {
  List* list = list_create();
  list_set_destroy_callback(list, free_and_count);
  cr_assert(list_push(list, new_int(1)));

  cr_assert(list_pop(list, nullptr));
  cr_expect(eq(int, destroyed_count, 1));

  list_delete(&list);
}

TestSuite(list_remove_at);

Test(list_remove_at, head) {
  int values[] = {1, 2, 3};
  List* list = list_from_values(values, 3);
  int* removed = nullptr;

  cr_assert(list_remove_at(list, 0, (void**)&removed));

  cr_expect(eq(ptr, removed, &values[0]));
  cr_expect(eq(u32, list_length(list), 2));
  cr_expect(eq(int, list_get_int(list, 0), 2));

  list_delete(&list);
}

Test(list_remove_at, middle) {
  int values[] = {1, 2, 3};
  List* list = list_from_values(values, 3);
  int* removed = nullptr;

  cr_assert(list_remove_at(list, 1, (void**)&removed));

  cr_expect(eq(ptr, removed, &values[1]));
  cr_expect(eq(u32, list_length(list), 2));
  cr_expect(eq(int, list_get_int(list, 0), 1));
  cr_expect(eq(int, list_get_int(list, 1), 3));

  list_delete(&list);
}

Test(list_remove_at, tail) {
  int values[] = {1, 2, 3};
  int extra = 4;
  List* list = list_from_values(values, 3);
  int* removed = nullptr;

  cr_assert(list_remove_at(list, 2, (void**)&removed));

  cr_expect(eq(ptr, removed, &values[2]));
  cr_expect(eq(u32, list_length(list), 2));
  // The new tail must end in nullptr, or append walks into the freed node.
  cr_assert(list_append(list, &extra));
  cr_expect(eq(int, list_get_int(list, -1), 4));

  list_delete(&list);
}

Test(list_remove_at, negative_index) {
  int values[] = {1, 2, 3};
  List* list = list_from_values(values, 3);
  int* removed = nullptr;

  cr_assert(list_remove_at(list, -1, (void**)&removed));

  cr_expect(eq(ptr, removed, &values[2]));
  cr_expect(eq(u32, list_length(list), 2));

  list_delete(&list);
}

Test(list_remove_at, negative_index_at_head) {
  int values[] = {1, 2, 3};
  List* list = list_from_values(values, 3);
  int* removed = nullptr;

  errno = 0;
  cr_assert(list_remove_at(list, -3, (void**)&removed));
  cr_expect(eq(int, errno, 0));
  cr_expect(eq(ptr, removed, &values[0]));
  cr_expect(eq(u32, list_length(list), 2));
  cr_expect(eq(int, list_get_int(list, 0), 2));
  cr_expect(eq(int, list_get_int(list, 1), 3));

  list_delete(&list);
}

Test(list_remove_at, negative_index_single_element) {
  int value = 42;
  List* list = list_create();
  cr_assert(list_push(list, &value));
  int* removed = nullptr;

  errno = 0;
  cr_assert(list_remove_at(list, -1, (void**)&removed));
  cr_expect(eq(int, errno, 0));
  cr_expect(eq(ptr, removed, &value));
  cr_expect(list_is_empty(list));

  list_delete(&list);
}

Test(list_remove_at, out_of_bounds) {
  int values[] = {1, 2, 3};
  List* list = list_from_values(values, 3);
  int* removed = nullptr;

  errno = 0;
  cr_expect(not(list_remove_at(list, 3, (void**)&removed)));
  cr_expect(eq(int, errno, ERANGE));

  // -4 is past the head; index_normalize maps it to 0, which must not be
  // mistaken for a valid head removal.
  errno = 0;
  cr_expect(not(list_remove_at(list, -4, (void**)&removed)));
  cr_expect(eq(int, errno, ERANGE));
  cr_expect(eq(ptr, removed, nullptr));
  cr_expect(eq(u32, list_length(list), 3));

  list_delete(&list);
}

Test(list_remove_at, empty_list) {
  List* list = list_create();
  int* removed = nullptr;

  errno = 0;
  cr_expect(not(list_remove_at(list, 0, (void**)&removed)));
  cr_expect(eq(int, errno, ENOENT));

  list_delete(&list);
}

Test(list_remove_at, without_output_destroys_data) {
  List* list = list_create();
  list_set_destroy_callback(list, free_and_count);
  for (int i = 0; i < 3; i++) {
    cr_assert(list_push(list, new_int(i)));
  }

  cr_assert(list_remove_at(list, 1, nullptr));
  cr_expect(eq(int, destroyed_count, 1));

  list_delete(&list);
}

/// Compares two ints by value; context is unused.
static int compare_ints(const void* left, const void* right, void* context) {
  (void)context;
  return *(const int*)left - *(const int*)right;
}

/// Matches when |left - right| <= *(int*)context.
static int compare_ints_within(const void* left, const void* right,
                               void* context) {
  int diff = *(const int*)left - *(const int*)right;
  int tolerance = *(const int*)context;
  return (diff >= -tolerance && diff <= tolerance) ? 0 : diff;
}

TestSuite(list_remove_value);

Test(list_remove_value, head) {
  int values[] = {1, 2, 3};
  int target = 1;
  List* list = list_from_values(values, 3);
  int* removed = nullptr;

  cr_assert(list_remove_value(list, &target, compare_ints, nullptr,
                              (void**)&removed));
  cr_expect(eq(ptr, removed, &values[0]));
  cr_expect(eq(u32, list_length(list), 2));
  cr_expect(eq(int, list_get_int(list, 0), 2));
  cr_expect(eq(int, list_get_int(list, 1), 3));

  list_delete(&list);
}

Test(list_remove_value, middle) {
  int values[] = {1, 2, 3};
  int target = 2;
  List* list = list_from_values(values, 3);
  int* removed = nullptr;

  cr_assert(list_remove_value(list, &target, compare_ints, nullptr,
                              (void**)&removed));
  cr_expect(eq(ptr, removed, &values[1]));
  cr_expect(eq(u32, list_length(list), 2));
  cr_expect(eq(int, list_get_int(list, 0), 1));
  cr_expect(eq(int, list_get_int(list, 1), 3));

  list_delete(&list);
}

Test(list_remove_value, tail) {
  int values[] = {1, 2, 3};
  int target = 3;
  int extra = 4;
  List* list = list_from_values(values, 3);
  int* removed = nullptr;

  cr_assert(list_remove_value(list, &target, compare_ints, nullptr,
                              (void**)&removed));
  cr_expect(eq(ptr, removed, &values[2]));
  cr_expect(eq(u32, list_length(list), 2));
  // The new tail must end in nullptr, or append walks into the freed node.
  cr_assert(list_append(list, &extra));
  cr_expect(eq(int, list_get_int(list, -1), 4));

  list_delete(&list);
}

Test(list_remove_value, single_element) {
  int value = 42;
  int target = 42;
  List* list = list_create();
  cr_assert(list_push(list, &value));
  int* removed = nullptr;

  cr_assert(list_remove_value(list, &target, compare_ints, nullptr,
                              (void**)&removed));
  cr_expect(eq(ptr, removed, &value));
  cr_expect(list_is_empty(list));
  cr_expect(eq(u32, list_length(list), 0));

  list_delete(&list);
}

Test(list_remove_value, removes_only_first_match) {
  int values[] = {1, 2, 2, 3};
  int target = 2;
  List* list = list_from_values(values, 4);
  int* removed = nullptr;

  cr_assert(list_remove_value(list, &target, compare_ints, nullptr,
                              (void**)&removed));
  cr_expect(eq(ptr, removed, &values[1]));
  cr_expect(eq(u32, list_length(list), 3));
  cr_expect(eq(int, list_get_int(list, 0), 1));
  cr_expect(eq(int, list_get_int(list, 1), 2));
  cr_expect(eq(int, list_get_int(list, 2), 3));

  list_delete(&list);
}

Test(list_remove_value, forwards_context) {
  int values[] = {10, 20, 30};
  int target = 22;
  int tolerance = 3;
  List* list = list_from_values(values, 3);
  int* removed = nullptr;

  cr_assert(list_remove_value(list, &target, compare_ints_within, &tolerance,
                              (void**)&removed));
  cr_expect(eq(ptr, removed, &values[1]));
  cr_expect(eq(u32, list_length(list), 2));

  list_delete(&list);
}

Test(list_remove_value, not_found) {
  int values[] = {1, 2, 3};
  int target = 9;
  List* list = list_from_values(values, 3);
  int* removed = nullptr;

  errno = 0;
  cr_expect(not(list_remove_value(list, &target, compare_ints, nullptr,
                                  (void**)&removed)));
  cr_expect(eq(int, errno, ENOENT));
  cr_expect(eq(ptr, removed, nullptr));
  cr_expect(eq(u32, list_length(list), 3));

  list_delete(&list);
}

Test(list_remove_value, empty_and_null_list) {
  List* list = list_create();
  int target = 1;
  int* removed = nullptr;

  errno = 0;
  cr_expect(not(list_remove_value(list, &target, compare_ints, nullptr,
                                  (void**)&removed)));
  cr_expect(eq(int, errno, ENOENT));

  errno = 0;
  cr_expect(not(list_remove_value(nullptr, &target, compare_ints, nullptr,
                                  (void**)&removed)));
  cr_expect(eq(int, errno, EINVAL));

  list_delete(&list);
}

Test(list_remove_value, null_comparator) {
  int values[] = {1, 2, 3};
  int target = 2;
  List* list = list_from_values(values, 3);
  int* removed = nullptr;

  errno = 0;
  cr_expect(not(
      list_remove_value(list, &target, nullptr, nullptr, (void**)&removed)));
  cr_expect(eq(int, errno, EINVAL));
  cr_expect(eq(ptr, removed, nullptr));
  cr_expect(eq(u32, list_length(list), 3));

  list_delete(&list);
}

Test(list_remove_value, without_output_destroys_data) {
  List* list = list_create();
  list_set_destroy_callback(list, free_and_count);
  for (int i = 0; i < 3; i++) {
    cr_assert(list_append(list, new_int(i)));
  }

  int target = 1;
  cr_assert(list_remove_value(list, &target, compare_ints, nullptr, nullptr));
  cr_expect(eq(int, destroyed_count, 1));
  cr_expect(eq(u32, list_length(list), 2));

  list_delete(&list);
}

typedef struct {
  int sum;
  uint32_t count;
  uint32_t last_index;
} ReduceState;

static void reduce_sum_and_track(void* accumulator, const void* data,
                                 uint32_t index) {
  ReduceState* state = accumulator;
  cr_expect(eq(u32, index, state->count));
  state->sum += *(const int*)data;
  state->last_index = index;
  state->count++;
}

TestSuite(list_reduce);

Test(list_reduce, folds_elements_in_order) {
  int values[] = {10, 20, 30, 40};
  List* list = list_from_values(values, 4);
  ReduceState state = {.sum = 5, .count = 0, .last_index = 0};

  list_reduce(list, reduce_sum_and_track, &state);

  cr_expect(eq(int, state.sum, 105));
  cr_expect(eq(u32, state.count, 4));
  cr_expect(eq(u32, state.last_index, 3));
  cr_expect(eq(u32, list_length(list), 4));

  list_delete(&list);
}

Test(list_reduce, single_element) {
  int value = 7;
  List* list = list_create();
  cr_assert(list_push(list, &value));
  ReduceState state = {.sum = 0, .count = 0, .last_index = 99};

  list_reduce(list, reduce_sum_and_track, &state);

  cr_expect(eq(int, state.sum, 7));
  cr_expect(eq(u32, state.count, 1));
  cr_expect(eq(u32, state.last_index, 0));

  list_delete(&list);
}

Test(list_reduce, empty_list_leaves_accumulator_unchanged) {
  List* list = list_create();
  ReduceState state = {.sum = 42, .count = 0, .last_index = 0};

  errno = 0;
  list_reduce(list, reduce_sum_and_track, &state);

  cr_expect(eq(int, errno, 0));
  cr_expect(eq(int, state.sum, 42));
  cr_expect(eq(u32, state.count, 0));

  list_delete(&list);
}

Test(list_reduce, null_arguments) {
  int values[] = {1, 2};
  List* list = list_from_values(values, 2);
  ReduceState state = {.sum = 0, .count = 0, .last_index = 0};

  errno = 0;
  list_reduce(nullptr, reduce_sum_and_track, &state);
  cr_expect(eq(int, errno, EINVAL));

  errno = 0;
  list_reduce(list, nullptr, &state);
  cr_expect(eq(int, errno, EINVAL));

  errno = 0;
  list_reduce(list, reduce_sum_and_track, nullptr);
  cr_expect(eq(int, errno, EINVAL));

  cr_expect(eq(u32, state.count, 0));

  list_delete(&list);
}

static bool filter_greater_than(void* data, uint32_t index, void* context) {
  (void)index;
  int threshold = context != nullptr ? *(int*)context : 0;
  return *(int*)data > threshold;
}

static bool filter_even_index(void* data, uint32_t index, void* context) {
  (void)data;
  (void)context;
  return index % 2 == 0;
}

TestSuite(list_filter);

Test(list_filter, keeps_matching_elements_and_shares_pointers) {
  int values[] = {5, 15, 8, 20, 3};
  int threshold = 10;
  List* list = list_from_values(values, 5);

  List* filtered = list_filter(list, filter_greater_than, &threshold);
  cr_assert(ne(ptr, filtered, nullptr));
  cr_assert(eq(u32, list_length(filtered), 2));

  int* first = nullptr;
  int* second = nullptr;
  cr_assert(list_get(filtered, 0, (void**)&first));
  cr_assert(list_get(filtered, 1, (void**)&second));
  cr_expect(eq(ptr, first, &values[1]));
  cr_expect(eq(ptr, second, &values[3]));
  cr_expect(eq(u32, list_length(list), 5));

  list_delete(&filtered);
  list_delete(&list);
}

Test(list_filter, forwards_index) {
  int values[] = {10, 20, 30, 40, 50};
  List* list = list_from_values(values, 5);

  List* filtered = list_filter(list, filter_even_index, nullptr);
  cr_assert(ne(ptr, filtered, nullptr));
  cr_assert(eq(u32, list_length(filtered), 3));
  cr_expect(eq(int, list_get_int(filtered, 0), 10));
  cr_expect(eq(int, list_get_int(filtered, 1), 30));
  cr_expect(eq(int, list_get_int(filtered, 2), 50));

  list_delete(&filtered);
  list_delete(&list);
}

Test(list_filter, no_matches_returns_empty_list) {
  int values[] = {1, 2, 3};
  int threshold = 100;
  List* list = list_from_values(values, 3);

  List* filtered = list_filter(list, filter_greater_than, &threshold);
  cr_assert(ne(ptr, filtered, nullptr));
  cr_expect(list_is_empty(filtered));
  cr_expect(eq(u32, list_length(filtered), 0));

  list_delete(&filtered);
  list_delete(&list);
}

Test(list_filter, empty_list_returns_empty_list) {
  List* list = list_create();

  List* filtered = list_filter(list, filter_even_index, nullptr);
  cr_assert(ne(ptr, filtered, nullptr));
  cr_expect(list_is_empty(filtered));

  list_delete(&filtered);
  list_delete(&list);
}

Test(list_filter, null_list_and_null_callback) {
  int values[] = {1, 2};
  List* list = list_from_values(values, 2);

  errno = 0;
  cr_expect(eq(ptr, list_filter(nullptr, filter_even_index, nullptr), nullptr));
  cr_expect(eq(int, errno, EINVAL));

  errno = 0;
  cr_expect(eq(ptr, list_filter(list, nullptr, nullptr), nullptr));
  cr_expect(eq(int, errno, EINVAL));

  list_delete(&list);
}

static void* map_scale_plus_index(void* data, uint32_t index, void* context) {
  int factor = context != nullptr ? *(int*)context : 1;
  return new_int(*(int*)data * factor + (int)index);
}

static void* map_return_null(void* data, uint32_t index, void* context) {
  (void)data;
  (void)index;
  (void)context;
  return nullptr;
}

TestSuite(list_map);

Test(list_map, transforms_elements_with_index_and_context) {
  int values[] = {2, 4, 6};
  int factor = 10;
  List* list = list_from_values(values, 3);

  List* mapped = list_map(list, map_scale_plus_index, &factor);
  cr_assert(ne(ptr, mapped, nullptr));
  list_set_destroy_callback(mapped, free_and_count);

  cr_assert(eq(u32, list_length(mapped), 3));
  cr_expect(eq(int, list_get_int(mapped, 0), 20));
  cr_expect(eq(int, list_get_int(mapped, 1), 41));
  cr_expect(eq(int, list_get_int(mapped, 2), 62));

  // Source list is untouched.
  cr_expect(eq(int, list_get_int(list, 0), 2));
  cr_expect(eq(int, list_get_int(list, 1), 4));
  cr_expect(eq(int, list_get_int(list, 2), 6));

  list_delete(&mapped);
  cr_expect(eq(int, destroyed_count, 3));
  list_delete(&list);
}

Test(list_map, empty_list_returns_empty_list) {
  List* list = list_create();

  List* mapped = list_map(list, map_scale_plus_index, nullptr);
  cr_assert(ne(ptr, mapped, nullptr));
  cr_expect(list_is_empty(mapped));

  list_delete(&mapped);
  list_delete(&list);
}

Test(list_map, null_list_and_null_callback) {
  int values[] = {1, 2};
  List* list = list_from_values(values, 2);

  errno = 0;
  cr_expect(eq(ptr, list_map(nullptr, map_scale_plus_index, nullptr), nullptr));
  cr_expect(eq(int, errno, EINVAL));

  errno = 0;
  cr_expect(eq(ptr, list_map(list, nullptr, nullptr), nullptr));
  cr_expect(eq(int, errno, EINVAL));

  list_delete(&list);
}

static void* map_fail_enomem(void* data, uint32_t index, void* context) {
  (void)data;
  (void)index;
  (void)context;
  errno = ENOMEM;
  return nullptr;
}

Test(list_map, callback_returning_null_fails_cleanly) {
  int values[] = {1, 2};
  List* list = list_from_values(values, 2);

  errno = 0;
  cr_expect(eq(ptr, list_map(list, map_return_null, nullptr), nullptr));
  cr_expect(eq(int, errno, EINVAL));

  errno = 0;
  cr_expect(eq(ptr, list_map(list, map_fail_enomem, nullptr), nullptr));
  cr_expect(eq(int, errno, ENOMEM));

  list_delete(&list);
}

static void* copy_int_with_offset(const void* data, void* context) {
  int offset = context != nullptr ? *(int*)context : 0;
  return new_int(*(const int*)data + offset);
}

static void* copy_fail(const void* data, void* context) {
  (void)data;
  (void)context;
  return nullptr;
}

TestSuite(list_copy);

Test(list_copy, shallow_copy_shares_pointers_independently) {
  int values[] = {1, 2, 3};
  List* original = list_from_values(values, 3);

  List* copy = list_copy(original, nullptr, nullptr);
  cr_assert(ne(ptr, copy, nullptr));
  cr_assert(eq(u32, list_length(copy), 3));

  for (int i = 0; i < 3; i++) {
    int* orig_ptr = nullptr;
    int* copy_ptr = nullptr;
    cr_assert(list_get(original, i, (void**)&orig_ptr));
    cr_assert(list_get(copy, i, (void**)&copy_ptr));
    cr_expect(eq(ptr, copy_ptr, orig_ptr));
  }

  // Structural changes to copy do not affect original.
  int* popped = nullptr;
  cr_assert(list_pop(copy, (void**)&popped));
  cr_expect(eq(u32, list_length(copy), 2));
  cr_expect(eq(u32, list_length(original), 3));

  list_delete(&copy);
  list_delete(&original);
}

Test(list_copy, deep_copy_duplicates_values_with_context) {
  int values[] = {10, 20, 30};
  int offset = 1;
  List* original = list_from_values(values, 3);

  List* copy = list_copy(original, copy_int_with_offset, &offset);
  cr_assert(ne(ptr, copy, nullptr));
  list_set_destroy_callback(copy, free_and_count);
  cr_assert(eq(u32, list_length(copy), 3));

  for (int i = 0; i < 3; i++) {
    int* orig_ptr = nullptr;
    int* copy_ptr = nullptr;
    cr_assert(list_get(original, i, (void**)&orig_ptr));
    cr_assert(list_get(copy, i, (void**)&copy_ptr));
    cr_expect(ne(ptr, copy_ptr, orig_ptr));
    cr_expect(eq(int, *copy_ptr, values[i] + offset));
  }

  list_delete(&copy);
  cr_expect(eq(int, destroyed_count, 3));
  list_delete(&original);
}

Test(list_copy, empty_list_returns_empty_list) {
  List* original = list_create();

  List* copy = list_copy(original, nullptr, nullptr);
  cr_assert(ne(ptr, copy, nullptr));
  cr_expect(list_is_empty(copy));

  list_delete(&copy);
  list_delete(&original);
}

static void* copy_fail_enomem(const void* data, void* context) {
  (void)data;
  (void)context;
  errno = ENOMEM;
  return nullptr;
}

Test(list_copy, null_list_and_copy_failure) {
  int values[] = {1, 2};
  List* original = list_from_values(values, 2);

  errno = 0;
  cr_expect(eq(ptr, list_copy(nullptr, nullptr, nullptr), nullptr));
  cr_expect(eq(int, errno, EINVAL));

  errno = 0;
  cr_expect(eq(ptr, list_copy(original, copy_fail, nullptr), nullptr));
  cr_expect(eq(int, errno, EINVAL));

  errno = 0;
  cr_expect(eq(ptr, list_copy(original, copy_fail_enomem, nullptr), nullptr));
  cr_expect(eq(int, errno, ENOMEM));

  list_delete(&original);
}

TestSuite(list_from);

Test(list_from, preserves_order_and_pointers) {
  int values[] = {11, 22, 33, 44};
  void* const argv[] = {&values[0], &values[1], &values[2], &values[3]};

  List* list = list_from(4, argv);
  cr_assert(ne(ptr, list, nullptr));
  cr_assert(eq(u32, list_length(list), 4));

  for (int i = 0; i < 4; i++) {
    int* got = nullptr;
    cr_assert(list_get(list, i, (void**)&got));
    cr_expect(eq(ptr, got, &values[i]));
    cr_expect(eq(int, *got, values[i]));
  }

  list_delete(&list);
}

Test(list_from, zero_elements_returns_empty_list) {
  List* list = list_from(0, nullptr);
  cr_assert(ne(ptr, list, nullptr));
  cr_expect(list_is_empty(list));
  cr_expect(eq(u32, list_length(list), 0));

  list_delete(&list);
}

Test(list_from, null_argv_with_nonzero_argc_returns_null) {
  errno = 0;
  cr_expect(eq(ptr, list_from(3, nullptr), nullptr));
  cr_expect(eq(int, errno, EINVAL));
}

Test(list_from, null_element_in_argv_fails_cleanly) {
  int values[] = {1, 2};
  void* const argv[] = {&values[0], nullptr, &values[1]};

  errno = 0;
  cr_expect(eq(ptr, list_from(3, argv), nullptr));
  cr_expect(eq(int, errno, EINVAL));
}

TestSuite(list_to_array);

Test(list_to_array, copies_pointers_in_order) {
  int values[] = {10, 20, 30, 40};
  List* list = list_from_values(values, 4);
  uint32_t length = 0;

  void** array = list_to_array(list, &length);
  cr_assert(ne(ptr, array, nullptr));
  cr_assert(eq(u32, length, 4));

  for (uint32_t i = 0; i < length; i++) {
    cr_expect(eq(ptr, array[i], &values[i]));
    cr_expect(eq(int, *(int*)array[i], values[i]));
  }

  free(array);
  list_delete(&list);
}

Test(list_to_array, empty_list_returns_null_without_error) {
  List* list = list_create();
  uint32_t length = 99;

  errno = 0;
  void** array = list_to_array(list, &length);
  cr_expect(eq(ptr, array, nullptr));
  cr_expect(eq(u32, length, 0));
  cr_expect(eq(int, errno, 0));

  list_delete(&list);
}

Test(list_to_array, null_arguments) {
  int value = 1;
  List* list = list_create();
  cr_assert(list_push(list, &value));
  uint32_t length = 99;

  errno = 0;
  cr_expect(eq(ptr, list_to_array(nullptr, &length), nullptr));
  cr_expect(eq(int, errno, EINVAL));
  cr_expect(eq(u32, length, 99));

  errno = 0;
  cr_expect(eq(ptr, list_to_array(list, nullptr), nullptr));
  cr_expect(eq(int, errno, EINVAL));

  list_delete(&list);
}

/// Compares two ints with optional descending flag passed via context.
static int compare_ints_with_order(const void* left, const void* right,
                                   void* context) {
  int a = *(const int*)left;
  int b = *(const int*)right;
  int diff = (a > b) - (a < b);
  bool descending = context != nullptr && *(const bool*)context;
  return descending ? -diff : diff;
}

/// Counts how many times a custom sort algorithm callback is invoked.
static void counting_sort_stub(void* argv[], uint32_t argc,
                               ComparisonCallback compare, void* context) {
  (void)argv;
  (void)argc;
  (void)compare;
  if (context != nullptr) {
    uint32_t* calls = (uint32_t*)context;
    (*calls)++;
  }
}

TestSuite(list_sort);

Test(list_sort, sorts_unsorted_integers_ascending) {
  int values[] = {42, -7, 0, 15, -3, 99, 8};
  const int expected[] = {-7, -3, 0, 8, 15, 42, 99};
  List* list = list_from_values(values, 7);

  list_sort(list, qsort_adapter, compare_ints, nullptr);

  cr_assert(eq(u32, list_length(list), 7));
  for (int i = 0; i < 7; i++) {
    cr_expect(eq(int, list_get_int(list, i), expected[i]));
  }

  list_delete(&list);
}

Test(list_sort, sorts_with_context_descending) {
  int values[] = {4, 1, 9, -2, 7};
  const int expected[] = {9, 7, 4, 1, -2};
  bool descending = true;
  List* list = list_from_values(values, 5);

  list_sort(list, qsort_adapter, compare_ints_with_order, &descending);

  cr_assert(eq(u32, list_length(list), 5));
  for (int i = 0; i < 5; i++) {
    cr_expect(eq(int, list_get_int(list, i), expected[i]));
  }

  list_delete(&list);
}

Test(list_sort, preserves_already_sorted_list) {
  int values[] = {-10, 0, 5, 12, 30};
  List* list = list_from_values(values, 5);

  list_sort(list, qsort_adapter, compare_ints, nullptr);

  for (int i = 0; i < 5; i++) {
    cr_expect(eq(int, list_get_int(list, i), values[i]));
  }

  list_delete(&list);
}

Test(list_sort, handles_duplicate_values) {
  int values[] = {3, 1, 2, 1, 3, 2};
  const int expected[] = {1, 1, 2, 2, 3, 3};
  List* list = list_from_values(values, 6);

  list_sort(list, qsort_adapter, compare_ints, nullptr);

  cr_assert(eq(u32, list_length(list), 6));
  for (int i = 0; i < 6; i++) {
    cr_expect(eq(int, list_get_int(list, i), expected[i]));
  }

  list_delete(&list);
}

Test(list_sort, single_element_and_empty_list_are_noops) {
  uint32_t calls = 0;

  List* empty = list_create();
  errno = 0;
  list_sort(empty, counting_sort_stub, compare_ints, &calls);
  cr_expect(eq(int, errno, 0));
  cr_expect(eq(u32, calls, 0));
  cr_expect(list_is_empty(empty));
  list_delete(&empty);

  int value = 42;
  List* single = list_create();
  cr_assert(list_push(single, &value));
  errno = 0;
  list_sort(single, counting_sort_stub, compare_ints, &calls);
  cr_expect(eq(int, errno, 0));
  cr_expect(eq(u32, calls, 0));
  cr_expect(eq(int, list_get_int(single, 0), 42));
  list_delete(&single);
}

Test(list_sort, stale_errno_does_not_break_sort) {
  int values[] = {30, 10, 20};
  const int expected[] = {10, 20, 30};
  List* list = list_from_values(values, 3);

  errno = EINVAL;
  list_sort(list, qsort_adapter, compare_ints, nullptr);

  for (int i = 0; i < 3; i++) {
    cr_expect(eq(int, list_get_int(list, i), expected[i]));
  }

  list_delete(&list);
}

Test(list_sort, null_arguments_set_einval) {
  int values[] = {3, 1, 2};
  List* list = list_from_values(values, 3);

  errno = 0;
  list_sort(nullptr, qsort_adapter, compare_ints, nullptr);
  cr_expect(eq(int, errno, EINVAL));

  errno = 0;
  list_sort(list, nullptr, compare_ints, nullptr);
  cr_expect(eq(int, errno, EINVAL));

  errno = 0;
  list_sort(list, qsort_adapter, nullptr, nullptr);
  cr_expect(eq(int, errno, EINVAL));

  // List remains unchanged after invalid calls.
  cr_expect(eq(int, list_get_int(list, 0), 3));
  cr_expect(eq(int, list_get_int(list, 1), 1));
  cr_expect(eq(int, list_get_int(list, 2), 2));

  list_delete(&list);
}

Test(list_sort, list_usable_after_sort) {
  int values[] = {30, 10, 20};
  int extra = 40;
  List* list = list_from_values(values, 3);

  list_sort(list, qsort_adapter, compare_ints, nullptr);

  cr_assert(list_append(list, &extra));
  cr_expect(eq(u32, list_length(list), 4));
  cr_expect(eq(int, list_get_int(list, -1), 40));

  int* popped = nullptr;
  cr_assert(list_pop(list, (void**)&popped));
  cr_expect(eq(int, *popped, 10));

  list_delete(&list);
}
