/* TinyCity Pebble port, modified 2026-12-01. GPL-3.0; see LICENSE.
 * Simulation translated from chrisdiana/TinyCity src/sim.py. */
#include "sim.h"
#include <stdlib.h>
#include <string.h>
extern bool tc_terrain_land(int map, int x, int y);
const TCInfo tc_info[23] = {
    [0] = {"None", 0, 0, 0},           [1] = {"Residential", 100, 2, 2},
    [2] = {"Commercial", 100, 2, 2},   [3] = {"Industrial", 100, 2, 2},
    [4] = {"Power Plant", 3000, 3, 3}, [5] = {"Park", 50, 2, 2},
    [6] = {"Police", 500, 2, 2},       [7] = {"Fire Station", 500, 2, 2},
    [8] = {"Stadium", 3000, 3, 3},     [9] = {"Rubble", 0, 1, 1},
    [11] = {"Theme Park", 5000, 3, 3}, [12] = {"Skyscraper", 8000, 3, 3},
    [13] = {"Trees", 10, 1, 1},        [14] = {"School", 500, 2, 2},
    [20] = {"Road", 10, 1, 1},         [21] = {"Power Line", 5, 1, 1},
    [22] = {"Bulldoze", 1, 1, 1}};
static bool inside(int x, int y) {
  return x >= 0 && y >= 0 && x < 48 && y < 48;
}
static uint32_t rng(TCState *s) {
  uint32_t x = s->rng;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  return s->rng = x;
}
static int bit(const uint8_t *a, int n) { return (a[n >> 3] >> (n & 7)) & 1; }
static void setbit(uint8_t *a, int n, int v) {
  if (v)
    a[n >> 3] |= 1 << (n & 7);
  else
    a[n >> 3] &= ~(1 << (n & 7));
}
int tc_terrain(const TCState *s, int x, int y) {
  return !inside(x, y) || bit(s->terrain, y * 48 + x);
}
int tc_connection(const TCState *s, int x, int y) {
  if (!inside(x, y))
    return 0;
  int n = y * 48 + x;
  return (s->connections[n >> 2] >> ((n & 3) * 2)) & 3;
}
static void setcon(TCState *s, int x, int y, int v) {
  if (!inside(x, y))
    return;
  int n = y * 48 + x, k = (n & 3) * 2;
  s->connections[n >> 2] =
      (s->connections[n >> 2] & ~(3 << k)) | ((v & 3) << k);
}
int tc_building_at(const TCState *s, int x, int y) {
  if (!inside(x, y))
    return -1;
  for (int i = 0; i < 128; i++) {
    const TCBuilding *b = &s->buildings[i];
    if (b->type && x >= b->x && y >= b->y && x < b->x + b->width &&
        y < b->y + b->height)
      return i;
  }
  return -1;
}
int tc_road_connections(const TCState *s, const TCBuilding *b) {
  int n = 0;
  for (int i = 0; i < b->width; i++) {
    n += !!(tc_connection(s, b->x + i, b->y - 1) & 1);
    n += !!(tc_connection(s, b->x + i, b->y + b->height) & 1);
  }
  for (int i = 0; i < b->height; i++) {
    n += !!(tc_connection(s, b->x - 1, b->y + i) & 1);
    n += !!(tc_connection(s, b->x + b->width, b->y + i) & 1);
  }
  return n;
}
static int dist(const TCBuilding *a, const TCBuilding *b) {
  return abs(a->x - b->x) + abs(a->y - b->y);
}
static void destroy(TCState *s, TCBuilding *b, bool rubble) {
  for (int y = b->y; y < b->y + b->height; y++)
    for (int x = b->x; x < b->x + b->width; x++)
      setcon(s, x, y, 0);
  b->type = rubble ? TC_RUBBLE : TC_NONE;
  b->density = b->fire = b->flags = 0;
}
static int neighbors(const TCState *s, int x, int y, int mask) {
  return (!!(tc_connection(s, x, y - 1) & mask)) |
         ((!!(tc_connection(s, x + 1, y) & mask)) << 1) |
         ((!!(tc_connection(s, x, y + 1) & mask)) << 2) |
         ((!!(tc_connection(s, x - 1, y) & mask)) << 3);
}
static bool bridge(const TCState *s, int x, int y, int mask) {
  int n = neighbors(s, x, y, mask);
  if (n != 1 && n != 2 && n != 4 && n != 8 && n != 5 && n != 10)
    return false;
  int dx[] = {0, 1, 0, -1}, dy[] = {-1, 0, 1, 0};
  for (int i = 0; i < 4; i++)
    if ((n & (1 << i)) && tc_terrain(s, x + dx[i], y + dy[i]) &&
        (neighbors(s, x + dx[i], y + dy[i], mask) & ((i & 1) ? 5 : 10)))
      return false;
  return true;
}
void tc_refresh(TCState *s) {
  // Pebble app stacks are small; shared work buffers live in BSS instead.
  // The simulation runs only on the app event thread, so this is not reentrant.
  static uint8_t power[288];
  static uint8_t pending[288];
  memset(power, 0, sizeof(power));
  memset(pending, 0, sizeof(pending));
  for (int i = 0; i < 128; i++) {
    TCBuilding *b = &s->buildings[i];
    if (b->type == TC_POWERPLANT) {
      int n = b->y * 48 + b->x;
      if (!bit(power, n)) {
        setbit(power, n, 1);
        setbit(pending, n, 1);
      }
    }
  }
  while (true) {
    int byte = 0;
    while (byte < 288 && !pending[byte])
      byte++;
    if (byte == 288)
      break;
    int n = byte * 8;
    while (!bit(pending, n))
      n++;
    setbit(pending, n, 0);
    int x = n % 48, y = n / 48;
    int dx[] = {0, 1, 0, -1}, dy[] = {-1, 0, 1, 0};
    for (int i = 0; i < 4; i++) {
      int nx = x + dx[i], ny = y + dy[i], nn = ny * 48 + nx;
      if (inside(nx, ny) && (tc_connection(s, nx, ny) & 2) && !bit(power, nn)) {
        setbit(power, nn, 1);
        setbit(pending, nn, 1);
      }
    }
  }
  s->residential_population = s->commercial_population =
      s->industrial_population = 0;
  for (int i = 0; i < 128; i++) {
    TCBuilding *b = &s->buildings[i];
    if (!b->type)
      continue;
    b->flags = (b->flags & ~TC_POWERED) |
               (bit(power, b->y * 48 + b->x) ? TC_POWERED : 0);
    if (b->type == 1)
      s->residential_population += b->density;
    if (b->type == 2)
      s->commercial_population += b->density;
    if (b->type == 3)
      s->industrial_population += b->density;
  }
}
void tc_init(TCState *s, int terrain, uint32_t seed) {
  memset(s, 0, sizeof(*s));
  s->version = 1;
  s->rng = seed ? seed : 1;
  s->money = 10000;
  s->year = 1900;
  s->tax_rate = 7;
  s->terrain_index = terrain;
  s->disaster_steps = 9216;
  if (terrain < 3) {
    for (int y = 0; y < 48; y++)
      for (int x = 0; x < 48; x++)
        setbit(s->terrain, y * 48 + x, !tc_terrain_land(terrain, x, y));
  } else {
    for (int n = 0; n < 2304; n++)
      setbit(s->terrain, n, (rng(s) & 255) >= 180);
    for (int k = 0; k < 3; k++) {
      uint8_t next[288] = {0};
      for (int y = 0; y < 48; y++)
        for (int x = 0; x < 48; x++) {
          int land = 0;
          for (int j = -1; j <= 1; j++)
            for (int i = -1; i <= 1; i++)
              if (i || j)
                land += !tc_terrain(s, x + i, y + j);
          setbit(next, y * 48 + x, land < 5);
        }
      memcpy(s->terrain, next, 288);
    }
  }
}
const char *tc_place(TCState *s, int tool, int x, int y) {
  if (!inside(x, y) || tool < 1 || tool > 22 || !tc_info[tool].name ||
      tool == 9)
    return "Invalid location";
  if (tool == 11 && s->year < 1970)
    return "Unlocks in 1970";
  if (tool == 12 && s->year < 2000)
    return "Unlocks in 2000";
  if (s->money < tc_info[tool].cost)
    return "Not enough funds";
  int slot = tc_building_at(s, x, y);
  if (tool == 22) {
    if (slot >= 0)
      destroy(s, &s->buildings[slot], s->buildings[slot].type != TC_RUBBLE);
    else if (tc_connection(s, x, y))
      setcon(s, x, y, 0);
    else
      return "Nothing to demolish";
  } else if (tool >= 20) {
    int mask = tool == 20 ? 1 : 2;
    if (slot >= 0)
      return "Building in the way";
    if (tc_connection(s, x, y) & mask)
      return "Already built";
    if (tc_terrain(s, x, y) && !bridge(s, x, y, mask))
      return "Bridge must be straight";
    setcon(s, x, y, tc_connection(s, x, y) | mask);
  } else {
    int w = tc_info[tool].width, h = tc_info[tool].height;
    if (x + w > 48 || y + h > 48)
      return "Outside city limits";
    int free = -1;
    for (int i = 0; i < 128; i++)
      if (!s->buildings[i].type) {
        free = i;
        break;
      }
    for (int yy = y; yy < y + h; yy++)
      for (int xx = x; xx < x + w; xx++) {
        int b = tc_building_at(s, xx, yy);
        if (tc_terrain(s, xx, yy) || (tc_connection(s, xx, yy) & 1) ||
            (b >= 0 && s->buildings[b].type != TC_RUBBLE))
          return "Site is not clear";
        if (b >= 0 && free < 0)
          free = b;
      }
    if (free < 0)
      return "Building limit reached";
    for (int yy = y; yy < y + h; yy++)
      for (int xx = x; xx < x + w; xx++) {
        int b = tc_building_at(s, xx, yy);
        if (b >= 0)
          destroy(s, &s->buildings[b], false);
      }
    TCBuilding *b = &s->buildings[free];
    *b = (TCBuilding){x, y, tool, 0, 0, 0, w, h};
    for (int yy = y; yy < y + h; yy++)
      for (int xx = x; xx < x + w; xx++)
        setcon(s, xx, yy, tool == TC_PARK ? 0 : 2);
  }
  s->money -= tc_info[tool].cost;
  tc_refresh(s);
  return NULL;
}
void tc_budget(const TCState *s, int *income, int *expenses) {
  /* Correct upstream typo that counted residential twice and omitted industry.
   */
  *income = (s->residential_population + s->commercial_population +
             s->industrial_population) *
            17 * s->tax_rate / 100;
  int e = 0, roads = 0;
  for (int i = 0; i < 128; i++) {
    int t = s->buildings[i].type;
    if (t == 6 || t == 7)
      e += 100;
    if (t == 14)
      e += 50;
  }
  for (int y = 0; y < 48; y++)
    for (int x = 0; x < 48; x++)
      roads += !!(tc_connection(s, x, y) & 1);
  *expenses = e + roads / 10;
}
static bool spread(TCState *s, TCBuilding *b) {
  int dir = rng(s) & 3;
  int x1 = b->x > 1 ? b->x - 2 : b->x, y1 = b->y > 1 ? b->y - 2 : b->y;
  for (int j = 0; j < ((dir & 1) ? b->height : b->width); j++) {
    int x = (dir & 1) ? ((dir & 2) ? x1 : b->x + b->width + 2) : b->x + j;
    int y = (dir & 1) ? b->y + j : ((dir & 2) ? y1 : b->y + b->height + 2);
    int k = tc_building_at(s, x, y);
    if (k >= 0) {
      TCBuilding *n = &s->buildings[k];
      if (!n->fire && n->type != 5 && n->type != 9) {
        n->fire = 1;
        return true;
      }
    }
  }
  return false;
}
static void simulate(TCState *s, TCBuilding *b) {
  if (b->fire) {
    if (b->type == 9) {
      b->fire--;
      if ((rng(s) & 255) > 64)
        spread(s, b);
      return;
    }
    int closest = 255;
    for (int i = 0; i < 128; i++) {
      TCBuilding *o = &s->buildings[i];
      if (o->type == 7 && (o->flags & 1) && dist(b, o) < closest)
        closest = dist(b, o);
    }
    int influence = 64 + closest * 5;
    if (influence <= 255 && (int)(rng(s) & 255) > influence)
      b->fire--;
    else if ((rng(s) & 255) > 64 || !spread(s, b)) {
      if ((rng(s) & 255) < 64) {
        if (b->fire >= 3) {
          destroy(s, b, true);
          b->fire = 3;
        } else
          b->fire++;
      }
    }
    if (!b->fire)
      destroy(s, b, true);
    b->flags &= ~TC_TRAFFIC;
    return;
  }
  if (b->type < 1 || b->type > 3)
    return;
  int delta = 0;
  if (b->flags & 1) {
    int score = (int)(rng(s) & 31) - 15 - ((int)s->tax_rate - 6) * 10;
    int r = s->residential_population, c = s->commercial_population,
        in = s->industrial_population;
    if (b->type == 1) {
      if (r < in)
        score += 10;
      else if (r > in + c)
        score -= 100;
    } else if (b->type == 2) {
      if (c < r || c < in)
        score += 10;
    } else if (in < r || in < c)
      score += 10;
    int police = 24, pollution = 0, reduction = 0;
    if (tc_road_connections(s, b) >= 3) {
      if (!b->density)
        score += 15;
      for (int i = 0; i < 128; i++) {
        TCBuilding *o = &s->buildings[i];
        if (o == b || !o->type || o->fire ||
            (!(o->flags & 1) && o->type != 5 && o->type != 13))
          continue;
        int d = dist(b, o), p = 0;
        if (o->type == 6 && d < police)
          police = d;
        if (o->type == 3)
          p = 8 + o->density - d;
        else if (o->type == 4)
          p = 32 - d;
        else if (o->flags & 2)
          p = 8 - d;
        if (p > 0)
          pollution += p;
        if (d <= 32) {
          if (b->type == 1) {
            if (o->type == 5)
              reduction += 2;
            if (o->type == 13)
              reduction++;
          }
          if (tc_road_connections(s, o) >= 3) {
            if (o->type == 3) {
              if ((o->density >= b->density && b->type == 1) ||
                  (o->density > b->density && b->type == 2))
                score += 4;
            } else if (o->type == 1) {
              if (o->density > b->density && (b->type == 2 || b->type == 3))
                score += 4;
            } else if (o->type == 2) {
              if (o->density >= b->density && b->type == 1)
                score += 4;
            } else if (o->type == 8 && (b->type == 1 || b->type == 2))
              score += 100;
            else if (o->type == 12 && b->type == 2)
              score += 25;
            else if (b->type == 1) {
              if (o->type == 5)
                score += 5;
              if (o->type == 11)
                score += 15;
              if (o->type == 13)
                score += 2;
              if (o->type == 14)
                score += 8;
            }
          }
        }
      }
    }
    if (b->type == 1) {
      pollution -= reduction;
      if (pollution < 0)
        pollution = 0;
      if (pollution > 50)
        pollution = 50;
      score -= pollution * 2;
    }
    int crime = b->density * (police - 16);
    if (crime < 0)
      crime = 0;
    if (crime > 50)
      crime = 50;
    score -= crime;
    if (b->density < 15 && score >= 20)
      delta = 1;
    else if (b->density && score <= -30)
      delta = -1;
    if (b->density > 12)
      b->flags |= TC_TRAFFIC;
    else
      b->flags &= ~TC_TRAFFIC;
  } else {
    b->flags &= ~TC_TRAFFIC;
    if (b->density)
      delta = -1;
  }
  b->density += delta;
  if (b->type == 1)
    s->residential_population += delta;
  if (b->type == 2)
    s->commercial_population += delta;
  if (b->type == 3)
    s->industrial_population += delta;
}
void tc_start_fire(TCState *s) {
  for (int i = 0; i < 128; i++) {
    unsigned index = rng(s) & 255;
    if (index >= TC_MAX_BUILDINGS)
      continue;
    TCBuilding *b = &s->buildings[index];
    if (b->type && !b->fire && b->type != 5 && b->type != 9) {
      b->fire = 1;
      s->event = 1;
      return;
    }
  }
}
static void disaster_tick(TCState *s) {
  if (!s->disaster_steps || !--s->disaster_steps) {
    tc_start_fire(s);
    s->disaster_steps = 3072 + (rng(s) & 65535) % 6145;
  }
}
void tc_month(TCState *s) {
  s->event = 0;
  tc_refresh(s);
  for (int i = 0; i < 128; i++) {
    if (s->buildings[i].type)
      simulate(s, &s->buildings[i]);
    disaster_tick(s);
  }
  tc_refresh(s);
  disaster_tick(s);
  disaster_tick(s);
  if (++s->month >= 12) {
    s->month = 0;
    s->year++;
    int in, out;
    tc_budget(s, &in, &out);
    s->money += in - out;
    if (s->year == 1950) {
      s->money += 1000;
      s->event = 2;
    }
    if (s->year == 1970) {
      s->money += 1500;
      s->event = 2;
    }
    if (s->year == 2000) {
      s->money += 2000;
      s->event = 2;
    }
  }
  disaster_tick(s);
}
bool tc_valid(const TCState *s) {
  if (s->version != 1 || s->year < 1900 || s->month > 11 || s->tax_rate > 30 ||
      s->terrain_index > 3 || !s->rng)
    return false;
  for (int i = 0; i < 128; i++) {
    const TCBuilding *b = &s->buildings[i];
    if (!b->type)
      continue;
    if (b->type > 14 || b->type == 10 || !b->width || b->width > 3 ||
        !b->height || b->height > 3 || b->x + b->width > 48 ||
        b->y + b->height > 48 || b->density > 15 || b->fire > 3)
      return false;
    if (b->type != TC_RUBBLE && (b->width != tc_info[b->type].width ||
                                 b->height != tc_info[b->type].height))
      return false;
    for (int j = 0; j < i; j++) {
      const TCBuilding *a = &s->buildings[j];
      if (a->type && b->x < a->x + a->width && a->x < b->x + b->width &&
          b->y < a->y + a->height && a->y < b->y + b->height)
        return false;
    }
  }
  return true;
}
