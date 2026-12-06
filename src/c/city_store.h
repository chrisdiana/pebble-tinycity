#pragma once
#include "sim.h"
// Keys 1-4/100+ are the legacy save. 10 is touch; keep these stable.
#define TC_PREF_BACKGROUND 11
#define TC_FOREGROUND 12
#define TC_BACKGROUND_ACTIVE 13
#define TC_BACKGROUND_SINCE 14
#define TC_WORKER_STOP 1
#define TC_WORKER_SAVED 2
bool tc_store_save(const TCState *city, int position, bool paused);
bool tc_store_load(TCState *city, int *position, bool *paused);
