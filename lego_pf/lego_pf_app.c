#include "lego_pf_app.h"
#include "lego_pf_app_i.h"
#include "lego_pf_controller.h"
#include "lego_pf_packet.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include <gui/canvas.h>
#include <gui/view.h>
#include <gui/view_dispatcher.h>
#include <input/input.h>
#include <notification/notification.h>
#include <furi.h>

static void lego_pf_update_view(LegoPfApp* app) {
    view_commit_model(app->main_view, true);
}

static const char* lego_pf_speed_text(int8_t speed, char* buffer, size_t size) {
    if(speed == 0) {
        snprintf(buffer, size, "STOP");
    } else {
        snprintf(buffer, size, "%+d", speed);
    }
    return buffer;
}

static void lego_pf_send_selected_output(LegoPfApp* app) {
    uint8_t channel = app->controller.active_channel;
    bool output_b = !app->controller.selected_output_red;
    int8_t speed = pf_controller_get_selected_speed(&app->controller);

    uint32_t timings[40];
    size_t count = 0;
    pf_build_single_output_pwm_packet(
        channel,
        false,
        app->controller.toggle_bit,
        output_b,
        speed,
        timings,
        &count);

    pf_send_raw_timings(timings, count);
    app->controller.toggle_bit = !app->controller.toggle_bit;
}

static void lego_pf_draw_main(Canvas* canvas, void* context) {
    LegoPfApp* app = context;
    canvas_clear(canvas);
    canvas_set_color(canvas, ColorWhite);
    canvas_set_font(canvas, FontPrimary);

    char line[24];
    snprintf(line, sizeof(line), "LEGO Power Functions");
    canvas_draw_str_aligned(canvas, 64, 6, AlignCenter, AlignTop, line);

    snprintf(line, sizeof(line), "Channel: %u", app->controller.active_channel + 1);
    canvas_draw_str(canvas, 4, 18, line);

    snprintf(line, sizeof(line), "Selected: %s", app->controller.selected_output_red ? "RED" : "BLUE");
    canvas_draw_str_aligned(canvas, 124, 18, AlignRight, AlignTop, line);

    canvas_draw_str(canvas, 4, 32, "RED");
    lego_pf_speed_text(app->controller.channels[app->controller.active_channel].red_speed, line, sizeof(line));
    canvas_draw_str_aligned(canvas, 124, 32, AlignRight, AlignTop, line);

    canvas_draw_str(canvas, 4, 44, "BLUE");
    lego_pf_speed_text(app->controller.channels[app->controller.active_channel].blue_speed, line, sizeof(line));
    canvas_draw_str_aligned(canvas, 124, 44, AlignRight, AlignTop, line);

    canvas_draw_str(canvas, 4, 54, "Up/Down: Speed");
    canvas_draw_str(canvas, 4, 62, "Left/Right: Channel");
    canvas_draw_str_aligned(canvas, 124, 62, AlignRight, AlignTop, "OK: Stop");
}

static bool lego_pf_handle_input(LegoPfApp* app, InputEvent* event) {
    if(event->type != InputTypeShort && event->type != InputTypeRepeat && event->type != InputTypeLong) {
        return false;
    }

    switch(event->key) {
    case InputKeyUp:
        if(event->type == InputTypeShort || event->type == InputTypeRepeat) {
            pf_controller_inc_selected_speed(&app->controller);
            lego_pf_send_selected_output(app);
            lego_pf_update_view(app);
            return true;
        }
        break;
    case InputKeyDown:
        if(event->type == InputTypeShort || event->type == InputTypeRepeat) {
            pf_controller_dec_selected_speed(&app->controller);
            lego_pf_send_selected_output(app);
            lego_pf_update_view(app);
            return true;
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
            pf_controller_stop_selected_output(&app->controller);
            lego_pf_send_selected_output(app);
            lego_pf_update_view(app);
            return true;
        }
        if(event->type == InputTypeLong) {
            pf_controller_toggle_output_selection(&app->controller);
            lego_pf_update_view(app);
            return true;
        }
        break;
    case InputKeyBack:
        if(event->type == InputTypeShort) {
            view_dispatcher_stop(app->view_dispatcher);
            return true;
        }
        break;
    default:
        break;
    }
    return false;
}

static bool lego_pf_main_input(InputEvent* event, void* context) {
    LegoPfApp* app = context;
    return lego_pf_handle_input(app, event);
}

static void lego_pf_app_alloc_view(LegoPfApp* app) {
    app->main_view = view_alloc();
    view_set_draw_callback(app->main_view, lego_pf_draw_main);
    view_set_input_callback(app->main_view, lego_pf_main_input);
    view_set_context(app->main_view, app);
}

LegoPfApp* lego_pf_app_alloc() {
    LegoPfApp* app = malloc(sizeof(LegoPfApp));
    furi_assert(app);

    pf_controller_init(&app->controller);
    app->gui = furi_record_open(RECORD_GUI);
    app->notifications = furi_record_open(RECORD_NOTIFICATION);

    app->view_dispatcher = view_dispatcher_alloc();
    view_dispatcher_enable_queue(app->view_dispatcher);
    view_dispatcher_attach_to_gui(app->view_dispatcher, app->gui, ViewDispatcherTypeFullscreen);

    lego_pf_app_alloc_view(app);
    view_dispatcher_add_view(app->view_dispatcher, LegoPfViewMain, app->main_view);
    view_dispatcher_switch_to_view(app->view_dispatcher, LegoPfViewMain);

    return app;
}

void lego_pf_app_free(LegoPfApp* app) {
    furi_assert(app);
    view_dispatcher_remove_view(app->view_dispatcher, LegoPfViewMain);
    view_free(app->main_view);
    view_dispatcher_free(app->view_dispatcher);
    furi_record_close(RECORD_NOTIFICATION);
    furi_record_close(RECORD_GUI);
    free(app);
}

int32_t lego_pf_app(void* p) {
    UNUSED(p);
    LegoPfApp* app = lego_pf_app_alloc();
    view_dispatcher_run(app->view_dispatcher);
    lego_pf_app_free(app);
    return 0;
}
