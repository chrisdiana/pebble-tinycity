#include "city_store.h"
#ifdef TC_WORKER
#include <pebble_worker.h>
#else
#include <pebble.h>
#endif
static uint32_t checksum(const uint8_t *p, size_t n) {
  uint32_t h = 2166136261u;
  while (n--)
    h = (h ^ *p++) * 16777619u;
  return h;
}
static bool read_chunks(TCState *city, int base, int hash) {
  uint8_t *p = (uint8_t *)city;
  for (size_t off = 0; off < sizeof(*city); off += 256) {
    size_t n = sizeof(*city) - off;
    if (n > 256) n = 256;
    if (persist_read_data(base + off / 256, p + off, n) != (int)n)
      return false;
  }
  return checksum(p, sizeof(*city)) == (uint32_t)persist_read_int(hash) &&
         tc_valid(city);
}
static bool read_bank(TCState *city, int bank, int *position, bool *paused) {
  int meta = 21 + bank * 4;
  if (persist_read_int(meta) != 1 || !read_chunks(city, 200 + bank * 100, meta + 1))
    return false;
  *position = persist_read_int(meta + 2);
  *paused = persist_read_bool(meta + 3);
  return true;
}
bool tc_store_load(TCState *city, int *position, bool *paused) {
  if (persist_exists(20)) {
    int bank = persist_read_int(20) == 1;
    if (read_bank(city, bank, position, paused)) return true;
    if (read_bank(city, !bank, position, paused)) {
      // The next save must overwrite the corrupt bank, preserving this fallback.
      return persist_write_int(20, !bank) > 0;
    }
  }
  if (persist_read_int(1) != 1 || persist_read_int(2) != (int)sizeof(*city) ||
      !read_chunks(city, 100, 3))
    return false;
  *position = persist_read_int(4);
  *paused = false;
  return true;
}
bool tc_store_save(const TCState *city, int position, bool paused) {
  // Write the inactive bank, then commit its pointer. An interrupted worker
  // checkpoint never destroys the previous complete save.
  int bank = persist_exists(20) ? !(persist_read_int(20) == 1) : 0;
  int meta = 21 + bank * 4;
  persist_delete(meta);
  const uint8_t *p = (const uint8_t *)city;
  for (size_t off = 0; off < sizeof(*city); off += 256) {
    size_t n = sizeof(*city) - off;
    if (n > 256) n = 256;
    if (persist_write_data(200 + bank * 100 + off / 256, p + off, n) != (int)n)
      return false;
  }
  if (persist_write_int(meta + 1, checksum(p, sizeof(*city))) <= 0 ||
      persist_write_int(meta + 2, position) <= 0 ||
      persist_write_bool(meta + 3, paused) <= 0 ||
      persist_write_int(meta, 1) <= 0)
    return false;
  if (persist_write_int(20, bank) <= 0) return false;
  // Reclaim legacy data only after migration has committed, leaving room for
  // both journal banks within Pebble's persistent-storage allowance.
  if (persist_exists(1)) {
    persist_delete(1);
    persist_delete(2);
    persist_delete(3);
    persist_delete(4);
    for (size_t off = 0; off < sizeof(*city); off += 256)
      persist_delete(100 + off / 256);
  }
  return true;
}
