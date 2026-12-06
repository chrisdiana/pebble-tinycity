#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
bool persist_exists(uint32_t key);
int32_t persist_read_int(uint32_t key);
bool persist_read_bool(uint32_t key);
int persist_read_data(uint32_t key, void *data, size_t size);
int persist_write_int(uint32_t key, int32_t value);
int persist_write_bool(uint32_t key, bool value);
int persist_write_data(uint32_t key, const void *data, size_t size);
int persist_delete(uint32_t key);
