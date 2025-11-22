#ifndef QML_ARRAY_C
#define QML_ARRAY_C

#include "./array.h"
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define MAX(a, b) ((a) > (b) ? (a) : (b))

void *_arr_newc(size_t stride, size_t initial_capacity) {
  size_t storage_size = stride * initial_capacity;
  arr_header_t *header = (arr_header_t *)malloc(ARRH_OFFSET + storage_size);

  header->stride = stride;
  header->capacity = initial_capacity;
  header->length = 0;
  header->factor.grow = ARR_DEFAULT_GROW_FACTOR;
  header->factor.shrink = ARR_DEFAULT_SHRINK_FACTOR;

  return (void *)header->data;
}

void *_arr_convert(void *src, size_t stride, size_t len) {
  void *dynamic = _arr_newc(stride, len);

  memcpy(dynamic, src, len * stride);
  arr_header(dynamic)->length = len;

  return dynamic;
}

arr_header_t *arr_header(void *arr) {
  arr_header_t *header = (arr_header_t *)(((byte *)arr) - ARRH_OFFSET);

  return header;
}

size_t arr_len(void *arr) { return arr_header(arr)->length; }

size_t arr_capacity(void *arr) { return arr_header(arr)->capacity; }

size_t arr_stride(void *arr) { return arr_header(arr)->stride; }

size_t arr_storage(void *arr) {
  arr_header_t *header = arr_header(arr);

  return header->stride * header->length;
}

void *arr_change_capacity(arr_header_t **header, size_t new_capacity) {
  size_t storage_size = new_capacity * (*header)->stride;
  void *new_header = realloc(*header, ARRH_OFFSET + storage_size);

  if (new_header == NULL) {
    perror("Can't resize array");
    exit(1);
  }

  (*header) = new_header;
  (*header)->capacity = new_capacity;

  return (void *)(*header)->data;
}

void *arr_expand(arr_header_t **header_ptr) {
  arr_header_t *header = *header_ptr;

  // Check overflow
  if (header->length > header->capacity) {
    size_t capacity = header->capacity;
    size_t grow_factor = header->factor.grow;
    size_t new_capacity = capacity + MAX(1, capacity * grow_factor);

    return arr_change_capacity(header_ptr, new_capacity);
  }

  return header->data;
}

void *arr_collapse(arr_header_t **header_ptr) {
  arr_header_t *header = *header_ptr;

  size_t capacity = header->capacity;
  size_t shrink_factor = header->factor.shrink;
  size_t new_capacity = MAX(1, capacity / shrink_factor);

  // Check if collapse is needed
  if (header->length < new_capacity)
    return arr_change_capacity(header_ptr, new_capacity);

  return header->data;
}
void *_arr_push(void **arr_ptr) {
  arr_header_t *header = arr_header(*arr_ptr);

  size_t offset = header->length++ * header->stride;
  *arr_ptr = arr_expand(&header);

  return header->data + offset;
}

void _arr_slice(void **arr_ptr, size_t start, size_t len, void *out) {
  arr_header_t *header = arr_header(*arr_ptr);

  byte *slice = header->data + (start * header->stride);
  byte *after_slice = slice + (len * header->stride);

  if (out != NULL)
    memcpy(out, slice, len * header->stride);

  size_t after_slice_len = header->length - (start + len);
  memcpy(slice, after_slice, after_slice_len * header->stride);

  header->length -= len;
  *arr_ptr = arr_collapse(&header);
}

void arr_popout(void **arr_ptr, void *out) {
  arr_header_t *header = arr_header(*arr_ptr);

  arr_slice(arr_ptr, header->length - 1, 1, out);
}

void arr_free(void *arr) {
  arr_header_t *header = arr_header(arr);
  free(header);
}

void arr_log_header(arr_header_t *header) {
  printf("stride: %ld\n", header->stride);
  printf("capacity: %ld\n", header->capacity);
  printf("length: %ld\n", header->length);
}

#endif
