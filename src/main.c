// Demo executable showing basic usage of the linked list API.

#include <stdio.h>
#include <stdlib.h>

#include "linked_list.h"

/// Pushes/removes stack-allocated ints; no destroy callback is needed
/// since the list never owns this memory.
int first_test() {
  List* list = list_create();
  list_set_destroy_callback(list, nullptr);

  int values[] = {10, 20, 30};

  for (int i = 0; i < 3; i++) {
    printf("pushing  value '%d'\n", values[i]);
    list_push(list, &values[i]);
  }

  int* retrieved_out = nullptr;
  bool result = list_remove_at(list, 1, (void**)&retrieved_out);

  if (result) {
    int retrieved = *retrieved_out;
    printf("retrived value '%d'\n", retrieved);
  } else {
    printf("failure to get value from the list\n");
  }

  list_delete(&list);
  return 0;
}

/// Destroy callback for heap-allocated ints; frees and nulls the pointer.
void free_data(void** data) {
  if (data != nullptr) {
    printf("freeing  value '%d'\n", **(int**)data);
    free(*data);
    *data = nullptr;
  }
}

/// Heap-allocates a single int, used to exercise the destroy callback.
int* create_data(int number) {
  int* data = (int*)malloc(sizeof(int));
  if (data != nullptr) {
    *data = number;
  }
  return data;
}

/// Pushes heap-allocated ints; the destroy callback lets list_delete free
/// them automatically instead of leaking on cleanup.
int second_test() {
  List* list = list_create();
  list_set_destroy_callback(list, &free_data);

  int* pointers[5] = {};

  for (int i = 0; i < 5; i++) {
    pointers[i] = create_data(i);

    if (pointers[i] != nullptr) {
      printf("pushing  value '%d'\n", *pointers[i]);
      list_push(list, (void*)pointers[i]);
    }
  }

  list_delete(&list);
  return 0;
}

int main() {
  first_test();
  second_test();

  return 0;
}
