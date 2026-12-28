#include "lego_pf_app.h"
#include "lego_pf_app_i.h"
#include "lego_pf_ir.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include <furi.h>
#include <gui/canvas.h>
#include <input/input.h>

static void lego_pf_update_view(LegoPfApp* app) {
    LegoPfViewModel* model = view_get_model(app->main_view);
    model->active_channel = app->controller.active_channel;
    model->speed = pf_controller_get_speed(&app->controller);
    model->packet_valid = app->packet_valid;
    model->last_channel = app->last_channel;
    model->last_command = app->last_command;
    model->tx_status = app->tx_status;
    for(size_t i = 0; i < 4; i++) {
        model->last_nibbles[i] = app->packet_valid ? app->last_packet.nibbles[i] : 0;
    }
    view_commit_model(app->main_view, true);
}

static const char* lego_pf_command_name(PfCommand command) {
    switch(command) {
    case PfCommandBrake:
        return "BRAKE A";
    case PfCommandIncrement:
        return "INC A";
    case PfCommandDecrement:
        return "DEC A";
    default:
        return "UNKNOWN";
    }
}

static const char* lego_pf_tx_status_name(LegoPfTxStatus status) {
    switch(status) {
    case LegoPfTxReady:
        return "READY";
    case LegoPfTxSent:
        return "5/5 SENT";
    case LegoPfTxBusy:
        return "BUSY";
    case LegoPfTxError:
    default:
        return "ERROR";
    }
}

static void lego_pf_draw_main(Canvas* canvas, void* context) {
    const LegoPfViewModel* model = context;
    canvas_clear(canvas);
    canvas_set_color(canvas, ColorBlack);
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str_aligned(canvas, 64, 1, AlignCenter, AlignTop, "LEGO PF TRAIN");

    canvas_set_font(canvas, FontSecondary);
    char line[32];
    snprintf(
        line,
        sizeof(line),
        "CHANNEL %u   SPEED %+d",
        model->active_channel + 1,
        model->speed);
    canvas_draw_str(canvas, 2, 19, line);
    canvas_draw_str(canvas, 2, 28, "MODE: EXTENDED");

    if(model->packet_valid) {
        snprintf(
            line,
            sizeof(line),
            "CMD: CH%u %s",
            model->last_channel + 1,
            lego_pf_command_name(model->last_command));
        canvas_draw_str(canvas, 2, 37, line);

        snprintf(
            line,
            sizeof(line),
            "PKT: 0x%1X%1X%1X%1X",
            model->last_nibbles[0],
            model->last_nibbles[1],
            model->last_nibbles[2],
            model->last_nibbles[3]);
        canvas_draw_str(canvas, 2, 46, line);

        snprintf(line, sizeof(line), "LRC: 0x%X", model->last_nibbles[3]);
        canvas_draw_str(canvas, 2, 55, line);
    } else {
        canvas_draw_str(canvas, 2, 37, "CMD: --");
        canvas_draw_str(canvas, 2, 46, "PKT: ----");
        canvas_draw_str(canvas, 2, 55, "LRC: --");
    }

    snprintf(line, sizeof(line), "TX: %s", lego_pf_tx_status_name(model->tx_status));
    canvas_draw_str_aligned(canvas, 126, 55, AlignRight, AlignTop, line);
    canvas_draw_str(canvas, 2, 63, "UP/DN SPD OK STOP L/R CH BACK");
}

static bool lego_pf_send_command(LegoPfApp* app, PfCommand command) {
    PfController next_controller = app->controller;
    if(command == PfCommandIncrement) {
        if(!pf_controller_increase_speed(&next_controller)) {
            return true;
        }
    } else if(command == PfCommandDecrement) {
        if(!pf_controller_decrease_speed(&next_controller)) {
            return true;
        }
    } else {
        pf_controller_stop(&next_controller);
    }

    const bool toggle = pf_controller_next_toggle(&next_controller);
    PfPacket packet;
    PfTransmission transmission;
    if(!pf_build_extended_packet(
           next_controller.active_channel, toggle, command, &packet) ||
       !pf_build_train_transmission(next_controller.active_channel, &packet, &transmission)) {
        app->tx_status = LegoPfTxError;
        lego_pf_update_view(app);
        return true;
    }

    app->last_packet = packet;
    app->last_channel = next_controller.active_channel;
    app->last_command = command;
    app->packet_valid = true;
    if(pf_ir_send(&transmission)) {
        app->controller = next_controller;
        app->tx_status = LegoPfTxSent;
    } else {
        app->tx_status = LegoPfTxBusy;
    }
    lego_pf_update_view(app);
    return true;
}

static bool lego_pf_handle_input(LegoPfApp* app, InputEvent* event) {
    if(event->key == InputKeyBack && event->type == InputTypeShort) {
        view_dispatcher_stop(app->view_dispatcher);
        return true;
    }

    const bool speed_event = event->type == InputTypeShort || event->type == InputTypeRepeat;
    switch(event->key) {
    case InputKeyUp:
        if(speed_event) {
            return lego_pf_send_command(app, PfCommandIncrement);
        }
        break;
    case InputKeyDown:
        if(speed_event) {
            return lego_pf_send_command(app, PfCommandDecrement);
        }
        break;
    case InputKeyLeft:
        if(event->type == InputTypeShort) {
            pf_controller_previous_channel(&app->controller);
            lego_pf_update_view(app);
            return true;
        }
        break;
    case InputKeyRight:
        if(event->type == InputTypeShort) {
            pf_controller_next_channel(&app->controller);
            lego_pf_update_view(app);
            return true;
        }
        break;
    case InputKeyOk:
        if(event->type == InputTypeShort) {
            return lego_pf_send_command(app, PfCommandBrake);
        }
        break;
    default:
        break;
    }
    return false;
}

static bool lego_pf_main_input(InputEvent* event, void* context) {
    return lego_pf_handle_input(context, event);
}

static void lego_pf_app_alloc_view(LegoPfApp* app) {
    app->main_view = view_alloc();
    view_allocate_model(app->main_view, ViewModelTypeLocking, sizeof(LegoPfViewModel));
    view_set_draw_callback(app->main_view, lego_pf_draw_main);
    view_set_input_callback(app->main_view, lego_pf_main_input);
    view_set_context(app->main_view, app);
}

LegoPfApp* lego_pf_app_alloc(void) {
    LegoPfApp* app = malloc(sizeof(LegoPfApp));
    furi_assert(app);

    pf_controller_init(&app->controller);
    app->packet_valid = false;
    app->last_channel = 0;
    app->last_command = PfCommandBrake;
    app->tx_status = LegoPfTxReady;
    app->gui = furi_record_open(RECORD_GUI);
    app->view_dispatcher = view_dispatcher_alloc();
    view_dispatcher_enable_queue(app->view_dispatcher);
    view_dispatcher_attach_to_gui(app->view_dispatcher, app->gui, ViewDispatcherTypeFullscreen);

    lego_pf_app_alloc_view(app);
    view_dispatcher_add_view(app->view_dispatcher, LegoPfViewMain, app->main_view);
    lego_pf_update_view(app);
    view_dispatcher_switch_to_view(app->view_dispatcher, LegoPfViewMain);
    return app;
}

void lego_pf_app_free(LegoPfApp* app) {
    furi_assert(app);
    view_dispatcher_remove_view(app->view_dispatcher, LegoPfViewMain);
    view_free(app->main_view);
    view_dispatcher_free(app->view_dispatcher);
    furi_record_close(RECORD_GUI);
    free(app);
}

int32_t lego_pf_app(void* context) {
    UNUSED(context);
    LegoPfApp* app = lego_pf_app_alloc();
    view_dispatcher_run(app->view_dispatcher);
    lego_pf_app_free(app);
    return 0;
}
