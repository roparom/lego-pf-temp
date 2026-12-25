#include "lego_pf_controller.h"

void pf_controller_init(PfController* controller) {
    for(uint8_t channel = 0; channel < PF_CHANNEL_COUNT; channel++) {
        controller->speeds[channel] = 0;
    }
    controller->active_channel = 0;
    controller->toggle_bit = false;
}

int8_t pf_controller_get_speed(const PfController* controller) {
    return controller->speeds[controller->active_channel];
}

bool pf_controller_increase_speed(PfController* controller) {
    int8_t* speed = &controller->speeds[controller->active_channel];
    if(*speed >= 7) {
        return false;
    }
    (*speed)++;
    return true;
}

bool pf_controller_decrease_speed(PfController* controller) {
    int8_t* speed = &controller->speeds[controller->active_channel];
    if(*speed <= -7) {
        return false;
    }
    (*speed)--;
    return true;
}

void pf_controller_stop(PfController* controller) {
    controller->speeds[controller->active_channel] = 0;
}

void pf_controller_next_channel(PfController* controller) {
    controller->active_channel = (controller->active_channel + 1u) % PF_CHANNEL_COUNT;
}

void pf_controller_previous_channel(PfController* controller) {
    controller->active_channel =
        (controller->active_channel + PF_CHANNEL_COUNT - 1u) % PF_CHANNEL_COUNT;
}

bool pf_controller_next_toggle(PfController* controller) {
    const bool toggle = controller->toggle_bit;
    controller->toggle_bit = !controller->toggle_bit;
    return toggle;
}
