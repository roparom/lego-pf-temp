#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int8_t red_speed;
    int8_t blue_speed;
} PfChannelState;

typedef struct {
    PfChannelState channels[4];
    uint8_t active_channel;
    bool selected_output_red;
    bool toggle_bit;
} PfController;

void pf_controller_init(PfController* controller);
int8_t pf_controller_get_selected_speed(const PfController* controller);
void pf_controller_set_selected_speed(PfController* controller, int8_t speed);
void pf_controller_inc_selected_speed(PfController* controller);
void pf_controller_dec_selected_speed(PfController* controller);
void pf_controller_stop_selected_output(PfController* controller);
void pf_controller_toggle_output_selection(PfController* controller);
void pf_controller_next_channel(PfController* controller);
void pf_controller_previous_channel(PfController* controller);
bool pf_controller_is_selected_output_red(const PfController* controller);
uint8_t pf_controller_active_channel(const PfController* controller);
