#include "../src/c/sim.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint32_t seed = 1;
static uint32_t random_value(void) { seed = seed * 1664525u + 1013904223u; return seed; }
static void verify(TCState *s) {
  bool powered[2304] = {0};
  int queue[2304], head = 0, tail = 0;
  for (int i = 0; i < 128; i++) if (s->buildings[i].type == TC_POWERPLANT) {
    int n = s->buildings[i].y * 48 + s->buildings[i].x;
    if (!powered[n]) { powered[n] = true; queue[tail++] = n; }
  }
  while (head < tail) {
    int n = queue[head++], x = n % 48, y = n / 48;
    const int dx[] = {0, 1, 0, -1}, dy[] = {-1, 0, 1, 0};
    for (int d = 0; d < 4; d++) {
      int nx = x + dx[d], ny = y + dy[d], nn = ny * 48 + nx;
      if (nx < 0 || nx >= 48 || ny < 0 || ny >= 48) continue;
      if ((tc_connection(s, nx, ny) & TC_POWER_MASK) && !powered[nn]) {
        powered[nn] = true; queue[tail++] = nn;
      }
    }
  }
  tc_refresh(s);
  for (int i = 0; i < 128; i++) if (s->buildings[i].type)
    assert(!!(s->buildings[i].flags & TC_POWERED) ==
           powered[s->buildings[i].y * 48 + s->buildings[i].x]);
}
int main(void) {
  TCState s;
  for (int trial = 0; trial < 200; trial++) {
    memset(&s, 0, sizeof(s));
    for (int i = 0; i < 128; i++) {
      s.buildings[i].x = random_value() % 48;
      s.buildings[i].y = (random_value() >> 8) % 48;
      s.buildings[i].type = i < 2 ? TC_POWERPLANT : TC_RESIDENTIAL;
    }
    for (int n = 0; n < 2304; n++) {
      bool wire = trial == 0 || (trial > 1 && (random_value() >> 24) < (uint32_t)(trial % 256));
      if (wire) s.connections[n / 4] |= TC_POWER_MASK << ((n % 4) * 2);
    }
    verify(&s);
  }
  // A connected serpentine wire forces propagation back across each row.
  memset(&s, 0, sizeof(s));
  s.buildings[0] = (TCBuilding){.x=0,.y=0,.type=TC_POWERPLANT};
  s.buildings[1] = (TCBuilding){.x=0,.y=46,.type=TC_RESIDENTIAL};
  for (int y = 0; y < 48; y++) for (int x = 0; x < 48; x++) {
    if (y % 2 == 0 || x == ((y / 2) % 2 == 0 ? 47 : 0)) {
      int n = y * 48 + x; s.connections[n / 4] |= 2 << ((n % 4) * 2);
    }
  }
  verify(&s);
  assert(s.buildings[1].flags & TC_POWERED);
  puts("TinyCity compact power flood-fill equivalence tests passed");
}
