/* TinyCity background simulation. GPL-3.0-only. */
#include <pebble_worker.h>
#include "../../src/c/city_store.h"
static TCState s_city;
static bool s_active, s_paused;
static int s_position;
static time_t s_last_month;
static void checkpoint(void) {
  if (s_active) {
    if (tc_store_save(&s_city, s_position, s_paused))
      persist_write_int(TC_BACKGROUND_SINCE, s_last_month);
    else APP_LOG(APP_LOG_LEVEL_ERROR, "Background save failed");
  }
}
static void message(uint16_t type, AppWorkerMessage *data) {
  if (type != TC_WORKER_STOP) return;
  checkpoint();
  s_active = false;
  AppWorkerMessage reply = {0};
  app_worker_send_message(TC_WORKER_SAVED, &reply);
}
static void minute(struct tm *now, TimeUnits changed) {
  if (persist_read_bool(TC_FOREGROUND) || !persist_read_bool(TC_PREF_BACKGROUND) ||
      !persist_read_bool(TC_BACKGROUND_ACTIVE)) {
    if (s_active) {
      checkpoint();
      s_active = false;
    }
    return;
  }
  if (!s_active) {
    if (!tc_store_load(&s_city, &s_position, &s_paused) || s_paused) return;
    s_active = true;
    s_last_month = persist_read_int(TC_BACKGROUND_SINCE);
  }
  time_t current = time(NULL);
  // Subscribe delivers an initial tick; do not advance instantly on launch.
  if (current < s_last_month || current - s_last_month < 60) return;
  s_last_month = current;
  tc_month(&s_city);
  checkpoint();
  APP_LOG(APP_LOG_LEVEL_INFO, "Background city: %d/%d", s_city.month + 1, s_city.year);
}
int main(void) {
  if (!persist_read_bool(TC_PREF_BACKGROUND)) return 0;
  app_worker_message_subscribe(message);
  tick_timer_service_subscribe(MINUTE_UNIT, minute);
  APP_LOG(APP_LOG_LEVEL_INFO, "TinyCity worker ready");
  worker_event_loop();
  tick_timer_service_unsubscribe();
  app_worker_message_unsubscribe();
  checkpoint();
  return 0;
}
