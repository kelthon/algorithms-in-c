// Implementation of the singly linked list declared in linked_list.h.

#include "linked_list.h"

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>

#include "utils.h"
#include "sort.h"

typedef struct ListNode {
  void* data;
  struct ListNode* next;
} ListNode;

struct LinkedList {
  uint32_t length;
  // nullptr means the caller keeps ownership of element data; see
  // list_set_destroy_callback.
  DestroyDataCallback destroy;
  ListNode* head;
};

/// Allocates a new node holding data, linked to next.
static ListNode* list_node_create(void* data, ListNode* next) {
  ListNode* item = (ListNode*)malloc(sizeof(ListNode));

  if (item == nullptr) {
    errno = ENOMEM;
    return nullptr;
  }

  item->data = data;
  item->next = next;

  return item;
}

/// Rejects nullptr list/data before an insert operation touches them.
static bool list_data_validate(const List* list, void* data) {
  if (list == nullptr || data == nullptr) {
    errno = EINVAL;
    return false;
  }

  return true;
}

/// Walks the list and returns the node at the given index.
static ListNode* list_node_get(const List* list, uint32_t index) {
  if (list == nullptr) {
    errno = EINVAL;
    return nullptr;
  }

  if (list->head == nullptr) {
    errno = ENOENT;
    return nullptr;
  }

  if (index >= list->length) {
    errno = ERANGE;
    return nullptr;
  }

  uint32_t count = 0;
  ListNode* node = list->head;

  while (node != nullptr && count < index) {
    node = node->next;
    count++;
  }

  if (node == nullptr || count != index) {
    errno = ERANGE;
    return nullptr;
  }

  return node;
}

/// Walks the list and returns the node just before the given index.
static ListNode* list_node_get_previous(const List* list, uint32_t index) {
  if (list == nullptr) {
    errno = EINVAL;
    return nullptr;
  }

  if (list->head == nullptr) {
    errno = ENOENT;
    return nullptr;
  }

  if (index >= list->length) {
    errno = ERANGE;
    return nullptr;
  }

  uint32_t count = 0;
  ListNode* node = list->head;
  ListNode* prev_node = nullptr;

  while (node != nullptr && count < index) {
    prev_node = node;
    node = node->next;
    count++;
  }

  if (node == nullptr || count != index) {
    errno = ERANGE;
    return nullptr;
  }

  return prev_node;
}

/// Detaches a node and frees it, handing its data back or destroying it.
static bool list_node_remove(ListNode** node, void** data,
                             DestroyDataCallback destroy) {
  if (node == nullptr) {
    return false;
  }

  // Caller wants the data back (data != nullptr): hand over ownership
  // instead of destroying it, even if a destroy callback is set.
  if (data != nullptr) {
    *data = (*node)->data;
  } else if (destroy != nullptr) {
    destroy(&(*node)->data);
  }

  free(*node);
  *node = nullptr;

  return true;
}

/// Scans the list for a value and reports its index and previous node.
static int list_find_value(const List* list, void* value,
                           ComparisonCallback compare_values, void* context,
                           ListNode** previous_node) {
  if (list == nullptr || compare_values == nullptr) {
    errno = EINVAL;
    return -1;
  }

  if (list->head == nullptr) {
    errno = ENOENT;
    return -1;
  }

  int count = 0;
  ListNode* node = list->head;
  ListNode* prev_node = nullptr;

  while (node != nullptr && compare_values(value, node->data, context) != 0) {
    prev_node = node;
    node = node->next;
    count++;
  }

  // Not found
  if (node == nullptr) {
    errno = ENOENT;
    return -1;
  }

  if (previous_node != nullptr) {
    *previous_node = prev_node;
  }

  return count;
}

/// Allocates an empty list with no destroy callback set.
List* list_create() {
  List* list = (List*)malloc(sizeof(List));

  if (list == nullptr) {
    errno = ENOMEM;
    return nullptr;
  }

  list->length = 0;
  list->head = nullptr;
  list->destroy = nullptr;

  return list;
}

/// Inserts a value at the head of the list.
bool list_push(List* list, void* data) {
  ListNode* new_node;

  if (!list_data_validate(list, data)) {
    return false;
  }

  new_node = list_node_create(data, list->head);

  if (new_node == nullptr) {
    return false;
  }

  list->head = new_node;
  list->length++;

  return true;
}

/// Inserts a value at a position, shifting the tail of the list.
bool list_insert(List* list, int position, void* data) {
  ListNode* new_node = nullptr;
  ListNode* prev_node = nullptr;

  if (!list_data_validate(list, data))
    return false;

  if (position == 0) {
    return list_push(list, data);
  }

  if (position > 0 && (uint32_t)position == list->length) {
    return list_append(list, data);
  }

  uint32_t index = 0;
  if (!index_normalize(position, list->length, &index)) {
    return false;
  }

  // Negative position equal to -length normalizes to 0 (no previous node).
  if (index == 0) {
    return list_push(list, data);
  }

  if (index == list->length) {
    return list_append(list, data);
  }

  prev_node = list_node_get(list, index - 1);
  if (prev_node == nullptr) {
    errno = EINVAL;
    return false;
  }

  new_node = list_node_create(data, prev_node->next);
  if (new_node == nullptr) {
    return false;
  }

  prev_node->next = new_node;
  list->length++;

  return true;
}

/// Inserts a value at the tail of the list.
bool list_append(List* list, void* data) {
  if (!list_data_validate(list, data)) {
    return false;
  }

  ListNode* new_node = list_node_create(data, nullptr);
  if (new_node == nullptr) {
    return false;
  }

  // list is empty
  if ((list->head) == nullptr) {
    list->head = new_node;
  } else {
    // The list has no tail pointer, so the last node is found by index
    // instead of being tracked incrementally.
    uint32_t index = list->length - 1;

    ListNode* prev_node = list_node_get(list, index);
    if (prev_node == nullptr) {
      free(new_node);
      new_node = nullptr;
      return false;
    }

    prev_node->next = new_node;
  }

  list->length++;

  return true;
}

/// Reads the value at a position without removing it.
bool list_get(const List* list, int position, void** got_data) {
  if (list == nullptr || got_data == nullptr) {
    errno = EINVAL;
    return false;
  }

  if (list->head == nullptr) {
    errno = ENOENT;
    return false;
  }

  uint32_t index = 0;
  if (!index_normalize(position, list->length, &index)) {
    return false;
  }

  ListNode* node = list_node_get(list, index);
  if (node == nullptr) {
    return false;
  }

  *got_data = node->data;
  return true;
}

/// Removes and returns the value at the head of the list.
bool list_pop(List* list, void** popped_data) {
  if (list == nullptr) {
    errno = EINVAL;
    return false;
  }

  if (list->head == nullptr) {
    errno = ENOENT;
    return false;
  }

  ListNode* popped_node = list->head;
  list->head = list->head->next;

  list_node_remove(&popped_node, popped_data, list->destroy);

  list->length--;
  return true;
}

/// Removes and returns the value at the given index.
bool list_remove_at(List* list, int index, void** removed_data) {
  if (list == nullptr) {
    errno = EINVAL;
    return false;
  }

  if (list->head == nullptr) {
    errno = ENOENT;
    return false;
  }

  // list_node_get_previous can't return a node for index 0 (there is no
  // previous node), so the head is handled through list_pop instead.
  if (index == 0) {
    return list_pop(list, removed_data);
  }

  uint32_t i = 0;

  if (!index_normalize(index, list->length, &i)) {
    return false;
  }

  if (i == 0) {
    return list_pop(list, removed_data);
  }

  ListNode* prev_node = list_node_get_previous(list, i);
  // Node was not found or node is unreachable
  if (prev_node == nullptr || prev_node->next == nullptr) {
    errno = ERANGE;
    return false;
  }

  ListNode* node = prev_node->next;

  prev_node->next = node->next;

  list_node_remove(&node, removed_data, list->destroy);

  list->length--;
  return true;
}

/// Removes the first element matching target_value via compare_values.
bool list_remove_value(List* list, void* target_value,
                       ComparisonCallback compare_values, void* context,
                       void** removed_data) {
  if (list == nullptr || compare_values == nullptr) {
    errno = EINVAL;
    return false;
  }

  if (list->head == nullptr) {
    errno = ENOENT;
    return false;
  }

  ListNode* previous_node;
  if (list_find_value(list, target_value, compare_values, context,
                      &previous_node) == -1) {
    return false;
  }

  // Node is the first element
  if (previous_node == nullptr) {
    return list_pop(list, removed_data);
  }

  ListNode* node = previous_node->next;

  if (node == nullptr) {
    errno = ENOENT;
    return false;
  }

  previous_node->next = node->next;
  node->next = nullptr;

  list_node_remove(&node, removed_data, list->destroy);

  list->length--;
  return true;
}

/// Swaps the data of the elements at two positions, leaving the nodes in place.
bool list_swap(List* list, int occurrence_index, int destination_index) {
  if (list == nullptr) {
    errno = EINVAL;
    return false;
  }

  if (list->head == nullptr) {
    errno = ENOENT;
    return false;
  }

  uint32_t i = 0;
  uint32_t j = 0;

  if (!index_normalize(occurrence_index, list->length, &i) ||
      !index_normalize(destination_index, list->length, &j)) {
    return false;
  }

  // Compared after normalizing, so -1 and length - 1 count as the same slot.
  if (i == j) {
    return true;
  }

  ListNode *occ_node = list_node_get(list, i),
           *dst_node = list_node_get(list, j);

  if (occ_node == nullptr || dst_node == nullptr || occ_node->data == nullptr ||
      dst_node->data == nullptr) {
    errno = EINVAL;
    return false;
  }

  void* temp = occ_node->data;
  occ_node->data = dst_node->data;
  dst_node->data = temp;

  return true;
}

/// Returns the number of elements in the list.
uint32_t list_length(const List* list) {
  if (list == nullptr) {
    errno = EINVAL;
    return 0;
  }

  return list->length;
}

/// Checks whether the list is nullptr or has no elements.
bool list_is_empty(const List* list) {
  return list == nullptr || list->head == nullptr;
}

/// Reverses a linked list
void list_reverse(List* list) {
  if (list == nullptr) {
    errno = EINVAL;
    return;
  }

  ListNode* previous_node = nullptr;
  ListNode* current_node = list->head;

  while (current_node != nullptr) {
    ListNode* next_node = current_node->next;
    current_node->next = previous_node;
    previous_node = current_node;
    current_node = next_node;
  }
  list->head = previous_node;
}

void list_sort(List* list, SortAlgorithmCallback sort,
               ComparisonCallback compare, void* context) {
  if (list == nullptr || compare == nullptr) {
    errno = EINVAL;
    return;
  }

  if (list->length >= 1) {
    return;
  }

  uint32_t length = 0;
  sort(list_to_array(list, &length), length, compare, context);
}

/// Calls iterator with each element's data and index, head to tail.
void list_foreach(const List* list, IteratorCallback iterator, void* context) {
  if (list == nullptr || iterator == nullptr) {
    errno = EINVAL;
    return;
  }

  uint32_t index = 0;
  for (ListNode* node = list->head; node != nullptr; node = node->next) {
    iterator(node->data, index, context);
    index++;
  }
}

/// Folds each element into the caller-owned accumulator.
void list_reduce(const List* list, ReduceCallback reduce, void* accumulator) {
  if (list == nullptr || reduce == nullptr || accumulator == nullptr) {
    errno = EINVAL;
    return;
  }

  uint32_t index = 0;
  for (ListNode* node = list->head; node != nullptr; node = node->next) {
    reduce(accumulator, node->data, index);
    index++;
  }
}

/// New list sharing the data pointers of the kept elements.
List* list_filter(const List* list, FilterCallback filter, void* context) {
  if (list == nullptr || filter == nullptr) {
    errno = EINVAL;
    return nullptr;
  }

  List* filtered_list = list_create();
  if (filtered_list == nullptr) {
    return nullptr;
  }

  uint32_t index = 0;
  for (ListNode* node = list->head; node != nullptr; node = node->next) {
    if (filter(node->data, index, context)) {
      if (!list_append(filtered_list, node->data)) {
        list_delete(&filtered_list);
        return nullptr;
      }
    }
    index++;
  }

  return filtered_list;
}

/// New list with the values returned by map.
List* list_map(const List* list, MapCallback map, void* context) {
  if (list == nullptr || map == nullptr) {
    errno = EINVAL;
    return nullptr;
  }

  List* mapped_list = list_create();
  if (mapped_list == nullptr) {
    return nullptr;
  }

  uint32_t index = 0;
  for (ListNode* node = list->head; node != nullptr; node = node->next) {
    int saved_errno = errno;
    errno = 0;
    void* mapped_data = map(node->data, index, context);
    if (mapped_data == nullptr) {
      if (errno == 0) {
        errno = EINVAL;
      }
      list_delete(&mapped_list);
      return nullptr;
    }
    errno = saved_errno;

    if (!list_append(mapped_list, mapped_data)) {
      list_delete(&mapped_list);
      return nullptr;
    }
    index++;
  }

  return mapped_list;
}

/// Shallow when copy == nullptr, deep otherwise.
List* list_copy(const List* list, CopyDataCallback copy, void* context) {
  if (list == nullptr) {
    errno = EINVAL;
    return nullptr;
  }

  List* copy_list = list_create();
  if (copy_list == nullptr) {
    return nullptr;
  }

  for (ListNode* node = list->head; node != nullptr; node = node->next) {
    void* data = node->data;

    if (copy != nullptr) {
      int saved_errno = errno;
      errno = 0;
      data = copy(data, context);
      if (data == nullptr) {
        if (errno == 0) {
          errno = EINVAL;
        }
        list_delete(&copy_list);
        return nullptr;
      }
      errno = saved_errno;
    }

    if (!list_append(copy_list, data)) {
      list_delete(&copy_list);
      return nullptr;
    }
  }

  return copy_list;
}

/// Builds a list from an array of pointers.
List* list_from(uint32_t argc, const void** argv) {
  if (argc > 0 && argv == nullptr) {
    errno = EINVAL;
    return nullptr;
  }

  List* new_list = list_create();
  if (new_list == nullptr) {
    return nullptr;
  }

  for (uint32_t i = 0; i < argc; i++) {
    if (!list_append(new_list, (void*)argv[i])) {
      list_delete(&new_list);
      return nullptr;
    }
  }

  return new_list;
}

/// Copies the list's data pointers into a newly allocated array.
void** list_to_array(const List* list, uint32_t* array_length) {
  if (list == nullptr || array_length == nullptr) {
    errno = EINVAL;
    return nullptr;
  }

  if (list->length == 0) {
    *array_length = 0;
    return nullptr;
  }

  size_t count = list->length;
  if (count > SIZE_MAX / sizeof(void*)) {
    errno = EOVERFLOW;
    return nullptr;
  }

  void** array = malloc(count * sizeof(void*));
  if (array == nullptr) {
    errno = ENOMEM;
    return nullptr;
  }

  uint32_t index = 0;
  for (ListNode* node = list->head; node != nullptr; node = node->next) {
    array[index] = node->data;
    index++;
  }

  *array_length = index;
  return array;
}

/// Registers the callback used to free element data.
void list_set_destroy_callback(List* list, DestroyDataCallback destroy) {
  if (list == nullptr) {
    errno = EINVAL;
    return;
  }

  list->destroy = destroy;
}

/// Removes all elements without freeing the list itself.
void list_clear(List* list) {
  if (list == nullptr) {
    errno = EINVAL;
    return;
  }

  ListNode* prev_node = nullptr;
  ListNode* node = list->head;

  while (node != nullptr) {
    prev_node = node;
    node = node->next;
    list_node_remove(&prev_node, nullptr, list->destroy);
  }

  list->head = nullptr;
  list->length = 0;
}

/// Removes all elements and frees the list.
void list_delete(List** list) {
  if (list != nullptr && *list != nullptr) {
    list_clear(*list);

    free(*list);
    *list = nullptr;
  }
}
