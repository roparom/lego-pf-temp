#pragma once

#include <stdint.h>

typedef struct LegoPfApp LegoPfApp;

LegoPfApp* lego_pf_app_alloc(void);
void lego_pf_app_free(LegoPfApp* app);
int32_t lego_pf_app(void* context);
