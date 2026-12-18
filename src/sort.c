#include "sort.h"

#include <stdint.h>
#include <stdlib.h>
#include <errno.h>

typedef struct {
  ComparisonCallback compare;
  void* context;
} QSortAdapterState;

static thread_local QSortAdapterState g_qsort_state = {nullptr, nullptr};

static int comparison_adapter(const void* left, const void* right) {
  const void* left_value = *(const void* const*)left;
  const void* right_value = *(const void* const*)right;
  return g_qsort_state.compare(left_value, right_value, g_qsort_state.context);
}

void qsort_adapter(void* argv[], uint32_t argc, ComparisonCallback compare,
                   void* context) {
  if (argv == nullptr || compare == nullptr) {
    errno = EINVAL;
    return;
  }

  if (argc <= 1) {
    return;
  }

  const QSortAdapterState previous = g_qsort_state;
  g_qsort_state = (QSortAdapterState){.compare = compare, .context = context};

  qsort(argv, argc, sizeof(void*), comparison_adapter);

  g_qsort_state = previous;
  return;
}
