// SPDX-License-Identifier: LicenseRef-AGPL-3.0-only-OpenSSL
/**
 * @file external_pad.h
 * @brief Turns an external pad's extended button bits into the input thread's layout (GH #479)
 *
 * The extended controller read of a DualShock 3 or 4 reports L1/R1 on their own bits and L2/R2 on
 * the bits the basic read uses for the shoulder buttons. The input thread, the combos and the
 * controller mapping all expect the basic layout, where the shoulder buttons sit on the trigger
 * bits, so L1/R1 are moved there and L2/R2 are returned separately as analog values.
 *
 * The caller passes its own button bit masks, so this file has no SDK types and is checked
 * natively (test/external_pad_tests.c).
 */

#pragma once

#include <stdint.h>

/** The platform's bit for each button that is translated. */
typedef struct external_pad_buttons_t {
  unsigned l1, r1, l2, r2;     /**< Bits as the extended read reports them. */
  unsigned ltrigger, rtrigger; /**< The basic layout's shoulder bits; may equal l2 and r2. */
} ExternalPadButtons;

/** One pass of an external pad in the input thread's layout. */
typedef struct external_pad_state_t {
  unsigned buttons; /**< L1/R1 on ltrigger/rtrigger, no L2/R2 bits, the rest unchanged. */
  uint8_t l2;       /**< 0 (released) to 255 (fully pressed). */
  uint8_t r2;
} ExternalPadState;

/**
 * external_pad_normalise() - Translate one extended read.
 * @map: The platform's button bits.
 * @buttons: Buttons of the extended read.
 * @analog_l2: Analog L2 of the extended read, 0-255.
 * @analog_r2: Analog R2 of the extended read, 0-255.
 *
 * A trigger whose button bit is set while its analog value is 0 counts as fully pressed, so a pad
 * that only reports the button still works.
 *
 * Return: The buttons and triggers in the input thread's layout.
 */
ExternalPadState external_pad_normalise(const ExternalPadButtons *map, unsigned buttons,
                                        uint8_t analog_l2, uint8_t analog_r2);
