#ifndef QML_ARRAY_H
#define QML_ARRAY_H

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

// This macro causes compilation error if the given points isn't a "pointer to
// an array pointer"
#define ensure_indirection(ptr) sizeof(typeof(**(ptr)));

typedef char byte;

typedef struct {
  size_t stride;
  size_t capacity;
  size_t length;
  union {
    size_t _;
    struct {
      byte grow;
      byte shrink;
    };
  } factor;
  byte data[];
} arr_header_t;

#define ARR_DEFAULT_CAPACITY 4
#define ARR_DEFAULT_GROW_FACTOR 2
#define ARR_DEFAULT_SHRINK_FACTOR 4

#define ARRH_OFFSET sizeof(arr_header_t)

// Initialize an empty array on heap, with the desired initial capacity
void *_arr_newc(size_t stride, size_t initial_capacity);

// Shorthand for creating a empty array on the heap without using 'sizeof'
// explicitly
#define arr_newc(type, initial_capacity)                                       \
  (type *)_arr_newc(sizeof(type), initial_capacity)

// Shorthand for creating a empty array with 10 items capacity on the heap
// without using 'sizeof' explicitly.
#define arr_new(type) (type *)_arr_newc(sizeof(type), ARR_DEFAULT_CAPACITY)

// Create a dynamic array from a normal one
void *_arr_convert(void *arr_ptr, size_t stride, size_t len);

// Create a dynamic array from a normal one
// This macro is indent to avoid using casting and 'sizeof'
#define arr_convert(src, type, len)                                            \
  (type *)_arr_convert(src, sizeof(type), len);

// Returns the hidden array's header
arr_header_t *arr_header(void *arr);

// Returns the item count for a given array
size_t arr_len(void *arr);

// Returns the total capacity for a given array
size_t arr_capacity(void *arr);

// Return the amount of bytes stored per item
size_t arr_stride(void *arr);

// Return the amount of stored bytes (data only)
size_t arr_storage(void *arr);

void *arr_change_capacity(arr_header_t **header, size_t new_capacity);

// Expand array capacity
void *arr_expand(arr_header_t **header_ptr);

// Collapse array capacity to reduce wast
void *arr_collapse(arr_header_t **header_ptr);

// Appends an new empty slot on a array and returns a pointer for the new item
void *_arr_push(void **arr_ptr);

// Appends an array with a certain value
#define arr_push(arr_ptr, ...)                                                 \
  ({                                                                           \
    ensure_indirection(arr_ptr);                                               \
    typeof(**arr_ptr) *item = _arr_push((void **)arr_ptr);                     \
    *item = (__VA_ARGS__);                                                     \
  })

// Remove a slice of a given array. Also copy its contents to the out buffer.
void _arr_slice(void **arr_ptr, size_t start, size_t len, void *out);

// Remove a slice of a given array. Also copy its contents to the out buffer.
#define arr_slice(arr_ptr, start, len, out)                                    \
  ensure_indirection(arr_ptr);                                                 \
  _arr_slice((void **)arr_ptr, start, len, out)

// Remove a slice of a given array
#define arr_slicen(arr_ptr, start, len)                                        \
  ensure_indirection(arr_ptr);                                                 \
  arr_slice((void **)arr_ptr, start, len, NULL)

// Remove a single element
#define arr_drop(arr_ptr, index)                                               \
  ensure_indirection(arr_ptr);                                                 \
  arr_slice((void **)arr_ptr, index, 1, NULL)

// Remove a single element and copy it to the out buffer
#define arr_dropout(arr_ptr, index, out)                                       \
  ensure_indirection(arr_ptr);                                                 \
  arr_slice((void **)arr_ptr, index, 1, out)

// Remove last array item, and copy it's value to the 'out' pointer
void arr_popout(void **arr_ptr, void *out);

// Shorthand for remove last array item without returning it
#define arr_pop(arr_ptr)                                                       \
  ensure_indirection(arr_ptr);                                                 \
  arr_popout((void **)arr_ptr, NULL)

// Free a array created with arr_new()
void arr_free(void *arr);

// Prints header data to the stdout
void arr_log_header(arr_header_t *header);

// Print header data from array
#define arr_log(arr) arr_log_header(arr_header(arr))

#endif
