# API Usage Guide

How to use the library correctly from the caller's side: who frees what,
how to write callbacks, and how to detect errors. The rules apply to every
module; the examples use the linked list.

For the contract of each individual function, read its documentation in
`include/*.h`. For the rules library code must follow, see
[Code Guidelines → API Design Conventions](code-guidelines.md#api-design-conventions).

## Table of contents

- [Ownership: who frees the data](#ownership-who-frees-the-data)
  - [Without a destroy callback](#without-a-destroy-callback)
  - [With a destroy callback](#with-a-destroy-callback)
  - [Taking data back out](#taking-data-back-out)
  - [Functions that build a new list](#functions-that-build-a-new-list)
- [Callbacks](#callbacks)
  - [The context parameter](#the-context-parameter)
  - [Callback types](#callback-types)
- [Errors](#errors)
- [Indices](#indices)

---

## Ownership: who frees the data

The library stores **pointers**, never copies of your values. Every block
allocated with `malloc` must be freed exactly once: never freeing it is a
leak, freeing it twice is a double free. So for every pointer you store,
it must be clear whether **you** or **the container** frees it.

### Without a destroy callback

By default the container owns only its own nodes. Deleting or clearing it
never touches your data:

```c
int values[] = {1, 2, 3};  // stack memory: must never be freed
List* list = list_create();

for (int i = 0; i < 3; i++) {
  list_push(list, &values[i]);
}

list_delete(&list);  // frees the nodes and the list; values is untouched
```

This is the only safe default: the container can't know whether a pointer
came from `malloc`, from the stack or from a global.

### With a destroy callback

Registering a destroy callback hands ownership of the data to the
container. It then calls the callback for every element it discards
(`list_clear`, `list_delete`, and removals without an output pointer):

```c
static void free_int(void** data) {
  free(*data);
  *data = nullptr;
}

List* list = list_create();
list_set_destroy_callback(list, free_int);

int* value = malloc(sizeof *value);
*value = 42;
list_push(list, value);  // the list now owns value

list_delete(&list);      // calls free_int(value)
```

`src/main.c` has a complete example.

### Taking data back out

Removal functions with an output pointer (`list_pop`, `list_remove_at`,
`list_remove_value`) **give ownership back to you**, even when a destroy
callback is set. The container does not destroy what it hands back:

```c
int* popped = nullptr;
if (list_pop(list, (void**)&popped)) {
  printf("%d\n", *popped);  // still valid
  free(popped);             // your responsibility now
}
```

Passing `nullptr` as the output pointer means "I don't want it back", so
the container destroys the data (if it has a destroy callback):

```c
list_pop(list, nullptr);  // calls the destroy callback, if any
```

### Functions that build a new list

Some functions return a new list. Check whether it **shares** the data
with the source or holds **new** data:

| Function | Data in the new list | Rule |
| --- | --- | --- |
| `list_filter` | Shared with the source | At most one of the two lists may have a destroy callback |
| `list_copy(list, nullptr, ctx)` | Shared (shallow copy) | Same as above |
| `list_copy(list, copy, ctx)` | New, returned by `copy` | Give the new list a destroy callback, or free the data yourself |
| `list_map` | New, returned by `map` | Same as above, if `map` allocates |

> `list_filter`, `list_map` and `list_copy` are declared but not
> implemented yet ([#7](https://github.com/kelthon/algorithms-in-c/issues/7));
> the rules above are the contract they will follow.

Sharing data between two lists that both have a destroy callback frees
every element twice:

```c
List* copy = list_copy(original, nullptr, nullptr);
list_set_destroy_callback(copy, free_int);  // original already has one

list_delete(&original);  // frees every element
list_delete(&copy);      // frees them again: double free
```

## Callbacks

A callback is a function you pass to the library for it to call back,
e.g. once per element in `list_foreach`.

### The context parameter

C has no closures: a function can't see the local variables of the place
where it was passed. Without help, a callback that needs state would have
to use a global variable. Instead, every callback that may need state
receives a `void* context` as its **last** parameter, and the library
passes it through **untouched** from your call:

```c
/// Adds each element to the int that context points to.
static void sum_ints(void* data, uint32_t index, void* context) {
  (void)index;
  *(int*)context += *(int*)data;
}

int sum = 0;
list_foreach(list, sum_ints, &sum);  // the list forwards &sum to sum_ints
```

`context` can point to anything: an accumulator, a `struct` with several
fields, a threshold for a filter. Pass `nullptr` when the callback needs
nothing. Because the state lives in your stack frame, two traversals with
different contexts never interfere.

### Callback types

Declared in `include/utils.h`. Callbacks receive the **element data**,
never the container's internal nodes.

| Type | Signature | Returns |
| --- | --- | --- |
| `ComparisonCallback` | `int (const void* left, const void* right, void* context)` | `< 0` if left comes first, `0` if equal, `> 0` if right comes first; used for searching and sorting |
| `IteratorCallback` | `void (void* data, uint32_t index, void* context)` | nothing; runs once per element |
| `FilterCallback` | `bool (void* data, uint32_t index, void* context)` | `true` to keep the element |
| `MapCallback` | `void* (void* data, uint32_t index, void* context)` | the transformed value |
| `ReduceCallback` | `void (void* accumulator, const void* data, uint32_t index)` | nothing; updates the accumulator in place (the accumulator plays the role of the context) |
| `CopyDataCallback` | `void* (const void* data, void* context)` | a copy of `data` |
| `DestroyDataCallback` | `void (void** data)` | nothing; frees `*data` |

A filter that needs a parameter takes it from the context:

```c
/// Keeps the elements greater than the int that context points to.
static bool greater_than(void* data, uint32_t index, void* context) {
  (void)index;
  return *(int*)data > *(int*)context;
}

int min = 10;
List* big = list_filter(list, greater_than, &min);
```

## Errors

A function that can fail returns `bool` (or a status-carrying scalar) and
sets `errno` to `EINVAL` or `ENOMEM` on failure. Output parameters are
only written on success.

```c
int* value = nullptr;
if (!list_get(list, 5, (void**)&value)) {
  perror("list_get");  // "list_get: Invalid argument"
  return;
}
```

Two details:

- **Check the return value, not `errno`.** `errno` is only meaningful
  after a call reports failure; successful calls may leave an old value
  in it.
- **Scalar helpers report failure only through `errno`.** `list_length`
  and `index_from_zero` always return a number, so the only way to know
  whether it is valid is `errno`. Clear it before the call:

  ```c
  errno = 0;
  uint32_t index = index_from_zero(position, length);
  if (errno == EINVAL) {
    // position was out of bounds
  }
  ```

The full rationale is in
[Code Guidelines → Error Handling](code-guidelines.md#error-handling).

## Indices

Functions that take a position accept negative values, counted from the
end, like Python:

| Position | Element (length 4) |
| --- | --- |
| `0` | first |
| `3` | last |
| `-1` | last |
| `-4` | first |
| `4`, `-5` | out of bounds: the call fails with `EINVAL` |
