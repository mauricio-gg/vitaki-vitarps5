/**
 * @file ui_profile_login.c
 * @brief The phone login view of the Profile page (see ui_profile_login.h)
 */

#include "ui/ui_profile_login.h"

#include <string.h>
#include <time.h>

#include <psp2/common_dialog.h>
#include <psp2/ime_dialog.h>
#include <vita2d.h>

#include "context.h"
#include "psn_auth.h"
#include "psn_background_refresh.h"
#include "ui/ui_page_frame.h"
#include "ui/ui_qr_panel.h"
#include "ui/ui_settings_actions.h"
#include "ui/ui_shapes.h"
#include "ui/ui_text.h"
#include "ui/ui_text_button.h"
#include "ui/ui_theme.h"
#include "ui/ui_toast.h"
#include "ui/ui_utf16.h"

/* Copy (SPEC 5). The column's text is broken into lines as the mock breaks it; each list ends
 * with NULL. */
static const char TITLE[] = "Sign in to PSN";
static const char *const HEADLINE[] = {"Scan with your phone's", "camera app, not the PS App",
                                       NULL};
static const char *const HEADLINE_FAILED[] = {"Cancel the login and try again", NULL};
static const char *const INTRO[] = {"Sign in on your phone. The page you land on has",
                                    "an address like this:", NULL};
/** A made-up address, in three parts: the middle one is the code the user has to type. */
static const char EXAMPLE_HEAD[] = "\xE2\x80\xA6redirect?code=";
static const char EXAMPLE_CODE[] = "v3.AbC123";
static const char EXAMPLE_TAIL[] = "&cid=\xE2\x80\xA6";
static const char *const AFTER[] = {"Tap the address on your phone to see all of it. Then",
                                    "choose Enter code and type the part after code=,", "up to &.",
                                    NULL};
static const char *const ERROR_FAILED[] = {"That did not work. Sign in again on your phone,",
                                           "then enter the new code.", NULL};
static const char *const ERROR_EMPTY[] = {"Nothing was entered.", NULL};
static const char *const ERROR_KEYBOARD[] = {"Could not open text input", NULL};
static const char BUTTON_ENTER[] = "Enter code";
static const char BUTTON_CANCEL[] = "Cancel login";
static const char KEYBOARD_TITLE[] = "Enter the code or the whole address";
static const char TOAST_COMPLETE[] = "PSN login complete";
static const char TOAST_CANCELED[] = "PSN login canceled";

/** Characters the keyboard returns at most, and bytes of the UTF-8 text made from them. */
#define KEYBOARD_CHARS 1024
#define KEYBOARD_TEXT_MAX 1200

/* ============================================================================
 * State
 * ============================================================================ */

static bool s_was_active = false;
/** The error lines shown above the buttons; NULL when there is none. */
static const char *const *s_error = NULL;

static bool s_keyboard_open = false;
static SceWChar16 s_keyboard_text[KEYBOARD_CHARS];
static SceWChar16 s_keyboard_title[sizeof(KEYBOARD_TITLE)];

/** Set up once the fonts are loaded: the buttons and where the example's parts start. */
static bool s_layout_ready = false;
static int s_code_x = 0;
static int s_code_w = 0;
static int s_tail_x = 0;
static UiTextButton s_btn_enter;
static UiTextButton s_btn_cancel;

bool ui_profile_login_showing(void) {
  return psn_auth_device_login_active();
}

bool ui_profile_login_busy(void) {
  return s_keyboard_open;
}

/* ============================================================================
 * Layout
 * ============================================================================ */

/** Set @btn up as a column-wide button at @y with the glyph of @action before its label. */
static void init_button(UiTextButton *btn, const char *label, uint32_t action, int y) {
  ui_text_button_init(btn, label, UI_LOGIN_COL_X, y);
  ui_text_button_set_width(btn, UI_LOGIN_COL_W);
  btn->glyph = action;
}

/** Measure what depends on the fonts, once. */
static void ensure_layout(void) {
  if (s_layout_ready)
    return;
  init_button(&s_btn_enter, BUTTON_ENTER, UI_BTN_CONFIRM, UI_LOGIN_ENTER_Y);
  init_button(&s_btn_cancel, BUTTON_CANCEL, UI_BTN_CLEAR, UI_LOGIN_CANCEL_Y);
  s_code_x = UI_LOGIN_COL_X + UI_LOGIN_EXAMPLE_PAD + ui_text_face_width(UI_FACE_T16, EXAMPLE_HEAD);
  s_code_w = ui_text_face_width(UI_FACE_T16, EXAMPLE_CODE);
  s_tail_x = s_code_x + s_code_w;
  s_layout_ready = true;
}

/* ============================================================================
 * Actions
 * ============================================================================ */

/** Open the system keyboard for the redirect URL or code. Ignored while it is already open. */
static void open_keyboard(void) {
  if (s_keyboard_open)
    return;
  s_error = NULL;
  memset(s_keyboard_text, 0, sizeof(s_keyboard_text));
  for (size_t i = 0; i < sizeof(KEYBOARD_TITLE); i++)
    s_keyboard_title[i] = (SceWChar16)KEYBOARD_TITLE[i];

  SceImeDialogParam param;
  sceImeDialogParamInit(&param);
  param.supportedLanguages = 0;
  param.languagesForced = SCE_FALSE;
  param.type = SCE_IME_TYPE_URL;
  param.option = 0;
  param.textBoxMode = SCE_IME_DIALOG_TEXTBOX_MODE_WITH_CLEAR;
  param.maxTextLength = KEYBOARD_CHARS - 1;
  param.title = s_keyboard_title;
  param.initialText = NULL;
  param.inputTextBuffer = s_keyboard_text;

  const int ret = sceImeDialogInit(&param);
  if (ret < 0) {
    LOGE("PSN login: the keyboard did not open: 0x%08x", (unsigned int)ret);
    s_error = ERROR_KEYBOARD;
    return;
  }
  s_keyboard_open = true;
}

/** Hand the entered redirect URL or code to psn_auth. A failure keeps the view and says so;
 * psn_auth has logged the reason. */
static void submit_text(const char *text) {
  if (!text[0]) {
    s_error = ERROR_EMPTY;
    return;
  }
  if (!psn_auth_submit_authorization_response(text, (uint64_t)time(NULL))) {
    s_error = ERROR_FAILED;
    return;
  }
  ui_settings_persist_config();
  ui_toast_show(TOAST_COMPLETE, UI_TOAST_OK);
  psn_background_refresh_begin(PSN_REFRESH_LOGIN, NULL);
}

void ui_profile_login_poll(void) {
  if (!s_keyboard_open || sceImeDialogGetStatus() != SCE_COMMON_DIALOG_STATUS_FINISHED)
    return;
  SceImeDialogResult result;
  memset(&result, 0, sizeof(result));
  sceImeDialogGetResult(&result);
  sceImeDialogTerm();
  s_keyboard_open = false;
  if (result.button != SCE_IME_DIALOG_BUTTON_ENTER)
    return;
  char text[KEYBOARD_TEXT_MAX];
  ui_utf16_to_utf8(s_keyboard_text, KEYBOARD_CHARS, text, sizeof(text));
  submit_text(text);
}

static void cancel_login(void) {
  psn_auth_cancel_device_login();
  ui_toast_show(TOAST_CANCELED, UI_TOAST_PLAIN);
}

/* ============================================================================
 * Frame
 * ============================================================================ */

void ui_profile_login_update(void) {
  const bool active = psn_auth_device_login_active();
  if (active && !s_was_active)
    s_error = NULL;
  s_was_active = active;
  ui_qr_panel_set_url(active ? psn_auth_device_verification_url() : NULL);
}

void ui_profile_login_input(const UiInput *in) {
  ensure_layout();
  /* Without a code to scan there is nothing to enter, and Enter code is not there. */
  const bool can_enter = ui_qr_panel_ready();
  const bool enter_tapped =
      can_enter && ui_text_button_input(&s_btn_enter, in) == UI_EVENT_ACTIVATED;
  const bool cancel_tapped = ui_text_button_input(&s_btn_cancel, in) == UI_EVENT_ACTIVATED;

  if (enter_tapped || (can_enter && (in->pressed & UI_BTN_CONFIRM)))
    open_keyboard();
  else if (cancel_tapped || (in->pressed & UI_BTN_CLEAR))
    cancel_login();
}

/** Draw the NULL-terminated @lines of the column in @face, the first line's top at @y. */
static void draw_lines(const char *const *lines, UiFace face, int y, int line_h, uint32_t color) {
  for (int i = 0; lines[i]; i++)
    ui_text_draw_face_centered_v(face, UI_LOGIN_COL_X, y + i * line_h, line_h, color, lines[i]);
}

/** Draw the example address in its box, the code standing out and underlined. */
static void draw_example(void) {
  const UiRect box = {UI_LOGIN_COL_X, UI_LOGIN_EXAMPLE_Y, UI_LOGIN_COL_W, UI_LOGIN_EXAMPLE_H};
  ui_shape9_draw(UI_SHAPE9_SM, box, UI_PANEL);
  ui_text_draw_face_centered_v(UI_FACE_T16, UI_LOGIN_COL_X + UI_LOGIN_EXAMPLE_PAD, box.y, box.h,
                               UI_TEXT_3, EXAMPLE_HEAD);
  ui_text_draw_face_centered_v(UI_FACE_T16, s_code_x, box.y, box.h, UI_TEXT, EXAMPLE_CODE);
  ui_text_draw_face_centered_v(UI_FACE_T16, s_tail_x, box.y, box.h, UI_TEXT_3, EXAMPLE_TAIL);
  vita2d_draw_rectangle((float)s_code_x, (float)(box.y + UI_LOGIN_UNDERLINE_Y), (float)s_code_w,
                        (float)UI_LW2, UI_TEXT);
}

void ui_profile_login_draw(void) {
  ensure_layout();
  const bool can_enter = ui_qr_panel_ready();
  ui_page_frame_wash_draw();
  ui_qr_panel_draw(UI_LOGIN_QR_X, UI_LOGIN_TOP_Y);
  ui_text_draw_face_centered_v(UI_FACE_T16, UI_LOGIN_COL_X, UI_LOGIN_TOP_Y, UI_T16_LINE, UI_TEXT_3,
                               TITLE);
  draw_lines(can_enter ? HEADLINE : HEADLINE_FAILED, UI_FACE_T28, UI_LOGIN_HEADLINE_Y, UI_T28_LINE,
             UI_TEXT);
  if (can_enter) {
    draw_lines(INTRO, UI_FACE_T16, UI_LOGIN_INTRO_Y, UI_T16_LINE, UI_TEXT_2);
    draw_example();
    draw_lines(AFTER, UI_FACE_T16, UI_LOGIN_AFTER_Y, UI_T16_LINE, UI_TEXT_2);
    if (s_error)
      draw_lines(s_error, UI_FACE_T16, UI_LOGIN_ERROR_Y, UI_T16_LINE, UI_ERR);
    ui_text_button_draw(&s_btn_enter);
  }
  ui_text_button_draw(&s_btn_cancel);
}
