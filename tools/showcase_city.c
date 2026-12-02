/* A reproducible town for emulator screenshot previews.
 * Uses the real simulation and the normal $10,000 starting budget.
 * GPL-3.0-only; see LICENSE. */
#include "../src/c/sim.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static TCState city;
static void building(int type, int x, int y) {
  const char *error = tc_place(&city, type, x, y);
  if (error) {
    fprintf(stderr, "Building %d at %d,%d: %s\n", type, x, y, error);
    exit(1);
  }
}
static void street(int x, int y) {
  if (!tc_terrain(&city, x, y) && tc_building_at(&city, x, y) < 0 &&
      city.money > 400)
    tc_place(&city, TC_TOOL_ROAD, x, y);
}
static void wire(int x, int y) {
  if (!tc_terrain(&city, x, y) && tc_building_at(&city, x, y) < 0 &&
      city.money > 0 && !(tc_connection(&city, x, y) & TC_POWER_MASK))
    tc_place(&city, TC_TOOL_POWER, x, y);
}
static void clear_building(int x, int y) {
  const char *error = tc_place(&city, TC_TOOL_BULLDOZE, x, y);
  if (error) {
    fprintf(stderr, "Demolition failed: %s\n", error);
    exit(1);
  }
  error = tc_place(&city, TC_TOOL_BULLDOZE, x, y);
  if (error) {
    fprintf(stderr, "Clearing rubble failed: %s\n", error);
    exit(1);
  }
}
int main(int argc, char **argv) {
  tc_init(&city, 0, 20261202);
  city.tax_rate = 6;
  building(TC_POWERPLANT, 0, 24);
  building(TC_STADIUM, 16, 18);
  building(TC_POLICE, 13, 31);
  building(TC_PARK, 16, 31);
  building(TC_PARK, 25, 34);
  const int zones[][3] = {{TC_RESIDENTIAL, 16, 22}, {TC_COMMERCIAL, 19, 22},
                          {TC_RESIDENTIAL, 22, 22}, {TC_RESIDENTIAL, 16, 25},
                          {TC_COMMERCIAL, 19, 25},  {TC_RESIDENTIAL, 22, 25},
                          {TC_COMMERCIAL, 25, 25},  {TC_COMMERCIAL, 16, 28},
                          {TC_RESIDENTIAL, 19, 28}, {TC_COMMERCIAL, 22, 28},
                          {TC_RESIDENTIAL, 25, 28}, {TC_RESIDENTIAL, 19, 31},
                          {TC_COMMERCIAL, 22, 31},  {TC_RESIDENTIAL, 25, 31},
                          {TC_RESIDENTIAL, 19, 34}, {TC_COMMERCIAL, 22, 34},
                          {TC_INDUSTRIAL, 4, 27},   {TC_INDUSTRIAL, 7, 27},
                          {TC_INDUSTRIAL, 4, 30},   {TC_INDUSTRIAL, 7, 30}};
  for (unsigned i = 0; i < sizeof(zones) / sizeof(zones[0]); i++)
    building(zones[i][0], zones[i][1], zones[i][2]);
  // Streets around the stadium and first blocks; leave a reserve for power.
  for (int x = 15; x <= 27; x++)
    for (int y = 21; y <= 36; y += 3)
      street(x, y);
  for (int x = 15; x <= 27; x += 3)
    for (int y = 21; y <= 35; y++)
      street(x, y);
  for (int y = 18; y <= 21; y++) {
    street(15, y);
    street(19, y);
  }
  for (int x = 15; x <= 19; x++)
    street(x, 17);
  for (int x = 12; x <= 15; x++)
    street(x, 30);
  for (int y = 30; y <= 33; y++)
    street(12, y);
  for (int y = 26; y <= 32; y += 3)
    for (int x = 3; x <= 9; x++)
      street(x, y);
  for (int y = 26; y <= 32; y++)
    for (int x = 3; x <= 9; x += 3)
      street(x, y);
  // Normal power lines join the districts. Buildings conduct power themselves.
  for (int x = 3; x <= 25; x++)
    wire(x, 24);
  for (int y = 21; y <= 35; y++)
    for (int x = 16; x <= 25; x += 3)
      wire(x, y);
  for (int y = 23; y <= 35; y += 3)
    for (int x = 12; x <= 27; x++)
      wire(x, y);
  for (int y = 24; y <= 31; y++)
    wire(3, y);
  for (int x = 3; x <= 9; x++) {
    wire(x, 27);
    wire(x, 30);
  }
  wire(16, 21);
  // Let zones develop naturally, stopping before the first scheduled disaster.
  for (int month = 0; month < 60; month++)
    tc_month(&city);
  if (argc > 1 &&
      (strcmp(argv[1], "neighborhood") == 0 || strcmp(argv[1], "mixed") == 0)) {
    // A small waterfront neighborhood: developed shops/houses beside new R
    // lots. Rezone through the same bulldoze/build operations available to the
    // player.
    const int clear[][2] = {{19, 22}, {22, 22}, {25, 25}, {19, 31},
                            {22, 31}, {19, 28}, {22, 28}, {25, 28}};
    for (unsigned i = 0; i < sizeof(clear) / sizeof(clear[0]); i++)
      clear_building(clear[i][0], clear[i][1]);
    building(TC_RESIDENTIAL, 19, 28);
    building(strcmp(argv[1], "mixed") == 0 ? TC_COMMERCIAL : TC_RESIDENTIAL, 22,
             28);
    building(strcmp(argv[1], "mixed") == 0 ? TC_INDUSTRIAL : TC_RESIDENTIAL, 25,
             28);
    building(TC_PARK, 22, 31);
  }
  tc_refresh(&city);
  if (!tc_valid(&city)) {
    fprintf(stderr, "Invalid showcase town\n");
    return 1;
  }
  int buildings = 0, population = 0;
  for (int i = 0; i < TC_MAX_BUILDINGS; i++)
    if (city.buildings[i].type) {
      buildings++;
      population += city.buildings[i].density;
    }
  fprintf(stderr, "Showcase: %d buildings, population %d, $%ld, year %d\n",
          buildings, population * 17, (long)city.money, city.year);
  puts("#pragma once\nstatic const unsigned char showcase_city[] = {");
  const unsigned char *bytes = (const unsigned char *)&city;
  for (size_t i = 0; i < sizeof(city); i++)
    printf("%u,%s", bytes[i], i % 24 == 23 ? "\n" : "");
  puts("};");
  return 0;
}
