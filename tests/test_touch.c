#include "../src/c/touch_input.h"
#include <assert.h>
#include <stdio.h>

static TCTouchAction tap(TCViewport v, int cx, int cy, int x, int y) {
  TCTouchGesture g;
  tc_touch_begin(&g, v, true, cx, cy, x, y);
  return tc_touch_end(&g, x, y);
}
int main(void) {
  TCViewport v = tc_viewport(200, 228, 2, 7, 7);
  assert(v.cols == 12 && v.rows == 10 && v.left == 4 && v.top == 28 &&
         v.map_x == 1 && v.map_y == 2);
  // Actual rendered tile centers: select a different tile, confirm only the
  // selected tile.
  TCTouchAction a = tap(v, 7, 7, 12, 36);
  assert(a.type == TC_TOUCH_SELECT && a.x == 1 && a.y == 2);
  a = tap(v, 7, 7, 108, 116);
  assert(a.type == TC_TOUCH_BUILD && a.x == 7 && a.y == 7);
  // No map interaction from the HUD, side margin or the gap above the footer.
  assert(tap(v, 7, 7, 100, 20).type == TC_TOUCH_NONE);
  assert(tap(v, 7, 7, 0, 80).type == TC_TOUCH_NONE);
  assert(tap(v, 7, 7, 100, 189).type == TC_TOUCH_NONE);
  assert(tap(v, 7, 7, 100, 205).type == TC_TOUCH_MENU);
  // Map edges and original-pixel zoom map to the same world coordinates as
  // drawing.
  v = tc_viewport(200, 228, 1, 47, 47);
  assert(v.map_x == 23 && v.map_y == 28 && v.cols == 25 && v.rows == 20);
  a = tap(v, 47, 47, 196, 184);
  assert(a.type == TC_TOUCH_BUILD && a.x == 47 && a.y == 47);
  assert(tap(v, 47, 47, 200, 80).type == TC_TOUCH_NONE);
  // A drag pans from the initial cursor, never builds, even after returning to
  // its origin.
  v = tc_viewport(200, 228, 2, 7, 7);
  TCTouchGesture g;
  tc_touch_begin(&g, v, true, 7, 7, 108, 116);
  a = tc_touch_move(&g, 140, 100);
  assert(a.type == TC_TOUCH_PAN && a.x == 5 && a.y == 8);
  a = tc_touch_end(&g, 108, 116);
  assert(a.type == TC_TOUCH_PAN && a.x == 7 && a.y == 7);
  assert(tc_touch_end(&g, 108, 116).type == TC_TOUCH_NONE);
  // Small movement that crosses the threshold cannot accidentally confirm a
  // build.
  tc_touch_begin(&g, v, true, 7, 7, 108, 116);
  a = tc_touch_end(&g, 116, 116);
  assert(a.type == TC_TOUCH_PAN);
  // A canceled/idle contact does nothing, and pans clamp to the city bounds.
  tc_touch_begin(&g, v, true, 7, 7, 108, 116);
  tc_touch_cancel(&g);
  assert(tc_touch_end(&g, 108, 116).type == TC_TOUCH_NONE);
  tc_touch_begin(&g, v, true, 7, 7, 108, 116);
  a = tc_touch_end(&g, 2000, -2000);
  assert(a.type == TC_TOUCH_PAN && a.x == 0 && a.y == 47);
  // Moving off a footer/title control cancels it instead of activating on
  // release.
  tc_touch_begin(&g, v, true, 7, 7, 100, 205);
  assert(tc_touch_end(&g, 100, 150).type == TC_TOUCH_NONE);
  tc_touch_begin(&g, v, false, 7, 7, 100, 170);
  assert(tc_touch_end(&g, 100, 170).type == TC_TOUCH_START);
  tc_touch_begin(&g, v, false, 7, 7, 100, 80);
  assert(tc_touch_end(&g, 100, 80).type == TC_TOUCH_NONE);
  puts("TinyCity touch tests passed");
}
