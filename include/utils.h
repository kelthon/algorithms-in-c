/**
 * @file utils.h
 * @brief Module for a utils functions.
 *
 * This module provides basic operations for handling a small issues
 *
 * @author Kelthon
 * @date 2025-10-21
 */

#ifndef AIC_UTILS_H
#define AIC_UTILS_H

#include <stdint.h>

typedef void (*destroy_data_cb)(void** data);

typedef int (*compare_data_cb)(void* target_value, void* current_value);

typedef void (*sort_data_cb)(void* previous, void* next, uint32_t index);

typedef void (*iterator_cb)(void* previous, void* next, uint32_t index);

typedef void (*reduce_cb)(void* previous, void* next, uint32_t index);

typedef void (*filter_cb)(void* previous, void* next, uint32_t index);

typedef void (*map_cb)(void* previous, void* next, uint32_t index);

uint32_t index_from_zero(int32_t position, uint32_t max);

#endif  // AIC_UTILS_H
