/* TinyCity Pebble port, 2026-12-01. Based on Chris Diana's TinyCity.
 * GPL-3.0-only. See LICENSE and UPSTREAM.md. */
#include "assets.h"
#include "sim.h"
#include "city_store.h"
#include "title_logo.h"
#include "touch_input.h"
#include <pebble.h>

static Window *s_window, *s_menu_window;
static Layer *s_layer;
static MenuLayer *s_menu;
static AppTimer *s_timer;
static TCState s_city;
static bool s_started, s_paused, s_vertical;
static int s_x = 7, s_y = 7, s_scale = 2, s_tool = 20, s_page;
static int s_last_menu = 2;
static uint16_t s_menu_rows[9];
static bool s_touch_enabled = true;
static bool s_background, s_handoff, s_worker_ack;
static AppTimer *s_handoff_timer;
static int s_handoff_polls;
static bool background_launch(void) {
  AppWorkerResult result = app_worker_launch();
  if (result != APP_WORKER_RESULT_SUCCESS &&
      result != APP_WORKER_RESULT_ALREADY_RUNNING &&
      result != APP_WORKER_RESULT_ASKING_CONFIRMATION)
    APP_LOG(APP_LOG_LEVEL_ERROR, "Background launch failed: %d", result);
  return result == APP_WORKER_RESULT_SUCCESS ||
         result == APP_WORKER_RESULT_ALREADY_RUNNING ||
         result == APP_WORKER_RESULT_ASKING_CONFIRMATION;
}

#if defined(PBL_TOUCH)
static bool s_touch_subscribed, s_main_visible;
static TCTouchGesture s_touch;
#endif
#define PERSIST_TOUCH_ENABLED 10
static void apply_touch_settings(void);
static bool touch_available(void) {
#if defined(PBL_TOUCH)
  return s_touch_enabled && touch_service_is_enabled();
#else
  return false;
#endif
}
static char s_notice[64];
static uint8_t s_notice_ticks;
static GRect s_clip;
static void help_draw(Layer *l, GContext *ctx);
static const char *MONTHS[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                               "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
static const int TOOLS[] = {20, 21, 22, 1, 2, 3, 4, 5, 13, 6, 7, 14, 8, 11, 12};
static const char *TOOL_NAMES[] = {
    "Road",         "Power line",  "Bulldozer", "Residential", "Commercial",
    "Industrial",   "Power plant", "Park",      "Trees",       "Police",
    "Fire station", "School",      "Stadium",   "Theme park",  "Skyscraper"};
static int clamp(int n, int lo, int hi) {
  return n < lo ? lo : n > hi ? hi : n;
}
static void dirty(void) {
  if (s_layer)
    layer_mark_dirty(s_layer);
}
static void notice(const char *text) {
  snprintf(s_notice, sizeof(s_notice), "%s", text);
  s_notice_ticks = 3;
  dirty();
}
static int tool_index(void) {
  for (int i = 0; i < 15; i++)
    if (TOOLS[i] == s_tool)
      return i;
  return 0;
}
static void fill(GContext *ctx, GColor c, int x, int y, int w, int h) {
  graphics_context_set_fill_color(ctx, c);
  graphics_fill_rect(ctx, GRect(x, y, w, h), 0, GCornerNone);
}
static void text(GContext *ctx, const char *str, int x, int y, int w, int h,
                 const char *font, GColor color, GTextAlignment align) {
  graphics_context_set_text_color(ctx, color);
  graphics_draw_text(ctx, str, fonts_get_system_font(font), GRect(x, y, w, h),
                     GTextOverflowModeWordWrap, align, NULL);
}
static void sprite_rect(GContext *ctx, GColor color, int x, int y, int w,
                        int h) {
  int left = x > s_clip.origin.x ? x : s_clip.origin.x,
      top = y > s_clip.origin.y ? y : s_clip.origin.y;
  int right = x + w < s_clip.origin.x + s_clip.size.w
                  ? x + w
                  : s_clip.origin.x + s_clip.size.w;
  int bottom = y + h < s_clip.origin.y + s_clip.size.h
                   ? y + h
                   : s_clip.origin.y + s_clip.size.h;
  if (right > left && bottom > top)
    fill(ctx, color, left, top, right - left, bottom - top);
}
static void sprite(GContext *ctx, const TcSprite *sp, int x, int y, int scale,
                   GColor paper, GColor ink) {
  if (!sp)
    return;
  sprite_rect(ctx, paper, x, y, sp->width * scale, sp->height * scale);
  graphics_context_set_fill_color(ctx, ink);
  for (int py = 0; py < sp->height; py++)
    for (int px = 0; px < sp->width; px++)
      if (!tc_sprite_pixel(sp, px, py))
        sprite_rect(ctx, ink, x + px * scale, y + py * scale, scale, scale);
}
static bool save_city(void) {
  return s_started && !s_handoff &&
         tc_store_save(&s_city, s_x | (s_y << 8) | (s_scale << 16), s_paused);
}
static bool load_city(void) {
  int pos;
  if (s_handoff || !tc_store_load(&s_city, &pos, &s_paused))
    return false;
  tc_refresh(&s_city);
  s_x = clamp(pos & 255, 0, 47);
  s_y = clamp((pos >> 8) & 255, 0, 47);
  s_scale = ((pos >> 16) & 255) == 1 ? 1 : 2;
  s_started = true;
  APP_LOG(APP_LOG_LEVEL_INFO, "Loaded city: %d/%d", s_city.month + 1, s_city.year);
  return true;
}
static GColor building_paper(int type) {
  switch (type) {
  case 1:
    return GColorMintGreen;
  case 2:
    return GColorCeleste;
  case 3:
    return GColorPastelYellow;
  case 4:
    return GColorLightGray;
  case 5:
  case 13:
    return GColorMayGreen;
  case 7:
    return GColorMelon;
  default:
    return GColorWhite;
  }
}
static TcAsset road_sprite(int mask, bool water) {
  if (water)
    return (mask & 5) ? TC_ASSET_ROAD_BRIDGE_VERTICAL
                      : TC_ASSET_ROAD_BRIDGE_HORIZONTAL;
  switch (mask) {
  case 15:
    return TC_ASSET_ROAD_CROSS;
  case 7:
    return TC_ASSET_ROAD_CROSS_W_VERTICAL;
  case 11:
    return TC_ASSET_ROAD_CROSS_S_HORIZONTAL;
  case 13:
    return TC_ASSET_ROAD_CROSS_E_VERTICAL;
  case 14:
    return TC_ASSET_ROAD_CROSS_N_HORIZONTAL;
  case 3:
    return TC_ASSET_ROAD_N_E;
  case 6:
    return TC_ASSET_ROAD_S_E;
  case 12:
    return TC_ASSET_ROAD_S_W;
  case 9:
    return TC_ASSET_ROAD_N_W;
  default:
    return (mask & 5)    ? TC_ASSET_ROAD_VERTICAL
           : (mask & 10) ? TC_ASSET_ROAD_HORIZONTAL
                         : TC_ASSET_ROAD_CROSS;
  }
}
static void draw_building(GContext *ctx, const TCBuilding *a, int px, int py,
                          int tile) {
  GColor paper = building_paper(a->type);
  if (a->type == TC_RUBBLE) {
    for (int y = 0; y < a->height; y++)
      for (int x = 0; x < a->width; x++)
        sprite(ctx, tc_asset(TC_ASSET_RUBBLE), px + x * tile, py + y * tile,
               s_scale, GColorLightGray, GColorBlack);
  } else if (a->type >= TC_RESIDENTIAL && a->type <= TC_INDUSTRIAL &&
             a->density < 14) {
    static const uint8_t thresholds[] = {1, 13, 5,  11, 7,  14, 3,  4,
                                         1, 6,  12, 2,  10, 9,  11, 8};
    sprite(ctx, tc_building_sprite(a->type, true), px, py, s_scale, paper,
           GColorBlack);
    for (int y = 0; y < 2; y++)
      for (int x = 0; x < 2; x++) {
        int proc = ((a->y * 359) ^ (a->x * 431)) & 255;
        int t = thresholds[(y * 2 + x + proc) & 15];
        if (a->density >= t) {
          int variant = (((a->y + y) * 359) ^ ((a->x + x) * 431)) & 7;
          sprite(ctx, tc_small_building_sprite(variant), px + x * tile,
                 py + y * tile, s_scale, paper, GColorBlack);
        }
      }
  } else
    sprite(ctx, tc_building_sprite(a->type, false), px, py, s_scale, paper,
           GColorBlack);
  if (a->fire) {
    for (int y = 0; y < a->height; y++)
      for (int x = 0; x < a->width; x++)
        sprite(ctx,
               tc_asset(((x + y + s_city.month) & 1) ? TC_ASSET_FIRE_1
                                                     : TC_ASSET_FIRE_2),
               px + x * tile, py + y * tile, s_scale, GColorOrange, GColorRed);
  } else if (!(a->flags & TC_POWERED) && a->type != TC_PARK &&
             a->type != TC_TREES && a->type != TC_RUBBLE) {
    sprite_rect(ctx, GColorRed, px + 2, py + 2, 3, 3);
  }
}
static void draw_game(Layer *layer, GContext *ctx) {
  GRect b = layer_get_bounds(layer);
  int w = b.size.w, h = b.size.h;
  char buf[100];
  s_clip = b;
  fill(ctx, GColorBlack, 0, 0, w, h);
  if (!s_started) {
    sprite(ctx, &title_logo, (w - title_logo.width * 2) / 2, 16, 2, GColorWhite,
           GColorBlack);
    text(ctx, "TinyCity", 4, 94, w - 8, 32, FONT_KEY_GOTHIC_28_BOLD,
         GColorWhite, GTextAlignmentCenter);
    text(ctx, "A city on your watch", 4, 128, w - 8, 24, FONT_KEY_GOTHIC_18,
         GColorWhite, GTextAlignmentCenter);
    text(ctx, s_handoff ? "Restoring city..." : touch_available() ? "Tap / SELECT to start" : "SELECT to start",
         4, 160, w - 8, 30,
         touch_available() ? FONT_KEY_GOTHIC_18_BOLD : FONT_KEY_GOTHIC_24_BOLD,
         GColorMintGreen, GTextAlignmentCenter);
    text(ctx, "Pebble Port", 4, h - 32, w - 8, 24, FONT_KEY_GOTHIC_14,
         GColorLightGray, GTextAlignmentCenter);
    return;
  }
  snprintf(buf, sizeof(buf), "$%ld", (long)s_city.money);
  text(ctx, buf, 5, 0, 110, 24, FONT_KEY_GOTHIC_18_BOLD, GColorWhite,
       GTextAlignmentLeft);
  snprintf(buf, sizeof(buf), "%s %d", MONTHS[s_city.month % 12], s_city.year);
  text(ctx, buf, w - 92, 0, 87, 24, FONT_KEY_GOTHIC_18, GColorWhite,
       GTextAlignmentRight);
  TCViewport view = tc_viewport(w, h, s_scale, s_x, s_y);
  int tile = view.tile, cols = view.cols, rows = view.rows, ox = view.left,
      oy = view.top;
  int sx = view.map_x, sy = view.map_y;
  // Clip sprites to the viewport so edge buildings do not cover the HUD.
  s_clip = GRect(ox, oy, cols * tile, rows * tile);
  for (int y = 0; y < rows; y++)
    for (int x = 0; x < cols; x++) {
      int mx = sx + x, my = sy + y, px = ox + x * tile, py = oy + y * tile;
      bool water = tc_terrain(&s_city, mx, my);
      sprite(ctx, tc_asset(water ? TC_ASSET_WATER : TC_ASSET_LAND), px, py,
             s_scale, water ? GColorCobaltBlue : GColorDarkGreen,
             water ? GColorPictonBlue : GColorMayGreen);
      int con = tc_connection(&s_city, mx, my);
      if (con & 1) {
        int mask = (!!(tc_connection(&s_city, mx, my - 1) & 1)) |
                   ((!!(tc_connection(&s_city, mx + 1, my) & 1)) << 1) |
                   ((!!(tc_connection(&s_city, mx, my + 1) & 1)) << 2) |
                   ((!!(tc_connection(&s_city, mx - 1, my) & 1)) << 3);
        TcAsset a = road_sprite(mask, water);
        sprite(ctx, tc_asset(a), px, py, s_scale, GColorLightGray, GColorBlack);
      }
      if (con & 2) {
        int cx = px + 3 * s_scale, cy = py + 3 * s_scale;
        if (tc_connection(&s_city, mx, my - 1) & 2)
          fill(ctx, GColorPastelYellow, cx, py, s_scale, 4 * s_scale);
        if (tc_connection(&s_city, mx + 1, my) & 2)
          fill(ctx, GColorPastelYellow, cx, cy, 5 * s_scale, s_scale);
        if (tc_connection(&s_city, mx, my + 1) & 2)
          fill(ctx, GColorPastelYellow, cx, cy, s_scale, 5 * s_scale);
        if (tc_connection(&s_city, mx - 1, my) & 2)
          fill(ctx, GColorPastelYellow, px, cy, 4 * s_scale, s_scale);
        fill(ctx, GColorPastelYellow, cx, cy, s_scale, s_scale);
      }
    }
  for (int i = 0; i < TC_MAX_BUILDINGS; i++) {
    const TCBuilding *a = &s_city.buildings[i];
    if (!a->type)
      continue;
    int px = ox + (a->x - sx) * tile, py = oy + (a->y - sy) * tile;
    if (px + 3 * tile <= ox || py + 3 * tile <= oy || px >= ox + cols * tile ||
        py >= oy + rows * tile)
      continue;
    draw_building(ctx, a, px, py, tile);
  }
  int cw = s_tool < 15 ? tc_info[s_tool].width : 1,
      ch = s_tool < 15 ? tc_info[s_tool].height : 1;
  graphics_context_set_stroke_color(ctx, GColorBlack);
  graphics_context_set_stroke_width(ctx, 3);
  graphics_draw_rect(ctx, GRect(ox + (s_x - sx) * tile, oy + (s_y - sy) * tile,
                                cw * tile, ch * tile));
  graphics_context_set_stroke_color(ctx, GColorYellow);
  graphics_context_set_stroke_width(ctx, 1);
  graphics_draw_rect(ctx, GRect(ox + (s_x - sx) * tile, oy + (s_y - sy) * tile,
                                cw * tile, ch * tile));
  s_clip = b;
  int foot = oy + rows * tile + 2;
  fill(ctx, GColorBlack, 0, foot, w, h - foot);
  snprintf(buf, sizeof(buf), "%s  %s", s_vertical ? "Y ^v" : "X <>",
           TOOL_NAMES[tool_index()]);
  text(ctx, buf, 4, foot, w - 8, 23, FONT_KEY_GOTHIC_18_BOLD, GColorWhite,
       GTextAlignmentLeft);
  snprintf(buf, sizeof(buf), "%s",
           s_notice_ticks      ? s_notice
           : s_paused          ? "Paused | BACK: menu"
           : touch_available() ? "Tap: select/build | Drag: pan"
                               : "Hold SELECT: turn | BACK: menu");
  text(ctx, buf, 4, foot + 23, w - 8, 20, FONT_KEY_GOTHIC_14, GColorLightGray,
       GTextAlignmentLeft);
}
static void open_menu(int page);
static uint16_t menu_rows(MenuLayer *l, uint16_t section, void *context);
static void remember_selection(void) {
  if (s_menu)
    s_menu_rows[s_page] = menu_layer_get_selected_index(s_menu).row;
}
static void update_menu(void) {
  if (!s_menu)
    return;
  menu_layer_reload_data(s_menu);
  int rows = menu_rows(s_menu, 0, NULL);
  s_menu_rows[s_page] = clamp(s_menu_rows[s_page], 0, rows - 1);
  menu_layer_set_selected_index(s_menu, MenuIndex(0, s_menu_rows[s_page]),
                                MenuRowAlignCenter, false);
}
static void set_menu_page(int page) {
  remember_selection();
  s_page = page;
  update_menu();
}
static uint16_t menu_rows(MenuLayer *l, uint16_t section, void *context) {
  switch (s_page) {
  case 0:
    return 5;
  case 1:
    return 4;
  case 2:
    return 11;
  case 3:
    return 13 + (s_city.year >= 1970) + (s_city.year >= 2000);
  case 4:
    return 5;
  case 5:
  case 7:
    return 1;
  case 6:
    return 2;
  case 8:
    return 2;
  }
  return 0;
}
static void menu_draw(GContext *ctx, const Layer *cell, MenuIndex *index,
                      void *context) {
  char title[64] = "", sub[70] = "";
  int r = index->row;
  if (s_page == 5 || s_page == 7) {
    help_draw((Layer *)cell, ctx);
    return;
  }
  if (s_page == 0) {
    const char *names[] = {"New city", "Load city", "How to play", "About",
                           "Settings"};
    snprintf(title, sizeof(title), "%s", names[r]);
    if (r == 1)
      snprintf(sub, sizeof(sub), "%s",
               (persist_exists(1) || persist_exists(20)) ? "Continue saved city" : "No saved city");
  }
  if (s_page == 1) {
    const char *names[] = {"River", "Island", "Lake", "Random"};
    snprintf(title, sizeof(title), "%s", names[r]);
    snprintf(sub, sizeof(sub), "48 x 48 terrain");
  }
  if (s_page == 2) {
    const char *names[] = {"Back to city",  "Build / tools", "Budget / tax",
                           "Pause",         "Next month",    "Zoom",
                           "Save city",     "New city",      "How to play",
                           "Save and quit", "Settings"};
    snprintf(title, sizeof(title), "%s", names[r]);
    if (r == 3)
      snprintf(title, sizeof(title), "%s", s_paused ? "Resume" : "Pause");
    if (r == 5)
      snprintf(sub, sizeof(sub), "%s",
               s_scale == 2 ? "2x pixels (switch to 1x)"
                            : "1x pixels (switch to 2x)");
  }
  if (s_page == 3) {
    snprintf(title, sizeof(title), "%s", TOOL_NAMES[r]);
    int t = TOOLS[r], cost = t < 15    ? tc_info[t].cost
                             : t == 20 ? 10
                             : t == 21 ? 5
                                       : 1;
    snprintf(sub, sizeof(sub), "$%d", cost);
  }
  if (s_page == 8) {
    if (r == 0) {
      snprintf(title, sizeof(title), "Touch: %s", s_touch_enabled ? "On" : "Off");
      snprintf(sub, sizeof(sub), "SELECT: toggle");
    } else {
      snprintf(title, sizeof(title), "Background city: %s", s_background ? "On" : "Off");
      snprintf(sub, sizeof(sub), "1 month/min; uses battery");
    }
  }
  if (s_page == 4) {
    int income, expenses;
    tc_budget(&s_city, &income, &expenses);
    switch (r) {
    case 0:
      snprintf(title, sizeof(title), "Tax rate: %d%%", s_city.tax_rate);
      snprintf(sub, sizeof(sub), "SELECT: increase (0-30%%)");
      break;
    case 1:
      snprintf(title, sizeof(title), "Lower tax");
      snprintf(sub, sizeof(sub), "SELECT: decrease");
      break;
    case 2:
      snprintf(title, sizeof(title), "Income $%ld", (long)income);
      snprintf(sub, sizeof(sub), "Collected each January");
      break;
    case 3:
      snprintf(title, sizeof(title), "Costs $%ld", (long)expenses);
      snprintf(sub, sizeof(sub), "Roads, police, fire, schools");
      break;
    case 4:
      snprintf(title, sizeof(title), "Population");
      snprintf(sub, sizeof(sub), "%d",
               (s_city.residential_population + s_city.commercial_population +
                s_city.industrial_population) *
                   17);
      break;
    }
  }
  if (s_page == 5) {
    snprintf(title, sizeof(title), "Controls & tips");
  }
  if (s_page == 6) {
    snprintf(title, sizeof(title), "%s", r ? "Cancel" : "Start a new city");
    snprintf(sub, sizeof(sub), "%s",
             r ? "Keep playing" : "Current city will be saved");
  }
  menu_cell_basic_draw(ctx, cell, title, sub[0] ? sub : NULL, NULL);
}
static void close_menu(void) {
  remember_selection();
  if (s_started && (s_page == 2 || s_page == 3 || s_page == 4))
    s_last_menu = s_page;
  window_stack_pop(true);
  dirty();
}
static void menu_select(MenuLayer *l, MenuIndex *idx, void *context) {
  int r = idx->row;
  if (s_page == 0) {
    if (r == 0) {
      set_menu_page(1);
    } else if (r == 1) {
      if (load_city()) {
        close_menu();
        notice("City loaded");
      } else
        notice("No valid save");
    } else {
      set_menu_page(r == 4 ? 8 : r == 3 ? 7 : 5);
    }
    return;
  }
  if (s_page == 1) {
    tc_init(&s_city, r, (uint32_t)time(NULL));
    s_started = true;
    s_paused = false;
    s_x = 7;
    s_y = 7;
    close_menu();
    notice("SELECT: build | hold: turn");
    return;
  }
  if (s_page == 2) {
    switch (r) {
    case 0:
      close_menu();
      break;
    case 1:
      set_menu_page(3);
      break;
    case 2:
      set_menu_page(4);
      break;
    case 3:
      s_paused = !s_paused;
      close_menu();
      break;
    case 4:
      tc_month(&s_city);
      close_menu();
      break;
    case 5:
      s_scale = 3 - s_scale;
      close_menu();
      break;
    case 6:
      notice(save_city() ? "City saved" : "Save failed");
      close_menu();
      break;
    case 7:
      set_menu_page(6);
      break;
    case 8:
      set_menu_page(5);
      break;
    case 10:
      set_menu_page(8);
      break;
    case 9:
      if (save_city())
        window_stack_pop_all(true);
      else
        notice("Save failed");
      break;
    }
    return;
  }
  if (s_page == 8) {
    if (r == 0) {
      s_touch_enabled = !s_touch_enabled;
      persist_write_bool(PERSIST_TOUCH_ENABLED, s_touch_enabled);
      apply_touch_settings();
    } else {
      bool enabled = !s_background;
      if (persist_write_bool(TC_PREF_BACKGROUND, enabled) > 0) {
        s_background = enabled;
        if (enabled) {
          if (!background_launch()) {
            s_background = false;
            persist_write_bool(TC_PREF_BACKGROUND, false);
            notice("Background unavailable");
          }
        } else app_worker_kill(); // Worker is idle while foreground owns the city.
      }
    }
    update_menu();
    return;
  }
  if (s_page == 3) {
    s_tool = TOOLS[r];
    close_menu();
    return;
  }
  if (s_page == 4) {
    if (r == 0)
      s_city.tax_rate = clamp(s_city.tax_rate + 1, 0, 30);
    if (r == 1)
      s_city.tax_rate = clamp(s_city.tax_rate - 1, 0, 30);
    update_menu();
    return;
  }
  if (s_page == 6) {
    if (r == 0) {
      if (save_city()) {
        set_menu_page(1);
      } else
        notice("Save failed");
    } else {
      set_menu_page(2);
    }
    return;
  }
}
static int16_t cell_height(MenuLayer *l, MenuIndex *index, void *ctx) {
  return (s_page == 5 || s_page == 7) ? 228 : 52;
}
static void help_draw(Layer *l, GContext *ctx) {
  GRect b = layer_get_bounds(l);
  fill(ctx, GColorBlack, 0, 0, b.size.w, b.size.h);
  text(ctx, "TinyCity", 8, 0, b.size.w - 16, 30, FONT_KEY_GOTHIC_28_BOLD,
       GColorMintGreen, GTextAlignmentLeft);
  if (s_page == 7) {
    text(ctx,
         "Original game: Chris Diana\nPebble adaptation: 2026\n\nGPL version "
         "3. No warranty.\nSource and full license:\nsee bundled LICENSE "
         "and\nUPSTREAM.md.\n\nchrisdiana/TinyCity\non GitHub",
         8, 36, b.size.w - 16, 180, FONT_KEY_GOTHIC_18, GColorWhite,
         GTextAlignmentLeft);
    return;
  }
  text(ctx,
       "UP/DOWN: move\nHold SELECT: switch X/Y\nSELECT: build | BACK: "
       "menu\n\nTOUCH (Settings: on/off)\nTap tile: select\nTap selected tile: "
       "build\nDrag: pan\nTap footer: tools/menu",
       8, 34, b.size.w - 16, 188, FONT_KEY_GOTHIC_18, GColorWhite,
       GTextAlignmentLeft);
}
static void menu_move(ClickRecognizerRef r, void *context) {
  if (s_menu)
    menu_layer_set_selected_next(
        s_menu, click_recognizer_get_button_id(r) == BUTTON_ID_UP,
        MenuRowAlignCenter, true);
}
static void menu_activate(ClickRecognizerRef r, void *context) {
  if (!s_menu)
    return;
  MenuIndex index = menu_layer_get_selected_index(s_menu);
  remember_selection();
  menu_select(s_menu, &index, NULL);
}
static void menu_back(ClickRecognizerRef r, void *context) {
  if (s_started && s_page != 2)
    set_menu_page(2);
  else if (!s_started && s_page != 0)
    set_menu_page(0);
  else
    close_menu();
}
static void menu_click_config(void *context) {
  window_single_repeating_click_subscribe(BUTTON_ID_UP, 150, menu_move);
  window_single_repeating_click_subscribe(BUTTON_ID_DOWN, 150, menu_move);
  window_single_click_subscribe(BUTTON_ID_SELECT, menu_activate);
  window_single_click_subscribe(BUTTON_ID_BACK, menu_back);
}
static void menu_load(Window *w) {
  s_menu = menu_layer_create(layer_get_bounds(window_get_root_layer(w)));
  if (!s_menu)
    return;
  menu_layer_set_callbacks(s_menu, NULL,
                           (MenuLayerCallbacks){.get_num_rows = menu_rows,
                                                .get_cell_height = cell_height,
                                                .draw_row = menu_draw,
                                                .select_click = menu_select});
  window_set_click_config_provider(w, menu_click_config);
  menu_layer_set_highlight_colors(s_menu, GColorDarkGreen, GColorWhite);
  layer_add_child(window_get_root_layer(w), menu_layer_get_layer(s_menu));
}
static void menu_unload(Window *w) {
  if (s_menu) {
    remember_selection();
    menu_layer_destroy(s_menu);
    s_menu = NULL;
  }
}
static void open_menu(int page) {
  s_page = page;
  window_stack_push(s_menu_window, true);
  update_menu();
}
static void move_click(ClickRecognizerRef r, void *context) {
  if (s_handoff) return;
  if (!s_started)
    return;
  int d = click_recognizer_get_button_id(r) == BUTTON_ID_UP ? -1 : 1;
  if (s_vertical)
    s_y = clamp(s_y + d, 0, 47);
  else
    s_x = clamp(s_x + d, 0, 47);
  dirty();
}
static void select_click(ClickRecognizerRef r, void *context) {
  if (s_handoff) return;
  if (!s_started) {
    open_menu(0);
    return;
  }
  const char *err = tc_place(&s_city, s_tool, s_x, s_y);
  if (err)
    notice(err);
  else {
    notice(TOOL_NAMES[tool_index()]);
    APP_LOG(APP_LOG_LEVEL_INFO, "Placed tool %d at %d,%d money=%ld", s_tool,
            s_x, s_y, (long)s_city.money);
  }
  dirty();
}
static void turn_click(ClickRecognizerRef r, void *context) {
  if (s_handoff) return;
  s_vertical = !s_vertical;
  notice(s_vertical ? "Move vertically (Y)" : "Move horizontally (X)");
}
static void back_click(ClickRecognizerRef r, void *context) {
  if (s_handoff) return;
  if (s_started)
    open_menu(s_last_menu);
  else
    window_stack_pop(true);
}
static void click_config(void *context) {
  window_single_repeating_click_subscribe(BUTTON_ID_UP, 150, move_click);
  window_single_repeating_click_subscribe(BUTTON_ID_DOWN, 150, move_click);
  window_single_click_subscribe(BUTTON_ID_SELECT, select_click);
  window_long_click_subscribe(BUTTON_ID_SELECT, 500, turn_click, NULL);
  window_single_click_subscribe(BUTTON_ID_BACK, back_click);
}
#if defined(PBL_TOUCH)
static void touch_action(TCTouchAction action) {
  switch (action.type) {
  case TC_TOUCH_SELECT:
  case TC_TOUCH_PAN:
    if (s_x != action.x || s_y != action.y) {
      s_x = action.x;
      s_y = action.y;
      dirty();
    }
    break;
  case TC_TOUCH_BUILD:
  case TC_TOUCH_START:
    select_click(NULL, NULL);
    break;
  case TC_TOUCH_MENU:
    open_menu(s_last_menu);
    break;
  default:
    break;
  }
}
static void touch_handler(const TouchEvent *event, void *context) {
  if (s_handoff || !s_touch_enabled || event->non_navigational ||
      window_stack_get_top_window() != s_window) {
    tc_touch_cancel(&s_touch);
    return;
  }
  GRect b = layer_get_bounds(window_get_root_layer(s_window));
  switch (event->type) {
  case TouchEvent_Touchdown:
    tc_touch_begin(&s_touch, tc_viewport(b.size.w, b.size.h, s_scale, s_x, s_y),
                   s_started, s_x, s_y, event->x, event->y);
    break;
  case TouchEvent_PositionUpdate:
    touch_action(tc_touch_move(&s_touch, event->x, event->y));
    break;
  case TouchEvent_Liftoff:
    touch_action(tc_touch_end(&s_touch, event->x, event->y));
    break;
  }
}
#endif
static void apply_touch_settings(void) {
#if defined(PBL_TOUCH)
  app_touch_navigation_enable(s_touch_enabled);
  tc_touch_cancel(&s_touch);
  bool receive = touch_available() && s_main_visible;
  if (receive && !s_touch_subscribed) {
    touch_service_subscribe(touch_handler, NULL);
    s_touch_subscribed = true;
  } else if (!receive && s_touch_subscribed) {
    touch_service_unsubscribe();
    s_touch_subscribed = false;
  }
#endif
}
static void appear(Window *w) {
#if defined(PBL_TOUCH)
  s_main_visible = true;
#endif
  apply_touch_settings();
}
static void tick(void *context) {
  s_timer = NULL;
  if (s_notice_ticks)
    s_notice_ticks--;
  if (s_started && !s_paused && window_stack_get_top_window() == s_window) {
    tc_month(&s_city);
    if (s_city.event == 1)
      notice("Fire! Build fire stations");
    if (s_city.event == 2)
      notice("Milestone bonus received!");
    dirty();
  }
  s_timer = app_timer_register(6000, tick, NULL);
}
static void disappear(Window *w) {
#if defined(PBL_TOUCH)
  s_main_visible = false;
  if (s_touch_subscribed) {
    touch_service_unsubscribe();
    s_touch_subscribed = false;
  }
  tc_touch_cancel(&s_touch);
#endif
  if (s_started && window_stack_get_top_window() != s_menu_window)
    save_city();
}
static void load(Window *w) {
  s_layer = layer_create(layer_get_bounds(window_get_root_layer(w)));
  if (s_layer) {
    layer_set_update_proc(s_layer, draw_game);
    layer_add_child(window_get_root_layer(w), s_layer);
  }
}
static void unload(Window *w) {
  if (s_layer) {
    layer_destroy(s_layer);
    s_layer = NULL;
  }
}
// The worker checkpoints and becomes idle before acknowledging. Foreground
// owns storage until exit; a silent worker is stopped before reading its save.
static void handoff_poll(void *context) {
  s_handoff_timer = NULL;
  if (s_worker_ack || !app_worker_is_running()) {
    s_handoff = false;
    if (load_city()) notice("Background city restored");
    if (s_background && !app_worker_is_running()) background_launch();
    dirty();
    return;
  }
  if (++s_handoff_polls >= 20) {
    app_worker_kill(); // A journaled save survives an unresponsive worker.
  } else {
    AppWorkerMessage request = {0};
    app_worker_send_message(TC_WORKER_STOP, &request);
  }
  s_handoff_timer = app_timer_register(100, handoff_poll, NULL);
}
static void worker_message(uint16_t type, AppWorkerMessage *data) {
  if (s_handoff && type == TC_WORKER_SAVED) s_worker_ack = true;
}
int main(void) {
  persist_write_bool(TC_FOREGROUND, true);
  s_background = persist_read_bool(TC_PREF_BACKGROUND);
  s_handoff = app_worker_is_running();
  app_worker_message_subscribe(worker_message);
  s_touch_enabled = !persist_exists(PERSIST_TOUCH_ENABLED) ||
                    persist_read_bool(PERSIST_TOUCH_ENABLED);
  s_window = window_create();
  s_menu_window = window_create();
  if (!s_window || !s_menu_window)
    return 1;
#if defined(PBL_TOUCH)
  window_set_touch_bridge_disabled(s_window, true);
#endif
  window_set_background_color(s_window, GColorBlack);
  window_set_click_config_provider(s_window, click_config);
  window_set_window_handlers(s_window,
                             (WindowHandlers){.load = load,
                                              .unload = unload,
                                              .appear = appear,
                                              .disappear = disappear});
  window_set_window_handlers(
      s_menu_window,
      (WindowHandlers){.load = menu_load, .unload = menu_unload});
  window_stack_push(s_window, false);
  s_timer = app_timer_register(6000, tick, NULL);
  if (s_handoff)
    s_handoff_timer = app_timer_register(100, handoff_poll, NULL);
  else if (s_background) {
    if (persist_read_bool(TC_BACKGROUND_ACTIVE)) load_city();
    background_launch();
  }
  APP_LOG(APP_LOG_LEVEL_INFO, "TinyCity ready");
  app_event_loop();
#if defined(PBL_TOUCH)
  if (s_touch_subscribed)
    touch_service_unsubscribe();
  app_touch_navigation_enable(false);
#endif
  if (s_timer)
    app_timer_cancel(s_timer);
  if (s_handoff_timer) app_timer_cancel(s_handoff_timer);
  app_worker_message_unsubscribe();
  bool saved = s_started && save_city();
  persist_write_bool(TC_BACKGROUND_ACTIVE, saved && !s_paused && s_background);
  persist_write_int(TC_BACKGROUND_SINCE, time(NULL));
  persist_write_bool(TC_FOREGROUND, false);
  // The worker was started while the app was open. Do not queue a new launch
  // from deinit: the system may be closing us to update or remove the app.
  if (!(saved && !s_paused && s_background) && !s_handoff) app_worker_kill();
  window_destroy(s_menu_window);
  window_destroy(s_window);
  return 0;
}
