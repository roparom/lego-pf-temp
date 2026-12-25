#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define PF_CHANNEL_COUNT 4u
#define PF_PACKET_TIMING_COUNT 36u
#define PF_REPEAT_COUNT 5u
#define PF_TRANSMISSION_MAX_TIMINGS (PF_PACKET_TIMING_COUNT * PF_REPEAT_COUNT + 1u)

#define PF_IR_CARRIER_FREQUENCY_HZ 38000u
#define PF_IR_DUTY_CYCLE 0.33f
#define PF_IR_BIT_MARK_US 158u
#define PF_IR_LOW_SPACE_US 263u
#define PF_IR_HIGH_SPACE_US 553u
#define PF_IR_START_STOP_SPACE_US 1026u

typedef enum {
    PfCommandBrake = 0,
    PfCommandIncrement = 1,
    PfCommandDecrement = 2,
} PfCommand;

typedef struct {
    uint8_t nibbles[4];
    uint32_t timings[PF_PACKET_TIMING_COUNT];
} PfPacket;

typedef struct {
    uint32_t timings[PF_TRANSMISSION_MAX_TIMINGS];
    size_t timing_count;
    bool start_from_mark;
} PfTransmission;

bool pf_build_extended_packet(uint8_t channel, bool toggle, PfCommand command, PfPacket* packet);
bool pf_build_train_transmission(
    uint8_t channel,
    const PfPacket* packet,
    PfTransmission* transmission);
