/* TinyCity Pebble port, modified 2026-12-01. GPL-3.0; see LICENSE.
 * Adapted from chrisdiana/TinyCity, src/sim.py. */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#define TC_MAP_SIZE 48
#define TC_MAX_BUILDINGS 128
#define TC_ROAD_MASK 1
#define TC_POWER_MASK 2
#define TC_POWERED 1
#define TC_TRAFFIC 2
enum {
  TC_NONE,
  TC_RESIDENTIAL,
  TC_COMMERCIAL,
  TC_INDUSTRIAL,
  TC_POWERPLANT,
  TC_PARK,
  TC_POLICE,
  TC_FIRE,
  TC_STADIUM,
  TC_RUBBLE,
  TC_UNUSED,
  TC_THEME_PARK,
  TC_SKYSCRAPER,
  TC_TREES,
  TC_SCHOOL,
  TC_TOOL_ROAD = 20,
  TC_TOOL_POWER = 21,
  TC_TOOL_BULLDOZE = 22
};
typedef struct {
  uint8_t x, y, type, density, fire, flags, width, height;
} TCBuilding;
typedef struct {
  const char *name;
  int cost;
  uint8_t width, height;
} TCInfo;
typedef struct {
  uint32_t version, rng;
  int32_t money;
  uint16_t year;
  uint8_t month, tax_rate, terrain_index;
  uint16_t residential_population, commercial_population, industrial_population;
  uint16_t disaster_steps;
  uint8_t event; /* 0 none, 1 fire, 2 milestone */
  uint8_t terrain[288], connections[576];
  TCBuilding buildings[TC_MAX_BUILDINGS];
} TCState;
extern const TCInfo tc_info[23];
void tc_init(TCState *s, int terrain, uint32_t seed);
void tc_refresh(TCState *s);
void tc_month(TCState *s);
const char *tc_place(TCState *s, int tool, int x, int y);
int tc_terrain(const TCState *s, int x,
               int y); /* 0 land, 1 water (also outside map) */
int tc_connection(const TCState *s, int x, int y);
int tc_building_at(const TCState *s, int x, int y); /* index, or -1 */
int tc_road_connections(const TCState *s, const TCBuilding *b);
void tc_budget(const TCState *s, int *income, int *expenses);
bool tc_valid(const TCState *s);
void tc_start_fire(TCState *s);
