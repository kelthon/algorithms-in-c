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
 * Signature: `int fn(const void* left_value, const void* right_value, void*
 * context)`
 *
 * @param left_value Pointer to the first element (or target value in searches).
 * @param right_value Pointer to the second element.
 * @param context Optional user-defined context forwarded from the caller; may
 * be nullptr.
 * @returns A negative value if left_value comes before right_value, 0 if
 * they match, or a positive value if left_value comes after right_value.
 */
typedef int (*ComparisonCallback)(const void* left_value,
                                  const void* right_value, void* context);

/**
 * @brief Called once per element during a traversal (e.g., list_foreach).
 *
 * Signature: `void fn(void* data, uint32_t index, void* context)`
 *
 * @param data Pointer to the current element's data.
 * @param index Zero-based position of the current element.
 * @param context Optional user-defined context forwarded from the caller; may
 * be nullptr.
 */
typedef void (*IteratorCallback)(void* data, uint32_t index, void* context);

/**
 * @brief Decides whether an element should be kept (e.g., list_filter).
 *
 * Signature: `bool fn(void* data, uint32_t index, void* context)`
 *
 * @param data Pointer to the current element's data.
 * @param index Zero-based position of the current element.
 * @param context Optional user-defined context forwarded from the caller; may
 * be nullptr.
 * @returns true to keep the element, false to exclude it.
 */
typedef bool (*FilterCallback)(void* data, uint32_t index, void* context);

/**
 * @brief Transforms an element into a new value (e.g., list_map).
 *
 * Signature: `void* fn(void* data, uint32_t index, void* context)`
 *
 * @param data Pointer to the current element's data.
 * @param index Zero-based position of the current element.
 * @param context Optional user-defined context forwarded from the caller; may
 * be nullptr.
 * @returns Pointer to the transformed element.
 */
typedef void* (*MapCallback)(void* data, uint32_t index, void* context);

/**
 * @brief Folds one element into the caller-owned accumulator, in place.
 *
 * Signature: `void fn(void* accumulator, const void* data, uint32_t index)`
 *
 * @param accumulator Caller-owned storage updated with the running result.
 * @param data Pointer to the current element's data (read-only).
 * @param index Zero-based position of the current element.
 */
typedef void (*ReduceCallback)(void* accumulator, const void* data,
                               uint32_t index);

/**
 * @brief Duplicates an element's data (e.g., for deep copy in list_copy).
 *
 * Signature: `void* fn(const void* data, void* context)`
 *
 * @param data Pointer to the element's data to duplicate.
 * @param context Optional user-defined context forwarded from the caller; may
 * be nullptr.
 * @returns Pointer to the newly allocated/copied data, or nullptr on failure.
 */
typedef void* (*CopyDataCallback)(const void* data, void* context);

/**
 * @brief Frees a single element's data. Used on removal/deletion.
 *
 * Signature: `void fn(void** data)`
 *
 * @param data Address of the element's data pointer; implementations should
 * free `*data` and set `*data = nullptr`.
 */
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
 * @returns true on success, false if index is nullptr (errno set to EINVAL),
 * or if max is 0 or position is out of bounds (errno set to ERANGE).
 */
bool index_normalize(int32_t position, uint32_t max, uint32_t* index);

#endif  // AIC_UTILS_H
