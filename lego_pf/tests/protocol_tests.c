#ifndef PF_PROTOCOL_TEST
typedef char PfProtocolTestsAreHostOnly;
#else

#ifdef NDEBUG
#undef NDEBUG
#endif

#include "../lego_pf_controller.h"
#include "../lego_pf_packet.h"

#include <assert.h>
#include <stdio.h>

static uint16_t packet_word(const PfPacket* packet) {
    return (uint16_t)((packet->nibbles[0] << 12) | (packet->nibbles[1] << 8) |
                      (packet->nibbles[2] << 4) | packet->nibbles[3]);
}

static uint64_t sum_timings(const PfTransmission* transmission, size_t first, size_t last) {
    uint64_t total = 0;
    for(size_t i = first; i <= last; i++) {
        total += transmission->timings[i];
    }
    return total;
}

static void test_extended_packet_vectors(void) {
    PfPacket packet;

    assert(pf_build_extended_packet(0, false, PfCommandIncrement, &packet));
    assert(packet_word(&packet) == 0x001E);
    assert(packet.nibbles[3] == (0xFu ^ packet.nibbles[0] ^ packet.nibbles[1] ^
                                 packet.nibbles[2]));

    assert(pf_build_extended_packet(0, true, PfCommandIncrement, &packet));
    assert(packet_word(&packet) == 0x8016);

    assert(pf_build_extended_packet(1, false, PfCommandIncrement, &packet));
    assert(packet_word(&packet) == 0x101F);

    assert(pf_build_extended_packet(2, true, PfCommandDecrement, &packet));
    assert(packet_word(&packet) == 0xA027);

    assert(pf_build_extended_packet(3, false, PfCommandBrake, &packet));
    assert(packet_word(&packet) == 0x300C);
}

static void test_packet_timings_and_invalid_arguments(void) {
    PfPacket packet;
    assert(pf_build_extended_packet(0, false, PfCommandIncrement, &packet));
    assert(packet.timings[0] == PF_IR_BIT_MARK_US);
    assert(packet.timings[1] == PF_IR_START_STOP_SPACE_US);
    assert(packet.timings[PF_PACKET_TIMING_COUNT - 2] == PF_IR_BIT_MARK_US);
    assert(packet.timings[PF_PACKET_TIMING_COUNT - 1] == PF_IR_START_STOP_SPACE_US);
    for(size_t i = 2; i < PF_PACKET_TIMING_COUNT - 2; i += 2) {
        assert(packet.timings[i] == PF_IR_BIT_MARK_US);
        assert(
            packet.timings[i + 1] == PF_IR_LOW_SPACE_US ||
            packet.timings[i + 1] == PF_IR_HIGH_SPACE_US);
    }

    assert(!pf_build_extended_packet(PF_CHANNEL_COUNT, false, PfCommandBrake, &packet));
    assert(!pf_build_extended_packet(0, false, (PfCommand)-1, &packet));
    assert(!pf_build_extended_packet(0, false, PfCommandBrake, NULL));
}

static void test_channel_repeat_schedule(void) {
    PfPacket packet;
    PfTransmission transmission;
    for(uint8_t channel = 0; channel < PF_CHANNEL_COUNT; channel++) {
        assert(pf_build_extended_packet(channel, false, PfCommandIncrement, &packet));
        assert(pf_build_train_transmission(channel, &packet, &transmission));

        const uint32_t initial_delay_us = (3u - channel) * 16000u;
        const size_t first_packet = initial_delay_us == 0 ? 0 : 1;
        assert(transmission.start_from_mark == (initial_delay_us == 0));
        assert(transmission.timing_count == PF_PACKET_TIMING_COUNT * PF_REPEAT_COUNT +
                                                   (initial_delay_us == 0 ? 0 : 1));
        if(initial_delay_us == 0) {
            assert(transmission.timings[0] == PF_IR_BIT_MARK_US);
        } else {
            assert(transmission.timings[0] == initial_delay_us);
        }

        for(size_t repeat = 0; repeat + 1 < PF_REPEAT_COUNT; repeat++) {
            const size_t packet_start = first_packet + repeat * PF_PACKET_TIMING_COUNT;
            const uint32_t expected_interval =
                (repeat < 2 ? 5u : 6u + (2u * (channel + 1u))) * 16000u;
            assert(sum_timings(
                       &transmission,
                       packet_start,
                       packet_start + PF_PACKET_TIMING_COUNT - 1) == expected_interval);
        }
    }

    assert(!pf_build_train_transmission(PF_CHANNEL_COUNT, &packet, &transmission));
    assert(!pf_build_train_transmission(0, &packet, NULL));
}

static void test_controller_state(void) {
    PfController controller;
    pf_controller_init(&controller);
    assert(pf_controller_get_speed(&controller) == 0);

    for(uint8_t i = 0; i < 7; i++) {
        assert(pf_controller_increase_speed(&controller));
    }
    assert(pf_controller_get_speed(&controller) == 7);
    assert(!pf_controller_increase_speed(&controller));

    pf_controller_next_channel(&controller);
    assert(controller.active_channel == 1);
    assert(pf_controller_get_speed(&controller) == 0);
    assert(pf_controller_increase_speed(&controller));
    pf_controller_previous_channel(&controller);
    assert(pf_controller_get_speed(&controller) == 7);
    pf_controller_stop(&controller);
    assert(pf_controller_get_speed(&controller) == 0);

    for(uint8_t i = 0; i < 7; i++) {
        assert(pf_controller_decrease_speed(&controller));
    }
    assert(pf_controller_get_speed(&controller) == -7);
    assert(!pf_controller_decrease_speed(&controller));

    assert(!pf_controller_next_toggle(&controller));
    assert(pf_controller_next_toggle(&controller));
    assert(!pf_controller_next_toggle(&controller));
}

int main(void) {
    test_extended_packet_vectors();
    test_packet_timings_and_invalid_arguments();
    test_channel_repeat_schedule();
    test_controller_state();
    puts("LEGO PF protocol tests passed");
    return 0;
}

#endif
