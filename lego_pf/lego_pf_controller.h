#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "lego_pf_packet.h"

typedef struct {
    int8_t speeds[PF_CHANNEL_COUNT];
    uint8_t active_channel;
    bool toggle_bit;
} PfController;

void pf_controller_init(PfController* controller);
int8_t pf_controller_get_speed(const PfController* controller);
bool pf_controller_increase_speed(PfController* controller);
bool pf_controller_decrease_speed(PfController* controller);
void pf_controller_stop(PfController* controller);
void pf_controller_next_channel(PfController* controller);
void pf_controller_previous_channel(PfController* controller);
bool pf_controller_next_toggle(PfController* controller);
