#include "lego_pf_packet.h"

#include <furi_hal_infrared.h>
#include <stdbool.h>
#include <stdint.h>

static const uint32_t pf_ir_mark = PF_IR_BIT_MARK_US;
static const uint32_t pf_ir_low_space = PF_IR_LOW_SPACE_US;
static const uint32_t pf_ir_high_space = PF_IR_HIGH_SPACE_US;
static const uint32_t pf_ir_start_stop_space = PF_IR_START_STOP_SPACE_US;

static const uint32_t* pf_ir_timings = NULL;
static uint32_t pf_ir_timing_count = 0;
static uint32_t pf_ir_timing_index = 0;
static bool pf_ir_start_from_mark = false;

static FuriHalInfraredTxGetDataState pf_ir_get_data_callback(
    void* context,
    uint32_t* duration,
    bool* level) {
    (void)context;
    if(pf_ir_timing_index >= pf_ir_timing_count) {
        return FuriHalInfraredTxGetDataStateLastDone;
    }
    *level = pf_ir_start_from_mark ^ (pf_ir_timing_index % 2 == 0);
    *duration = pf_ir_timings[pf_ir_timing_index++];
    return pf_ir_timing_index == pf_ir_timing_count
               ? FuriHalInfraredTxGetDataStateLastDone
               : FuriHalInfraredTxGetDataStateOk;
}

static void pf_emit_bit(bool value, uint32_t* timings, size_t* count) {
    timings[(*count)++] = pf_ir_mark;
    timings[(*count)++] = value ? pf_ir_high_space : pf_ir_low_space;
}

static void pf_emit_start_or_stop(uint32_t* timings, size_t* count) {
    timings[(*count)++] = pf_ir_mark;
    timings[(*count)++] = pf_ir_start_stop_space;
}

static uint8_t pf_lrc(uint8_t nibble1, uint8_t nibble2, uint8_t nibble3) {
    return (uint8_t)(0xF ^ nibble1 ^ nibble2 ^ nibble3);
}

static int8_t pf_clamp_speed(int8_t speed) {
    if(speed > 7) {
        return 7;
    }
    if(speed < -7) {
        return -7;
    }
    return speed;
}

static void pf_emit_bits(uint32_t* timings, size_t* count, uint16_t value, uint8_t bits) {
    for(int bit = bits - 1; bit >= 0; --bit) {
        pf_emit_bit((value >> bit) & 1u, timings, count);
    }
}

static void pf_build_packet_from_fields(
    uint16_t nibble1,
    uint16_t nibble2,
    uint16_t nibble3,
    uint32_t* timings,
    size_t* timing_count) {
    const uint8_t lrc = pf_lrc((uint8_t)nibble1, (uint8_t)nibble2, (uint8_t)nibble3);
    size_t count = 0;
    pf_emit_start_or_stop(timings, &count);
    pf_emit_bits(timings, &count, nibble1, 4);
    pf_emit_bits(timings, &count, nibble2, 4);
    pf_emit_bits(timings, &count, nibble3, 4);
    pf_emit_bits(timings, &count, lrc, 4);
    pf_emit_start_or_stop(timings, &count);
    *timing_count = count;
}

static uint8_t pf_pwm_value(int8_t speed) {
    if(speed == 0) {
        return 0x0;
    }
    if(speed > 0) {
        return (uint8_t)pf_clamp_speed(speed);
    }
    return (uint8_t)(16 + speed);
}

void pf_build_single_output_pwm_packet(
    uint8_t channel,
    bool address,
    bool toggle,
    bool output_b,
    int8_t speed,
    uint32_t* timings,
    size_t* timing_count) {
    const uint8_t data = pf_pwm_value(speed);
    const uint8_t mode = 0x4 | (output_b ? 1 : 0);
    const uint16_t nibble1 = (uint16_t)((toggle ? 1u : 0u) << 3) |
                             (uint16_t)((0u) << 2) |
                             (uint16_t)((channel & 0x3u));
    const uint16_t nibble2 = (uint16_t)((address ? 1u : 0u) << 3) |
                             (uint16_t)(mode & 0x7u);
    const uint16_t nibble3 = (uint16_t)(data & 0xFu);
    pf_build_packet_from_fields(nibble1, nibble2, nibble3, timings, timing_count);
}

void pf_build_single_output_control_packet(
    uint8_t channel,
    bool address,
    bool toggle,
    bool output_b,
    uint8_t command,
    uint32_t* timings,
    size_t* timing_count) {
    const uint8_t mode = 0x6 | (output_b ? 1 : 0);
    const uint16_t nibble1 = (uint16_t)((toggle ? 1u : 0u) << 3) |
                             (uint16_t)((0u) << 2) |
                             (uint16_t)((channel & 0x3u));
    const uint16_t nibble2 = (uint16_t)((address ? 1u : 0u) << 3) |
                             (uint16_t)(mode & 0x7u);
    const uint16_t nibble3 = (uint16_t)(command & 0xFu);
    pf_build_packet_from_fields(nibble1, nibble2, nibble3, timings, timing_count);
}

void pf_build_combo_direct_packet(
    uint8_t channel,
    bool address,
    bool toggle,
    uint8_t output_a_state,
    uint8_t output_b_state,
    uint32_t* timings,
    size_t* timing_count) {
    const uint8_t mode = 0x1;
    const uint16_t nibble1 = (uint16_t)((toggle ? 1u : 0u) << 3) |
                             (uint16_t)((0u) << 2) |
                             (uint16_t)((channel & 0x3u));
    const uint16_t nibble2 = (uint16_t)((address ? 1u : 0u) << 3) |
                             (uint16_t)(mode & 0x7u);
    const uint16_t data = (uint16_t)(((output_b_state & 0x3u) << 2) |
                                     (output_a_state & 0x3u));
    const uint16_t nibble3 = (uint16_t)(data & 0xFu);
    pf_build_packet_from_fields(nibble1, nibble2, nibble3, timings, timing_count);
}

void pf_build_combo_pwm_packet(
    uint8_t channel,
    bool address,
    uint8_t output_a,
    uint8_t output_b,
    uint32_t* timings,
    size_t* timing_count) {
    const uint16_t nibble1 = (uint16_t)((address ? 1u : 0u) << 3) |
                             (uint16_t)(1u << 2) |
                             (uint16_t)(channel & 0x3u);
    const uint16_t nibble2 = (uint16_t)(output_b & 0xFu);
    const uint16_t nibble3 = (uint16_t)(output_a & 0xFu);
    const uint8_t lrc = pf_lrc((uint8_t)nibble1, (uint8_t)nibble2, (uint8_t)nibble3);
    size_t count = 0;
    pf_emit_start_or_stop(timings, &count);
    pf_emit_bits(timings, &count, nibble1, 4);
    pf_emit_bits(timings, &count, nibble2, 4);
    pf_emit_bits(timings, &count, nibble3, 4);
    pf_emit_bits(timings, &count, lrc, 4);
    pf_emit_start_or_stop(timings, &count);
    *timing_count = count;
}

void pf_build_extended_packet(
    uint8_t channel,
    bool address,
    bool toggle,
    uint8_t function_code,
    uint32_t* timings,
    size_t* timing_count) {
    const uint8_t mode = 0x0;
    const uint16_t nibble1 = (uint16_t)((toggle ? 1u : 0u) << 3) |
                             (uint16_t)((0u) << 2) |
                             (uint16_t)((channel & 0x3u));
    const uint16_t nibble2 = (uint16_t)((address ? 1u : 0u) << 3) |
                             (uint16_t)(mode & 0x7u);
    const uint16_t nibble3 = (uint16_t)(function_code & 0xFu);
    pf_build_packet_from_fields(nibble1, nibble2, nibble3, timings, timing_count);
}

void pf_send_raw_timings(const uint32_t* timings, size_t count) {
    pf_ir_timings = timings;
    pf_ir_timing_count = (uint32_t)count;
    pf_ir_timing_index = 0;
    pf_ir_start_from_mark = true;
    furi_hal_infrared_async_tx_set_data_isr_callback(
        pf_ir_get_data_callback,
        (void*)timings);
    furi_hal_infrared_async_tx_start(PF_IR_CARRIER_FREQUENCY_HZ, PF_IR_DUTY_CYCLE);
    furi_hal_infrared_async_tx_wait_termination();
}
