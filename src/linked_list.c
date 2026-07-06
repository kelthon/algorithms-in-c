#include "linked_list.h"

#include <asm-generic/errno-base.h>
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>

#include "utils.h"

typedef struct ListNode {
  void* data;
  struct ListNode* next;
} ListNode;

struct LinkedList {
  uint32_t length;
  destroy_data_cb destroy;
  ListNode* head;
};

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

static bool list_input_validate(const List* list, void* data) {
  if (list == nullptr || data == nullptr) {
    errno = EINVAL;
    return false;
  }

  return true;
}

static ListNode* list_node_get(const List* list, uint32_t index) {
  if (list_is_empty(list)) {
    errno = EINVAL;
    return nullptr;
  }

  if (index >= list->length) {
    errno = EINVAL;
    return nullptr;
  }

  uint32_t count = 0;
  ListNode* node = list->head;

  while (node != nullptr && count < index) {
    node = node->next;
    count++;
  }

  if (node == nullptr || count != index) {
    errno = EINVAL;
    return nullptr;
  }

  return node;
}

static ListNode* list_node_get_previous(const List* list, uint32_t index) {
  if (list_is_empty(list)) {
    errno = EINVAL;
    return nullptr;
  }

  if (index >= list->length) {
    errno = EINVAL;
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
    errno = EINVAL;
    return nullptr;
  }

  return prev_node;
}

static int list_node_find_value(const List* list, void* value,
                                compare_data_cb compare_values,
                                ListNode* previous_node) {
  if (list_is_empty(list)) {
    errno = EINVAL;
    return -1;
  }

  int count = 0;
  ListNode* node = list->head;
  ListNode* prev_node = nullptr;

  while (node != nullptr && compare_values(value, node->data) != 0) {
    prev_node = node;
    node = node->next;
    count++;
  }

  // Not found
  if (node == nullptr) {
    errno = EINVAL;
    return -1;
  }

  if (previous_node != nullptr) {
    if (prev_node == nullptr) {
      previous_node = nullptr;
    } else {
      *previous_node = *prev_node;
    }
  }

  return count;
}

static bool list_node_remove(ListNode** node, void** data,
                             destroy_data_cb destroy) {
  if (node == nullptr) {
    return false;
  }

  if (data != nullptr) {
    *data = (*node)->data;
  } else if (destroy != nullptr) {
    destroy(&(*node)->data);
  }

  free(*node);
  *node = nullptr;

  return true;
}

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

bool list_push(List* list, void* data) {
  ListNode* new_node;

  if (!list_input_validate(list, data)) {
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

bool list_insert(List* list, int position, void* data) {
  ListNode* new_node = nullptr;
  ListNode* prev_node = nullptr;

  if (!list_input_validate(list, data))
    return false;

  uint32_t index = index_from_zero(position, list->length);
  if (errno == EINVAL) {
    return false;
  }

  if (index == 0) {
    return list_push(list, data);
  }

  if (index == list->length) {
    return list_append(list, data);
  }

  uint32_t prev_node_index = index_from_zero(position - 1, list->length);
  if (errno == EINVAL) {
    return false;
  }

  prev_node = list_node_get(list, prev_node_index);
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

bool list_append(List* list, void* data) {
  ListNode* new_node;
  ListNode* prev_node;
  uint32_t index = list->length - 1;

  if (!list_input_validate(list, data)) {
    return false;
  }

  new_node = list_node_create(data, nullptr);
  if (new_node == nullptr) {
    return false;
  }

  prev_node = list_node_get(list, index);
  if (prev_node == nullptr) {
    free(new_node);
    new_node = nullptr;
    return false;
  }

  prev_node->next = new_node;
  list->length++;

  return true;
}

bool list_get(const List* list, int position, void** got_data) {
  if (list_is_empty(list) || got_data == nullptr) {
    errno = EINVAL;
    return false;
  }

  uint32_t index = index_from_zero(position, list->length);
  if (errno == EINVAL) {
    return false;
  }

  ListNode* node = list_node_get(list, index);
  if (node == nullptr) {
    errno = EINVAL;
    return false;
  }

  *got_data = node->data;
  return true;
}

bool list_pop(List* list, void** popped_data) {
  if (list_is_empty(list)) {
    errno = EINVAL;
    return false;
  }

  ListNode* popped_node = list->head;
  list->head = list->head->next;

  list_node_remove(&popped_node, popped_data, list->destroy);

  list->length--;
  return true;
}

bool list_remove_at(List* list, int index, void** removed_data) {
  if (list_is_empty(list)) {
    errno = EINVAL;
    return false;
  }

  if (index == 0) {
    return list_pop(list, removed_data);
  }

  uint32_t i = index_from_zero(index, list->length);
  ListNode* prev_node = list_node_get_previous(list, i);

  // Node was not found or node is unreachable
  if (prev_node == nullptr || prev_node->next == nullptr) {
    return false;
  }

  ListNode* node = prev_node->next;

  prev_node->next = node->next;

  list_node_remove(&node, removed_data, list->destroy);

  list->length--;
  return true;
}

bool list_remove_value(List* list, void* target_value,
                       compare_data_cb compare_values, void** removed_data) {
  if (list_is_empty(list)) {
    errno = EINVAL;
    return false;
  }

  ListNode temporally = {.data = nullptr, .next = nullptr};
  ListNode* previous_node = &temporally;

  if (list_node_find_value(list, target_value, compare_values, previous_node) ==
      -1) {
    return false;
  }

  // Node is the first element
  if (previous_node == nullptr) {
    return list_pop(list, removed_data);
  }

  ListNode* node = previous_node->next;

  if (node == nullptr) {
    errno = EINVAL;
    return false;
  }

  previous_node->next = node->next;
  node->next = nullptr;

  list_node_remove(&node, removed_data, list->destroy);

  list->length--;
  return true;
}

uint32_t list_length(const List* list) {
  if (list == nullptr) {
    errno = EINVAL;
    return 0;
  }

  return list->length;
}

bool list_is_empty(const List* list) {
  return list == nullptr || list->head == nullptr;
}

void list_set_destroy_callback(List* list, destroy_data_cb destroy) {
  if (list != nullptr) {
    list->destroy = destroy;
  }
}

/// Removes all elements from a list
void list_clear(List* list) {
  ListNode* prev_node = nullptr;
  ListNode* node = list->head;

  while (node != nullptr) {
    prev_node = node;
    node = node->next;

    list_node_remove(&prev_node, nullptr, list->destroy);

    free(prev_node);
    prev_node = nullptr;
  }

  list->length = 0;
}

/// Removes all elements and frees list from memory
void list_delete(List* list) {
  if (!list_is_empty(list)) {
    list_clear(list);

    free(list);
    list = nullptr;
  }
}
