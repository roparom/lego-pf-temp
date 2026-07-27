#pragma once

#include <gui/gui.h>
#include <gui/view.h>
#include <gui/view_dispatcher.h>

#include "lego_pf_controller.h"

typedef struct LegoPfApp LegoPfApp;

LegoPfApp* lego_pf_app_alloc();
void lego_pf_app_free(LegoPfApp* app);
int32_t lego_pf_app(void* p);
