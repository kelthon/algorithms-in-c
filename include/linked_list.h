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

/**
 * @brief Creates a new, empty list.
 *
 * @returns Pointer to the new list, or nullptr on allocation failure
 * (errno set to ENOMEM).
 */
List* list_create();

/**
 * @brief Inserts a value at the head of the list.
 *
 * @param list Target list.
 * @param value Value to store. The list only holds the pointer; ownership
 * stays with the caller unless a destroy callback is set (see
 * list_set_destroy_callback).
 * @returns true on success, false if list or value is nullptr, or on
 * allocation failure (errno set).
 */
bool list_push(List* list, void* value);

/**
 * @brief Inserts a value at the given position, shifting later elements.
 *
 * @param list Target list.
 * @param index Zero-based position; negative values count from the end
 * (see index_from_zero).
 * @param value Value to insert.
 * @returns true on success, false if the index is out of bounds or on
 * allocation failure (errno set).
 */
bool list_insert(List* list, int index, void* value);

/**
 * @brief Inserts a value at the tail of the list.
 *
 * @param list Target list.
 * @param value Value to store.
 * @returns true on success, false if list or value is nullptr, or on
 * allocation failure (errno set).
 */
bool list_append(List* list, void* value);

/**
 * @brief Reads the value at a position without removing it.
 *
 * @param list Target list.
 * @param position Zero-based index; negative values count from the end.
 * @param got_value Output pointer that receives the stored value.
 * @returns true on success, false if the list is empty, the position is
 * out of bounds, or got_value is nullptr (errno set).
 */
bool list_get(const List* list, int position, void** got_value);

/**
 * @brief Removes and returns the value at the head of the list.
 *
 * @param list Target list.
 * @param popped_value Output pointer that receives the removed value.
 * @returns true on success, false if the list is empty (errno set).
 */
bool list_pop(List* list, void** popped_value);

/**
 * @brief Removes and returns the value at the given index.
 *
 * @param list Target list.
 * @param index Zero-based position of the element to remove.
 * @param removed_value Output pointer that receives the removed value.
 * @returns true on success, false if the list is empty or the index is
 * out of bounds (errno set).
 */
bool list_remove_at(List* list, int index, void** removed_value);

/**
 * @brief Removes the first element matching target_value.
 *
 * @param list Target list.
 * @param target_value Value passed as the first argument to compare_values.
 * @param compare_values Callback invoked as compare_values(target_value,
 * node_data); a return of 0 marks a match.
 * @param removed_value Output pointer that receives the removed value.
 * @returns true on success, false if the list is empty or no element
 * matches (errno set).
 */
bool list_remove_value(List* list, void* target_value, ComparisonCallback compare_values,
                 void** removed_value);

/**
 * @brief Swaps the elements at two positions in place.
 *
 * @param list Target list.
 * @param occurrence_index Zero-based index of the first element.
 * @param destination_index Zero-based index of the second element.
 * @returns true on success, false if either index is out of bounds.
 */
bool list_swap(const List* list, int occurrence_index, int destination_index);

/**
 * @brief Returns the number of elements in the list.
 *
 * @param list Target list.
 * @returns Element count, or 0 if list is nullptr (errno set).
 */
uint32_t list_length(const List* list);

/**
 * @brief Checks whether the list is nullptr or has no elements.
 *
 * @param list Target list.
 * @returns true if list is nullptr or empty, false otherwise.
 */
bool list_is_empty(const List* list);

/**
 * @brief Reverses the order of the elements in place.
 *
 * @param list Target list.
 */
void list_reverse(const List* list);

/**
 * @brief Sorts the list in place using the given comparison callback.
 *
 * @param list Target list.
 * @param sort Callback used to compare/reorder adjacent elements.
 */
void list_sort(const List* list, const SortCallback sort);

/**
 * @brief Invokes a callback for every element, in order.
 *
 * @param list Target list.
 * @param iterator Callback invoked once per element.
 */
void list_foreach(const List* list, const IteratorCallback iterator);

/**
 * @brief Reduces the list to a single accumulated result.
 *
 * @param list Target list.
 * @param reduce Callback invoked with the running accumulator and each
 * element.
 * @returns The accumulated result.
 */
List* list_reduce(List* list, ReduceCallback reduce);

/**
 * @brief Builds a new list with the elements that satisfy filter.
 *
 * @param list Source list (left untouched).
 * @param filter Callback that decides whether an element is kept.
 * @returns A new list containing only the matching elements.
 */
List* list_filter(const List* list, const FilterCallback filter);

/**
 * @brief Builds a new list with each element transformed by map.
 *
 * @param list Source list (left untouched).
 * @param map Callback that transforms each element.
 * @returns A new list with the transformed elements.
 */
List* list_map(const List* list, const MapCallback map);

/**
 * @brief Creates a shallow copy of the list.
 *
 * @param list Source list.
 * @returns A new list with the same elements (pointers are shared, not
 * duplicated).
 */
List* list_copy(const List* list);

/**
 * @brief Builds a new list from a raw array of values.
 *
 * @param argc Number of elements in argv.
 * @param argv Array of pointers to copy into the new list, in order.
 * @returns The new list, or nullptr on allocation failure.
 */
List* list_from(uint32_t argc, const void* argv[]);

/**
 * @brief Registers the callback used to free element data.
 *
 * Called for each element on list_clear/list_delete, and for elements
 * replaced or removed without an output pointer.
 *
 * @param list Target list.
 * @param destroy Callback that frees a single element's data, or nullptr
 * to disable automatic freeing.
 */
void list_set_destroy_callback(List* list, DestroyDataCallback destroy);

/**
 * @brief Removes all elements from the list without freeing the list
 * itself.
 *
 * @param list Target list.
 */
void list_clear(List* list);

/**
 * @brief Removes all elements and frees the list.
 *
 * @param list Target list.
 */
void list_delete(List* list);

#endif  // AIC_LINKED_LIST_H
