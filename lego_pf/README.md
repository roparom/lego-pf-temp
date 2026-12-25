# LEGO Power Functions Train Remote

This Flipper Zero FAP implements the first milestone: a four-channel train controller for LEGO Power Functions receivers. It uses Extended-mode commands for Output A rather than absolute PWM commands:

- Up: increment Output A speed by one step, up to `+7`
- Down: decrement Output A speed by one step, down to `-7`
- OK: send Extended-mode brake-then-float for Output A and set the displayed speed to `0`
- Left/Right: change channel; the app remembers each channel's displayed speed
- Back: return to the app menu

The display reports the selected channel and speed, Extended mode, the last command, encoded packet nibbles, LRC, and transmission status. The app sends five matching copies of each command, keeps their toggle bit identical, and applies the v1.20 channel-dependent initial delay and repeat spacing.

## Protocol basis

Implementation values are taken from LEGO Power Functions RC specification v1.20:

- Extended-mode data `0`: brake Output A; `1`: increment Output A; `2`: decrement Output A.
- Default address space and Extended mode are used.
- The packet LRC is `0xF XOR nibble1 XOR nibble2 XOR nibble3`.
- The carrier is 38 kHz. Marks are six carrier cycles; low, high, and start/stop spaces are respectively 10, 21, and 39 cycles.
- The five-message repeat schedule is channel-dependent.

References: [LEGO Power Functions RC v1.20 PDF](https://www.philohome.com/pf/LEGO_Power_Functions_RC_v120.pdf), its [available repository copy](https://github.com/iConor/lego-lirc/blob/master/docs/LEGO_Power_Functions_RC_v120.pdf), and the standard firmware's [infrared HAL header](https://github.com/flipperdevices/flipperzero-firmware/blob/release_0_98/targets/furi_hal_include/furi_hal_infrared.h). The directly linked Philohome PDF could not be fetched in this environment; the repository copy was available and used to cross-check the protocol facts above.

The v1.20 spec defines the relative increment/decrement commands but does not spell out the 8879 train remote's complete signed speed-state transition table. This app assumes one keypress changes the local `-7..+7` state by one and that Output A follows the same relative transition, including crossing zero. Confirm that mapping on the physical receiver before relying on the displayed speed as an absolute reading.

## Build and install

1. Import the `applications/main/lego_pf` folder into FLIDE as a Flipper application, keeping `application.fam` and the C sources together.
2. Select the Flipper Zero/F7 target and build the FAP.
3. Use FLIDE's device install/upload action to install and launch the resulting `lego_pf.fap`.

In a full standard Flipper firmware checkout, the corresponding FBT target is `./fbt fap_lego_pf`.

## Host protocol tests

From the firmware repository root, compile and run the protocol tests without Flipper headers:

```sh
cc -std=c11 -Wall -Wextra -Werror \
  applications/main/lego_pf/lego_pf_packet.c \
  applications/main/lego_pf/lego_pf_controller.c \
  applications/main/lego_pf/tests/protocol_tests.c \
  -o /tmp/lego_pf_protocol_tests
/tmp/lego_pf_protocol_tests
```

## Hardware notes

No receiver acknowledgement is available over this one-way infrared link. The controller's speed and toggle state are local to the running app; they are not read back from a receiver or persisted across app launches. If another remote controls the receiver, or the app is restarted independently of the receiver, the displayed speed or toggle sequence can be out of sync. Validate command behavior with the receiver on the matching channel. Physical hardware testing has not been performed as part of this source change.

The initial release controls only Output A. Dual-output control, other Power Functions modes, and recovery/synchronization UX are intentionally deferred.
