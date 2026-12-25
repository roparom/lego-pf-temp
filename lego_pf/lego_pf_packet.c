#include "lego_pf_packet.h"

#include <limits.h>

#define PF_MAX_MESSAGE_US 16000u

static void pf_emit_bit(uint32_t* timings, size_t* count, bool value) {
    timings[(*count)++] = PF_IR_BIT_MARK_US;
    timings[(*count)++] = value ? PF_IR_HIGH_SPACE_US : PF_IR_LOW_SPACE_US;
}

static void pf_emit_bits(uint32_t* timings, size_t* count, uint8_t value, uint8_t bit_count) {
    for(int8_t bit = (int8_t)bit_count - 1; bit >= 0; bit--) {
        pf_emit_bit(timings, count, ((value >> bit) & 1u) != 0);
    }
}

bool pf_build_extended_packet(uint8_t channel, bool toggle, PfCommand command, PfPacket* packet) {
    if(!packet || channel >= PF_CHANNEL_COUNT || command < PfCommandBrake ||
       command > PfCommandDecrement) {
        return false;
    }

    packet->nibbles[0] = (uint8_t)((toggle ? 0x8u : 0u) | channel);
    packet->nibbles[1] = 0;
    packet->nibbles[2] = (uint8_t)command;
    packet->nibbles[3] =
        (uint8_t)(0xFu ^ packet->nibbles[0] ^ packet->nibbles[1] ^ packet->nibbles[2]);

    size_t count = 0;
    packet->timings[count++] = PF_IR_BIT_MARK_US;
    packet->timings[count++] = PF_IR_START_STOP_SPACE_US;
    for(size_t nibble = 0; nibble < 4; nibble++) {
        pf_emit_bits(packet->timings, &count, packet->nibbles[nibble], 4);
    }
    packet->timings[count++] = PF_IR_BIT_MARK_US;
    packet->timings[count++] = PF_IR_START_STOP_SPACE_US;
    return count == PF_PACKET_TIMING_COUNT;
}

bool pf_build_train_transmission(
    uint8_t channel,
    const PfPacket* packet,
    PfTransmission* transmission) {
    if(!packet || !transmission || channel >= PF_CHANNEL_COUNT) {
        return false;
    }

    uint32_t frame_prefix_us = 0;
    for(size_t i = 0; i < PF_PACKET_TIMING_COUNT - 1; i++) {
        if(packet->timings[i] > UINT32_MAX - frame_prefix_us) {
            return false;
        }
        frame_prefix_us += packet->timings[i];
    }

    const uint32_t initial_delay_us = (3u - channel) * PF_MAX_MESSAGE_US;
    transmission->start_from_mark = initial_delay_us == 0;
    transmission->timing_count = 0;
    if(initial_delay_us != 0) {
        transmission->timings[transmission->timing_count++] = initial_delay_us;
    }

    for(size_t repeat = 0; repeat < PF_REPEAT_COUNT; repeat++) {
        for(size_t i = 0; i < PF_PACKET_TIMING_COUNT; i++) {
            uint32_t duration = packet->timings[i];
            if(i == PF_PACKET_TIMING_COUNT - 1 && repeat + 1 < PF_REPEAT_COUNT) {
                const uint32_t interval_us =
                    (repeat < 2 ? 5u : 6u + (2u * (channel + 1u))) * PF_MAX_MESSAGE_US;
                if(interval_us <= frame_prefix_us) {
                    return false;
                }
                duration = interval_us - frame_prefix_us;
            }
            transmission->timings[transmission->timing_count++] = duration;
        }
    }

    return true;
}
