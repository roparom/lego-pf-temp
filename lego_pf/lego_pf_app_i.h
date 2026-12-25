#pragma once

#include <gui/gui.h>
#include <gui/view.h>
#include <gui/view_dispatcher.h>

#include "lego_pf_app.h"
#include "lego_pf_controller.h"
#include "lego_pf_packet.h"

typedef enum {
    LegoPfTxReady,
    LegoPfTxSent,
    LegoPfTxBusy,
    LegoPfTxError,
} LegoPfTxStatus;

typedef struct {
    uint8_t active_channel;
    int8_t speed;
    bool packet_valid;
    uint8_t last_channel;
    PfCommand last_command;
    uint8_t last_nibbles[4];
    LegoPfTxStatus tx_status;
} LegoPfViewModel;

typedef enum {
    LegoPfViewMain,
} LegoPfView;

struct LegoPfApp {
    Gui* gui;
    ViewDispatcher* view_dispatcher;
    View* main_view;
    PfController controller;
    PfPacket last_packet;
    bool packet_valid;
    uint8_t last_channel;
    PfCommand last_command;
    LegoPfTxStatus tx_status;
};
