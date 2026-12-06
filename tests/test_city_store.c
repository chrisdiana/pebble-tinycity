#include "stubs/pebble.h"
#include "../src/c/city_store.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static struct { int size; uint8_t data[256]; } entries[400], backup[400];
static int writes_before_failure = -1;
bool persist_exists(uint32_t k) { return entries[k].size > 0; }
int persist_read_data(uint32_t k, void *p, size_t n) {
  if (!persist_exists(k)) return -1;
  if (n > (size_t)entries[k].size) n = entries[k].size;
  memcpy(p, entries[k].data, n);
  return n;
}
int32_t persist_read_int(uint32_t k) {
  int32_t value = 0; persist_read_data(k, &value, sizeof(value)); return value;
}
bool persist_read_bool(uint32_t k) { return entries[k].data[0] && persist_exists(k); }
int persist_write_data(uint32_t k, const void *p, size_t n) {
  assert(k < 400 && n <= 256);
  if (writes_before_failure == 0) return -1;
  if (writes_before_failure > 0) writes_before_failure--;
  int total = n - entries[k].size;
  for (int i = 0; i < 400; i++) total += entries[i].size;
  if (total > 4096) return -1;
  memcpy(entries[k].data, p, n); entries[k].size = n; return n;
}
int persist_write_int(uint32_t k, int32_t v) { return persist_write_data(k, &v, sizeof(v)); }
int persist_write_bool(uint32_t k, bool v) { return persist_write_data(k, &v, sizeof(v)); }
int persist_delete(uint32_t k) { entries[k].size = 0; return 0; }
static void legacy(const TCState *city) {
  const uint8_t *p = (const uint8_t *)city;
  uint32_t hash = 2166136261u;
  for (size_t n = 0; n < sizeof(*city); n++) hash = (hash ^ p[n]) * 16777619u;
  persist_write_int(1, 1); persist_write_int(2, sizeof(*city));
  persist_write_int(3, hash); persist_write_int(4, 0x020707);
  for (size_t off = 0; off < sizeof(*city); off += 256) {
    size_t n = sizeof(*city) - off; if (n > 256) n = 256;
    persist_write_data(100 + off / 256, p + off, n);
  }
}
int main(void) {
  TCState first, second, got;
  int pos; bool paused;
  tc_init(&first, 0, 1); second = first; tc_month(&second);
  assert(!tc_store_load(&got, &pos, &paused));
  legacy(&first);
  assert(tc_store_load(&got, &pos, &paused) && !paused && pos == 0x020707);
  memcpy(backup, entries, sizeof(entries));
  // Every possible failed write during legacy migration preserves the old save.
  for (int fail = 0; fail < 14; fail++) {
    memcpy(entries, backup, sizeof(entries)); writes_before_failure = fail;
    bool saved = tc_store_save(&second, 123, true);
    assert(tc_store_load(&got, &pos, &paused));
    assert(!memcmp(&got, saved ? &second : &first, sizeof(got)));
    assert(paused == saved);
  }
  writes_before_failure = -1;
  memcpy(entries, backup, sizeof(entries));
  assert(tc_store_save(&first, 42, false));
  assert(!persist_exists(1));
  memcpy(backup, entries, sizeof(entries));
  // An interrupted worker checkpoint leaves the committed bank intact.
  for (int fail = 0; fail < 14; fail++) {
    memcpy(entries, backup, sizeof(entries)); writes_before_failure = fail;
    bool saved = tc_store_save(&second, 99, true);
    assert(tc_store_load(&got, &pos, &paused));
    assert(!memcmp(&got, saved ? &second : &first, sizeof(got)));
    assert(pos == (saved ? 99 : 42) && paused == saved);
  }
  writes_before_failure = -1;
  memcpy(entries, backup, sizeof(entries));
  assert(tc_store_save(&second, 99, true));
  int bank = persist_read_int(20);
  entries[200 + bank * 100].data[0] ^= 1;
  assert(tc_store_load(&got, &pos, &paused));
  assert(!memcmp(&got, &first, sizeof(got)) && pos == 42 && !paused);
  writes_before_failure = 0;
  assert(!tc_store_save(&second, 99, true));
  assert(tc_store_load(&got, &pos, &paused));
  assert(!memcmp(&got, &first, sizeof(got)));
  puts("TinyCity journal/migration/failure tests passed");
}
