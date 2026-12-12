// Demo executable showing basic usage of the linked list API.

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

#include "linked_list.h"

typedef struct {
  char* buffer;
  size_t capacity;
  size_t offset;
} FormatContext;

void print_integer(void* data, uint32_t index, void* context) {
  FormatContext* fmt = (FormatContext*)context;
  int32_t number = *(int32_t*)data;

  int written = snprintf(fmt->buffer + fmt->offset, fmt->capacity - fmt->offset,
                         index == 0 ? "%" PRIi32 : ", %" PRIi32, number);
  if (written > 0 && (size_t)written < fmt->capacity - fmt->offset) {
    fmt->offset += (size_t)written;
  }
}

int main() {
  int32_t values[5] = {1, 2, 3, 4, 5};
  const void* items[5] = {&values[0], &values[1], &values[2], &values[3],
                          &values[4]};

  List* number_list = list_from(5, items);

  char buffer[32] = "";
  FormatContext ctx = {
      .buffer = buffer, .capacity = sizeof(buffer), .offset = 0};
  list_foreach(number_list, print_integer, &ctx);

  printf("[%s]\n", buffer);

  list_delete(&number_list);

  return 0;
}
