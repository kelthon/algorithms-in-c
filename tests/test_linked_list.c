// Test suite for the linked list API declared in linked_list.h.

#include "linked_list.h"

#include <criterion/criterion.h>
#include <criterion/new/assert.h>
#include <errno.h>

Test(linked_list, create_list) {
  List* list = list_create();
  cr_assert(ne(list, nullptr), "List should be created successfully");
  cr_expect(eq(u64, list_length(list), 0), "New list should be empty");
  cr_assert(list_is_empty(list) == true, "list_is_empty should return true");
  list_delete(list);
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

  list_delete(list);
}

Test(linked_list, push_multiple_elements) {
  List* list = list_create();
  int values[] = {10, 20, 30};

  for (int i = 0; i < 3; i++) {
    bool result = list_push(list, &values[i]);
    cr_assert(result == true, "Push should succeed");
  }

  cr_assert(eq(u64, list_length(list), 3), "List should have 3 elements");
  list_delete(list);
}

Test(linked_list, append_element) {
  List* list = list_create();
  int value1 = 10;
  int value2 = 20;

  list_push(list, &value1);
  list_append(list, &value2);

  cr_assert(eq(u64, list_length(list), 2), "List should have 2 elements");
  list_delete(list);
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

  list_delete(list);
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

  list_delete(list);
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

  list_delete(list);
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

  list_delete(list);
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

  list_delete(original);
  list_delete(copy);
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

  list_delete(list);
}
