/* TinyCity touch hit-testing and gestures. GPL-3.0-only; see LICENSE. */
#pragma once
#include <stdbool.h>

typedef struct {
  int width, height, tile, cols, rows, left, top, map_x, map_y, footer;
} TCViewport;
typedef enum {
  TC_TOUCH_NONE,
  TC_TOUCH_SELECT,
  TC_TOUCH_BUILD,
  TC_TOUCH_PAN,
  TC_TOUCH_MENU,
  TC_TOUCH_START
} TCTouchActionType;
typedef struct {
  TCTouchActionType type;
  int x, y;
} TCTouchAction;
typedef struct {
  bool active, dragging, started;
  int start_x, start_y, cursor_x, cursor_y, region;
  TCViewport view;
} TCTouchGesture;
TCViewport tc_viewport(int width, int height, int scale, int cursor_x,
                       int cursor_y);
void tc_touch_begin(TCTouchGesture *gesture, TCViewport view, bool started,
                    int cursor_x, int cursor_y, int x, int y);
TCTouchAction tc_touch_move(TCTouchGesture *gesture, int x, int y);
TCTouchAction tc_touch_end(TCTouchGesture *gesture, int x, int y);
void tc_touch_cancel(TCTouchGesture *gesture);
