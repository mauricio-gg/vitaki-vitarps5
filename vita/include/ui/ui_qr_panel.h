/**
 * @file ui_qr_panel.h
 * @brief C18 QrPanel: a QR code on a light plate, or the box saying it cannot be drawn (SPEC.md
 * C18)
 *
 * Display-only helper. The modules are encoded by ui_qr and drawn once into one texture when the
 * URL changes, so a frame costs one quad however long the URL is. The texture is allocated at most
 * once for the life of the app and reused. The plate is shrink-wrapped to the code: whole-pixel
 * modules plus UI_QR_QUIET_MODULES of white each side. Nothing may be drawn over the plate.
 * Paper cost: plate 9 + QR 1; box 9 + text 1 when the code cannot be drawn.
 */

#pragma once

#include <stdbool.h>

/** Bytes the stored URL can hold, terminator included: the size of psn_auth's authorize URL. */
#define UI_QR_PANEL_URL_MAX 1536

/** Side of the square the panel owns, in pixels: the real 93 module code at 5 px per module. */
#define UI_QR_BOX 505
/** Modules of white around the code, the QR standard's quiet zone. */
#define UI_QR_QUIET_MODULES 4

/**
 * ui_qr_module_px() - The largest whole number of pixels per module that keeps a QR code of
 * @qr_size modules, with @quiet_modules modules of white on every side, within a square slot of
 * @slot_px pixels.
 * @return pixels per module, or 0 when it does not fit even at 1 px per module (it must be
 *         refused, never drawn clipped)
 */
static inline int ui_qr_module_px(int qr_size, int quiet_modules, int slot_px) {
  if (qr_size <= 0 || quiet_modules < 0 || slot_px <= 0)
    return 0;
  return slot_px / (qr_size + 2 * quiet_modules);
}

/**
 * ui_qr_panel_set_url() - Make @url the text the panel shows as a QR code.
 * @url: The text to encode; NULL or empty clears the panel.
 *
 * Does nothing when @url is the one already set, so it may be called every frame. A new URL is
 * encoded and drawn into the texture; when it cannot be (encoding failed, it does not fit
 * UI_QR_BOX at 1 px per module, no texture) the failure is logged and ui_qr_panel_ready() is false.
 */
void ui_qr_panel_set_url(const char *url);

/** ui_qr_panel_ready() - True when a QR code for the current URL is ready to draw. */
bool ui_qr_panel_ready(void);

/**
 * ui_qr_panel_draw() - Draw the panel with its top-left corner at (@x, @y), UI_QR_BOX square: the
 * QR code, or when it is not ready the box saying it could not be drawn.
 */
void ui_qr_panel_draw(int x, int y);
