// SPDX-License-Identifier: LicenseRef-AGPL-3.0-only-OpenSSL

#include "external_pad.h"

#include <stdbool.h>

/* The analog value, or a full press when only the digital bit reports the trigger. */
static uint8_t trigger_value(uint8_t analog, bool pressed) {
  if (analog == 0 && pressed)
    return UINT8_MAX;
  return analog;
}

ExternalPadState external_pad_normalise(const ExternalPadButtons *map, unsigned buttons,
                                        uint8_t analog_l2, uint8_t analog_r2) {
  ExternalPadState state = {
      .l2 = trigger_value(analog_l2, (buttons & map->l2) != 0),
      .r2 = trigger_value(analog_r2, (buttons & map->r2) != 0),
  };

  /* L2/R2 share their bits with the basic shoulder buttons, so clear before setting L1/R1. */
  state.buttons =
      buttons & ~(map->l1 | map->r1 | map->l2 | map->r2 | map->ltrigger | map->rtrigger);
  if (buttons & map->l1)
    state.buttons |= map->ltrigger;
  if (buttons & map->r1)
    state.buttons |= map->rtrigger;
  return state;
}
