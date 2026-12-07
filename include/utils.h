/**
 * @file utils.h
 * @brief Module for a utils functions.
 *
 * This module provides basic operations for handling a small issues
 *
 * @author Kelthon Alves
 * @date 2025-10-21
 */

#ifndef AIC_UTILS_H
#define AIC_UTILS_H

#include <stdint.h>

/// @brief Compares target_value against current_value; 0 means a match.
typedef int (*ComparisonCallback)(void* target_value, void* current_value);

/// @brief Compares two adjacent elements to decide sort order.
typedef void (*SortCallback)(void* previous, void* next, uint32_t index);

/// @brief Called once per element during a list_foreach traversal.
typedef void (*IteratorCallback)(void* previous, void* next, uint32_t index);

/// @brief Combines the running accumulator with the next element.
typedef void (*ReduceCallback)(void* previous, void* next, uint32_t index);

/// @brief Decides whether an element should be kept in list_filter.
typedef void (*FilterCallback)(void* previous, void* next, uint32_t index);

/// @brief Transforms an element in list_map.
typedef void (*MapCallback)(void* previous, void* next, uint32_t index);

/// @brief Duplicates an element's data for list_copy.
typedef void (*CopyDataCallback)(void* data);

/// @brief Frees a single element's data. Used on removal/deletion.
typedef void (*DestroyDataCallback)(void** data);

/**
 * @brief Normalizes a negative index into a positive index relative to the
 * list head.
 *
 * This function returns a zero-based positive index or 0 if the index is
 * out of bounds.
 *
 * @param index The possibly negative index.
 * @param max The maximum index (i.e., the list length).
 * @returns A normalized zero-based index, or 0 if out of bounds (errno
 * set).
 */
uint32_t index_from_zero(int32_t position, uint32_t max);

/**
 * @brief Swaps the pointers stored in two variables, in place.
 *
 * Uses the XOR swap, so no temporary is needed. If both arguments point to
 * the same variable, or the two variables already hold the same address,
 * nothing changes.
 *
 * @param left Address of the first pointer; must not be nullptr.
 * @param right Address of the second pointer; must not be nullptr.
 * On error (left or right is nullptr) errno is set to EINVAL and neither
 * pointer is modified.
 */
void xor_swap_pointers(void** left, void** right);

#endif  // AIC_UTILS_H
