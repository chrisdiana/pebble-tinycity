#include "../src/c/sim.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static TCState s;
static void blank(void) {
  tc_init(&s, 0, 12345);
  memset(s.terrain, 0, sizeof(s.terrain));
}
int main(void) {
  assert(sizeof(TCState) < 2560);
  for (int terrain = 0; terrain < 4; terrain++) {
    tc_init(&s, terrain, 12345);
    assert(tc_valid(&s));
    int water = 0;
    for (int y = 0; y < 48; y++)
      for (int x = 0; x < 48; x++)
        water += tc_terrain(&s, x, y);
    assert(water > 0 && water < 2304);
  }
  blank();
  assert(!tc_place(&s, TC_RESIDENTIAL, 2, 2));
  assert(s.money == 9900);
  assert(tc_building_at(&s, 3, 3) == 0);
  assert(tc_place(&s, TC_COMMERCIAL, 3, 3));
  assert(s.money == 9900);
  assert(tc_place(&s, TC_POWERPLANT, 47, 47));
  assert(tc_place(&s, TC_THEME_PARK, 5, 5));
  assert(!tc_place(&s, TC_TOOL_BULLDOZE, 2, 2));
  assert(s.buildings[0].type == TC_RUBBLE);
  assert(!tc_place(&s, TC_TOOL_BULLDOZE, 3, 3));
  assert(tc_building_at(&s, 2, 2) == -1);
  assert(tc_building_at(&s, 3, 3) == -1);
  // Powered adjacency and a wire route energize zones; removing a wire
  // disconnects.
  blank();
  assert(!tc_place(&s, TC_POWERPLANT, 0, 0));
  assert(!tc_place(&s, TC_RESIDENTIAL, 8, 0));
  for (int x = 3; x < 8; x++)
    assert(!tc_place(&s, TC_TOOL_POWER, x, 0));
  assert(s.buildings[1].flags & TC_POWERED);
  assert(!tc_place(&s, TC_TOOL_BULLDOZE, 5, 0));
  assert(!(s.buildings[1].flags & TC_POWERED));
  s.buildings[1].density = 4;
  tc_month(&s);
  assert(s.buildings[1].density == 3);
  // Annual budget includes all three populations and maintenance exactly once.
  blank();
  s.residential_population = 10;
  s.commercial_population = 20;
  s.industrial_population = 30;
  s.tax_rate = 10;
  int income, expenses;
  tc_budget(&s, &income, &expenses);
  assert(income == 102 && expenses == 0);
  assert(!tc_place(&s, TC_POLICE, 5, 5));
  assert(!tc_place(&s, TC_FIRE, 8, 5));
  assert(!tc_place(&s, TC_SCHOOL, 11, 5));
  for (int x = 0; x < 10; x++)
    assert(!tc_place(&s, TC_TOOL_ROAD, x, 20));
  tc_budget(&s, &income, &expenses);
  assert(expenses == 251);
  s.month = 11;
  s.year = 1949;
  int money = s.money;
  tc_month(&s);
  assert(s.year == 1950 && s.month == 0 && s.event == 2);
  assert(s.money == money - 251 + 1000);
  // Rebuilding over rubble clears the full old footprint and preserves
  // accounting.
  blank();
  assert(!tc_place(&s, TC_POWERPLANT, 5, 5));
  assert(!tc_place(&s, TC_TOOL_BULLDOZE, 6, 6));
  assert(!tc_place(&s, TC_TREES, 6, 6));
  assert(tc_building_at(&s, 5, 5) == -1);
  assert(tc_building_at(&s, 6, 6) >= 0);
  // Deterministic simulation and serialization use no external random state.
  blank();
  assert(!tc_place(&s, TC_POWERPLANT, 0, 0));
  TCState copy = s;
  for (int i = 0; i < 100; i++) {
    tc_month(&s);
    tc_month(&copy);
  }
  assert(!memcmp(&s, &copy, sizeof(s)));
  assert(tc_valid(&s));
  blank();
  assert(!tc_place(&s, TC_POWERPLANT, 0, 0));
  for (int i = 0; i < 20 && !s.buildings[0].fire; i++)
    tc_start_fire(&s);
  assert(s.buildings[0].fire == 1);
  for (int i = 0; i < 200; i++)
    tc_month(&s);
  assert(tc_valid(&s));
  // Packed connections preserve neighboring entries, including boundary tiles.
  blank();
  for (int x = 0; x < 48; x++) {
    assert(!tc_place(&s, TC_TOOL_ROAD, x, 47));
    assert(!tc_place(&s, TC_TOOL_POWER, x, 47));
  }
  for (int x = 0; x < 48; x++)
    assert(tc_connection(&s, x, 47) == 3);
  // Exact upstream disaster step count: 128 buildings + power + population +
  // month.
  blank();
  tc_month(&s);
  assert(s.disaster_steps == 9216 - 131);
  // Powered road access and stadium influence guarantee growth; no road access
  // does not receive the base bonus or the local influence.
  blank();
  assert(!tc_place(&s, TC_POWERPLANT, 0, 0));
  assert(!tc_place(&s, TC_STADIUM, 20, 20));
  assert(!tc_place(&s, TC_RESIDENTIAL, 20, 24));
  for (int y = 3; y <= 20; y++)
    assert(!tc_place(&s, TC_TOOL_POWER, 0, y));
  for (int x = 1; x < 20; x++)
    assert(!tc_place(&s, TC_TOOL_POWER, x, 20));
  assert(!tc_place(&s, TC_TOOL_POWER, 20, 23));
  assert(s.buildings[2].flags & TC_POWERED);
  tc_month(&s);
  assert(s.buildings[2].density == 0);
  assert(!tc_place(&s, TC_TOOL_ROAD, 20, 26));
  assert(!tc_place(&s, TC_TOOL_ROAD, 21, 26));
  assert(!tc_place(&s, TC_TOOL_ROAD, 19, 25));
  assert(!tc_place(&s, TC_TOOL_ROAD, 21, 23));
  assert(!tc_place(&s, TC_TOOL_ROAD, 22, 23));
  assert(!tc_place(&s, TC_TOOL_ROAD, 23, 22));
  assert(tc_road_connections(&s, &s.buildings[2]) >= 3);
  tc_month(&s);
  assert(s.buildings[2].density == 1);
  TCState invalid = s;
  invalid.buildings[2].width = 48;
  assert(!tc_valid(&invalid));
  invalid = s;
  invalid.buildings[2].x = 20;
  invalid.buildings[2].y = 20;
  assert(!tc_valid(&invalid));
  invalid = s;
  invalid.tax_rate = 30;
  assert(tc_valid(&invalid));
  invalid.tax_rate = 31;
  assert(!tc_valid(&invalid));
  puts("TinyCity simulation tests passed");
  return 0;
}
