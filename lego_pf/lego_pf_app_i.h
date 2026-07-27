#pragma once

#include <gui/gui.h>
#include <gui/view.h>
#include <gui/view_dispatcher.h>

#include "lego_pf_app.h"
#include "lego_pf_controller.h"

typedef enum {
    LegoPfViewMain,
} LegoPfView;

struct LegoPfApp {
    Gui* gui;
    ViewDispatcher* view_dispatcher;
    View* main_view;
    NotificationApp* notifications;
    PfController controller;
};
