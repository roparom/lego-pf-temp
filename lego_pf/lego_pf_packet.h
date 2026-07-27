#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

#define PF_IR_CARRIER_FREQUENCY_HZ 38000u
#define PF_IR_DUTY_CYCLE 0.33f
#define PF_IR_BIT_MARK_US 158u
#define PF_IR_LOW_SPACE_US 263u
#define PF_IR_HIGH_SPACE_US 553u
#define PF_IR_START_STOP_SPACE_US 1026u

void pf_build_single_output_pwm_packet(
    uint8_t channel,
    bool address,
    bool toggle,
    bool output_b,
    int8_t speed,
    uint32_t* timings,
    size_t* timing_count);

void pf_build_single_output_control_packet(
    uint8_t channel,
    bool address,
    bool toggle,
    bool output_b,
    uint8_t command,
    uint32_t* timings,
    size_t* timing_count);

void pf_build_combo_direct_packet(
    uint8_t channel,
    bool address,
    bool toggle,
    uint8_t output_a_state,
    uint8_t output_b_state,
    uint32_t* timings,
    size_t* timing_count);

void pf_build_combo_pwm_packet(
    uint8_t channel,
    bool address,
    uint8_t output_a,
    uint8_t output_b,
    uint32_t* timings,
    size_t* timing_count);

void pf_build_extended_packet(
    uint8_t channel,
    bool address,
    bool toggle,
    uint8_t function_code,
    uint32_t* timings,
    size_t* timing_count);

void pf_send_raw_timings(const uint32_t* timings, size_t count);
