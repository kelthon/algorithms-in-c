/**
 * @file sort.h
 * @brief
 *
 * @author kelthon
 * @date 2026-12-12
 */
#ifndef AIC_SORT_H
#define AIC_SORT_H

#include "utils.h"

typedef void (*SortAlgorithmCallback)(void* argv[], uint32_t argc,
                                      ComparisonCallback compare,
                                      void* context);

void qsort_adapter(void* argv[], uint32_t argc, ComparisonCallback compare,
                   void* context);

#endif  // AIC_SORT_H
