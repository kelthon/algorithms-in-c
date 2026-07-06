/**
 * @file linked_list.h
 * @brief Module for a dynamic singly linked list.
 *
 * This module provides basic operations for handling a linked list,
 * including insertion, removal, swapping, sorting, and iteration.
 *
 * Functions allow dynamic memory management and flexible element manipulation,
 * making it suitable for various use cases requiring sequential storage.
 *
 * @author Kelthon Alves
 * @date 2026-06-20
 */

#ifndef AIC_LINKED_LIST_H
#define AIC_LINKED_LIST_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "utils.h"

typedef struct LinkedList List;

List* list_create();
bool list_push(List* list, void* value);
bool list_insert(List* list, int index, void* value);
bool list_append(List* list, void* value);

bool list_get(const List* list, int position, void** got_value);

bool list_pop(List* list, void** popped_value);
bool list_remove_at(List* list, int index, void** removed_value);
bool list_remove_value(List* list, void* target_value, compare_data_cb compare_values,
                 void** removed_value);

bool list_swap(const List* list, int occurrence_index, int destination_index);

uint32_t list_length(const List* list);

bool list_is_empty(const List* list);

void list_reverse(const List* list);

void list_sort(const List* list, const sort_data_cb sort);

void list_foreach(const List* list, const iterator_cb iterator);

List* list_reduce(List* list, reduce_cb reduce);

List* list_filter(const List* list, const filter_cb filter);

List* list_map(const List* list, const map_cb map);

List* list_copy(const List* list);

List* list_from(uint32_t argc, const void* argv[]);

void list_set_destroy_callback(List* list, destroy_data_cb destroy);

void list_clear(List* list);

void list_delete(List* list);

#endif  // AIC_LINKED_LIST_H
