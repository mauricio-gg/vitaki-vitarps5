// SPDX-License-Identifier: LicenseRef-AGPL-3.0-only-OpenSSL
// Native unit test for the external pad translation (vita/src/external_pad.c). No VitaSDK.
//
// Build and run from the repo root:
//
//   cc -std=c99 -Wall -Wextra -I vita/include test/external_pad_tests.c vita/src/external_pad.c \
//      -o /tmp/external_pad_tests && /tmp/external_pad_tests

#undef NDEBUG
#include <assert.h>
#include <stdio.h>

#include "external_pad.h"

/* The Vita's layout: the basic shoulder bits are the same bits as L2/R2. */
static const ExternalPadButtons MAP = {
    .l1 = 0x400, .r1 = 0x800, .l2 = 0x100, .r2 = 0x200, .ltrigger = 0x100, .rtrigger = 0x200};

/* Any bit the translation has no business with (cross, on the Vita). */
#define OTHER 0x4000u

/* catches: L2 or R2 reaching the game as L1 or R1 as well, because they share a bit with the
 * basic shoulder buttons. */
static void test_triggers_do_not_press_shoulders(void) {
  const ExternalPadState s = external_pad_normalise(&MAP, MAP.l2 | MAP.r2, 200, 90);
  assert(s.buttons == 0);
  assert(s.l2 == 200);
  assert(s.r2 == 90);
}

/* catches: L1 or R1 being lost, swapped or also pulling a trigger. */
static void test_shoulders_move_to_the_basic_bits_without_triggers(void) {
  const ExternalPadState left = external_pad_normalise(&MAP, MAP.l1, 0, 0);
  assert(left.buttons == MAP.ltrigger);
  assert(left.l2 == 0 && left.r2 == 0);

  const ExternalPadState right = external_pad_normalise(&MAP, MAP.r1, 0, 0);
  assert(right.buttons == MAP.rtrigger);
  assert(right.l2 == 0 && right.r2 == 0);
}

/* catches: a half press being rounded to a full one, or dropped without the button bit, and
 * other buttons being cleared along with the shoulder bits. */
static void test_analog_passes_through_and_other_buttons_stay(void) {
  const ExternalPadState s = external_pad_normalise(&MAP, OTHER | MAP.l1, 1, 128);
  assert(s.buttons == (OTHER | MAP.ltrigger));
  assert(s.l2 == 1);
  assert(s.r2 == 128);
}

/* catches: a pad that reports only the trigger's button bit sending nothing. */
static void test_button_bit_without_analog_is_a_full_press(void) {
  const ExternalPadState s = external_pad_normalise(&MAP, MAP.l2, 0, 0);
  assert(s.l2 == 255);
  assert(s.r2 == 0);
}

int main(void) {
  test_triggers_do_not_press_shoulders();
  test_shoulders_move_to_the_basic_bits_without_triggers();
  test_analog_passes_through_and_other_buttons_stay();
  test_button_bit_without_analog_is_a_full_press();
  printf("external_pad_tests: all passed\n");
  return 0;
}
