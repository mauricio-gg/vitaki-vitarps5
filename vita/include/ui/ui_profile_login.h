/**
 * @file ui_profile_login.h
 * @brief The phone login view of the Profile page (SPEC.md 3.7, C18, C22)
 *
 * While a PSN phone login runs, opening the PlayStation Network group shows this full-screen view
 * instead of the page: a QR code to scan at the left, and beside it the instructions and two
 * buttons. Nothing of the page is drawn or takes input with it. Confirm enters the code and Square
 * cancels the login; the buttons are touch targets for the same, so no control takes the
 * controller focus. Cancel (leave with the login waiting) belongs to the page. Errors are shown
 * above the buttons, and no toast may be drawn over the view. The login itself is psn_auth's.
 *
 * Frame order for the Profile page: ui_profile_login_poll() first; while
 * ui_profile_login_busy() the page ignores input; then ui_profile_login_input() when the view
 * showed at the start of the frame; then ui_profile_login_update(), so a login started by this
 * frame's input has its QR code; then ui_profile_login_draw() when the view shows.
 */

#pragma once

#include <stdbool.h>

#include "ui/ui_component.h"

/** ui_profile_login_showing() - True while a phone login is active. */
bool ui_profile_login_showing(void);

/** ui_profile_login_busy() - True while the system keyboard is open. */
bool ui_profile_login_busy(void);

/**
 * ui_profile_login_poll() - Finish the keyboard when the user has closed it: submit the text,
 * then on success save the config, refresh the internet consoles and toast; otherwise keep the
 * error for the view. Call every frame the page runs.
 */
void ui_profile_login_poll(void);

/**
 * ui_profile_login_update() - Follow the login: forget the last error when a login starts and
 * keep the QR code on the current authorize URL. Call every frame the page runs.
 */
void ui_profile_login_update(void);

/** ui_profile_login_input() - Act on @in while the view shows (see the file comment). */
void ui_profile_login_input(const UiInput *in);

/** ui_profile_login_draw() - Draw the view, page wash included, over the background. */
void ui_profile_login_draw(void);
