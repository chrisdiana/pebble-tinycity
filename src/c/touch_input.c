/* TinyCity touch hit-testing and gestures. GPL-3.0-only; see LICENSE. */
#include "touch_input.h"
#include <stdlib.h>
#include <string.h>

static int limit(int value, int low, int high) {
  return value < low ? low : value > high ? high : value;
}
TCViewport tc_viewport(int width, int height, int scale, int cx, int cy) {
  TCViewport v = {
      .width = width, .height = height, .tile = 8 * scale, .top = 28};
  v.cols = width / v.tile;
  v.rows = (height - 68) / v.tile;
  v.left = (width - v.cols * v.tile) / 2;
  v.map_x = limit(cx - v.cols / 2, 0, 48 - v.cols);
  v.map_y = limit(cy - v.rows / 2, 0, 48 - v.rows);
  v.footer = v.top + v.rows * v.tile + 2;
  return v;
}
static int region(TCViewport v, bool started, int x, int y) {
  if (x < 0 || x >= v.width || y < 0 || y >= v.height)
    return 0;
  if (!started)
    return y >= 150 && y < 194 ? 3 : 0;
  if (x >= v.left && x < v.left + v.cols * v.tile && y >= v.top &&
      y < v.top + v.rows * v.tile)
    return 1;
  return y >= v.footer ? 2 : 0;
}
void tc_touch_cancel(TCTouchGesture *g) { memset(g, 0, sizeof(*g)); }
void tc_touch_begin(TCTouchGesture *g, TCViewport v, bool started, int cx,
                    int cy, int x, int y) {
  *g = (TCTouchGesture){.active = true,
                        .started = started,
                        .start_x = x,
                        .start_y = y,
                        .cursor_x = cx,
                        .cursor_y = cy,
                        .region = region(v, started, x, y),
                        .view = v};
}
TCTouchAction tc_touch_move(TCTouchGesture *g, int x, int y) {
  if (!g->active)
    return (TCTouchAction){0};
  if (abs(x - g->start_x) >= 8 || abs(y - g->start_y) >= 8)
    g->dragging = true;
  if (!g->dragging || g->region != 1)
    return (TCTouchAction){0};
  return (TCTouchAction){
      TC_TOUCH_PAN, limit(g->cursor_x - (x - g->start_x) / g->view.tile, 0, 47),
      limit(g->cursor_y - (y - g->start_y) / g->view.tile, 0, 47)};
}
TCTouchAction tc_touch_end(TCTouchGesture *g, int x, int y) {
  if (!g->active)
    return (TCTouchAction){0};
  TCTouchAction pan = tc_touch_move(g, x, y);
  g->active = false;
  if (g->dragging)
    return pan;
  if (!g->region || g->region != region(g->view, g->started, x, y))
    return (TCTouchAction){0};
  if (g->region == 3)
    return (TCTouchAction){.type = TC_TOUCH_START};
  if (g->region == 2)
    return (TCTouchAction){.type = TC_TOUCH_MENU};
  int mx = g->view.map_x + (x - g->view.left) / g->view.tile;
  int my = g->view.map_y + (y - g->view.top) / g->view.tile;
  return (TCTouchAction){
      mx == g->cursor_x && my == g->cursor_y ? TC_TOUCH_BUILD : TC_TOUCH_SELECT,
      mx, my};
}
