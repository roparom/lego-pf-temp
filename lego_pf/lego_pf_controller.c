#include "lego_pf_controller.h"

static int8_t pf_clamp_speed(int8_t speed) {
    if(speed > 7) return 7;
    if(speed < -7) return -7;
    return speed;
}

void pf_controller_init(PfController* controller) {
    for(uint8_t index = 0; index < 4; ++index) {
        controller->channels[index].red_speed = 0;
        controller->channels[index].blue_speed = 0;
    }
    controller->active_channel = 0;
    controller->selected_output_red = true;
    controller->toggle_bit = false;
}

int8_t pf_controller_get_selected_speed(const PfController* controller) {
    const PfChannelState* state = &controller->channels[controller->active_channel];
    return controller->selected_output_red ? state->red_speed : state->blue_speed;
}

void pf_controller_set_selected_speed(PfController* controller, int8_t speed) {
    speed = pf_clamp_speed(speed);
    PfChannelState* state = &controller->channels[controller->active_channel];
    if(controller->selected_output_red) {
        state->red_speed = speed;
    } else {
        state->blue_speed = speed;
    }
}

void pf_controller_inc_selected_speed(PfController* controller) {
    int8_t current = pf_controller_get_selected_speed(controller);
    pf_controller_set_selected_speed(controller, current + 1);
}

void pf_controller_dec_selected_speed(PfController* controller) {
    int8_t current = pf_controller_get_selected_speed(controller);
    pf_controller_set_selected_speed(controller, current - 1);
}

void pf_controller_stop_selected_output(PfController* controller) {
    pf_controller_set_selected_speed(controller, 0);
}

void pf_controller_toggle_output_selection(PfController* controller) {
    controller->selected_output_red = !controller->selected_output_red;
}

void pf_controller_next_channel(PfController* controller) {
    controller->active_channel = (controller->active_channel + 1) % 4;
}

void pf_controller_previous_channel(PfController* controller) {
    controller->active_channel = (controller->active_channel + 4 - 1) % 4;
}

bool pf_controller_is_selected_output_red(const PfController* controller) {
    return controller->selected_output_red;
}

uint8_t pf_controller_active_channel(const PfController* controller) {
    return controller->active_channel;
}
