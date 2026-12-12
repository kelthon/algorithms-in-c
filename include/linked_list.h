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
#include "sort.h"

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
 * (see index_normalize).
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
 * node_data, context); a return of 0 marks a match.
 * @param context Forwarded unchanged to compare_values; may be nullptr.
 * @param removed_value Output pointer that receives the removed value.
 * @returns true on success, false if the list is empty or no element
 * matches (errno set).
 */
bool list_remove_value(List* list, void* target_value,
                       ComparisonCallback compare_values, void* context,
                       void** removed_value);

/**
 * @brief Swaps the elements at two positions in place.
 *
 * @param list Target list.
 * @param occurrence_index Index of the first element; negative values
 * count from the end.
 * @param destination_index Index of the second element; negative values
 * count from the end.
 * @returns true on success (including both indices naming the same
 * element), false if the list is empty or either index is out of bounds
 * (errno set).
 */
bool list_swap(List* list, int occurrence_index, int destination_index);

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
void list_reverse(List* list);

/**
 * @brief Sorts the list in place using the given comparison callback.
 *
 * @param list Target list.
 * @param compare Callback that orders two elements (see ComparisonCallback).
 * @param context Forwarded unchanged to compare; may be nullptr.
 */
void list_sort(List* list, SortAlgorithmCallback sort,
               ComparisonCallback compare, void* context);

/**
 * @brief Invokes a callback for every element, in order.
 *
 * @param list Target list.
 * @param iterator Callback invoked once per element with its data and
 * zero-based index.
 * @param context Forwarded unchanged to iterator; may be nullptr.
 */
void list_foreach(const List* list, IteratorCallback iterator, void* context);

/**
 * @brief Folds every element, in order, into a caller-owned accumulator.
 *
 * The caller initializes the accumulator before the call; reduce updates it
 * in place (e.g. accumulator points to an int that receives a sum).
 *
 * @param list Source list (left untouched).
 * @param reduce Callback invoked with the accumulator and each element.
 * @param accumulator Caller-owned result storage; must not be nullptr.
 */
void list_reduce(const List* list, ReduceCallback reduce, void* accumulator);

/**
 * @brief Builds a new list with the elements that satisfy filter.
 *
 * @param list Source list (left untouched).
 * @param filter Callback that returns true for elements to keep.
 * @param context Forwarded unchanged to filter; may be nullptr.
 * @returns A new list containing only the matching elements (pointers are
 * shared with the source list).
 */
List* list_filter(const List* list, FilterCallback filter, void* context);

/**
 * @brief Builds a new list with each element transformed by map.
 *
 * @param list Source list (left untouched).
 * @param map Callback that returns the transformed value for each element.
 * @param context Forwarded unchanged to map; may be nullptr.
 * @returns A new list with the values returned by map. If map allocates
 * them, set a destroy callback on the new list to avoid leaks.
 */
List* list_map(const List* list, MapCallback map, void* context);

/**
 * @brief Creates a copy of the list.
 *
 * With copy == nullptr the copy is shallow: both lists share the same data
 * pointers, so at most one of them may have a destroy callback (otherwise
 * each element is freed twice).
 *
 * @param list Source list.
 * @param copy Callback that duplicates one element, or nullptr for a
 * shallow copy.
 * @param context Forwarded unchanged to copy; may be nullptr.
 * @returns A new list, or nullptr on failure (errno set).
 */
List* list_copy(const List* list, CopyDataCallback copy, void* context);

/**
 * @brief Builds a new list from a raw array of values.
 *
 * @param argc Number of elements in argv.
 * @param argv Array of pointers to copy into the new list, in order; may be
 * nullptr when argc is 0.
 * @returns The new list, or nullptr on invalid argument (EINVAL) or
 * allocation failure (ENOMEM).
 */
List* list_from(uint32_t argc, const void* argv[]);

/**
 * @brief Copies the list's element pointers into a newly allocated array.
 *
 * The caller owns the returned array and must free() it. Element pointers
 * remain shared with the list.
 *
 * @param list Source list.
 * @param array_length Output pointer that receives the number of elements.
 * @returns Newly allocated array of element pointers, or nullptr if the list
 * is empty (*array_length set to 0, errno unchanged) or on error (EINVAL for
 * null arguments, EOVERFLOW if size overflows, ENOMEM on allocation failure).
 */
void** list_to_array(const List* list, uint32_t* array_length);

void** list_to_array(const List* list, uint32_t* array_length);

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
void list_delete(List** list);

#endif  // AIC_LINKED_LIST_H
