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

/**
 * @brief Compares two elements.
 *
 * @returns A negative value if left_value comes before right_value, 0 if
 * they match, a positive value if left_value comes after right_value.
 */
typedef int (*ComparisonCallback)(const void* left_value,
                                  const void* right_value, void* context);

/// @brief Called once per element during a list_foreach traversal.
typedef void (*IteratorCallback)(void* data, uint32_t index, void* context);

/// @brief Decides whether an element should be kept in list_filter.
typedef bool (*FilterCallback)(void* data, uint32_t index, void* context);

/// @brief Transforms an element in list_map.
typedef void* (*MapCallback)(void* data, uint32_t index, void* context);

/// @brief Folds one element into the caller-owned accumulator, in place.
typedef void (*ReduceCallback)(void* accumulator, const void* data,
                               uint32_t index);

/// @brief Duplicates an element's data for list_copy.
typedef void* (*CopyDataCallback)(const void* data, void* context);

/// @brief Frees a single element's data. Used on removal/deletion.
typedef void (*DestroyDataCallback)(void** data);

/**
 * @brief Converts a possibly negative position into a zero-based index.
 *
 * Non-negative positions count from the head (0 is the first element);
 * negative positions count from the tail (-1 is the last element).
 *
 * @param position Index to convert; valid range is -max..max-1.
 * @param max Number of elements (i.e., the list length).
 * @param index Output pointer that receives the normalized index; left
 * untouched on failure.
 * @returns true on success, false if position is out of bounds, max is 0,
 * or index is nullptr (errno set to EINVAL).
 */
bool index_from_zero(int32_t position, uint32_t max, uint32_t* index);

#endif  // AIC_UTILS_H
