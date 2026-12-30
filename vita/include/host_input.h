#pragma once

#include <stdbool.h>

#include "debug_tools.h"

// Input sampling thread priority. Lower priority number = higher scheduling
// priority on Vita, so 96 is below decode/audio/recv (64) and the feedback
// sender (65) in this codebase's priority hierarchy; not pinned to a
// specific USER core.
#define VITA_INPUT_THREAD_PRIORITY 96

/** True on a system that pairs external controllers (PS TV); false on a handheld Vita. */
bool host_input_external_pad_supported(void);

void *host_input_thread_func(void *user);
void host_request_stream_stop_from_input(const char *reason);

/* GH #275: ends the live session as a user stop would, marked as a resync so host_quit.c
 * reconnects at once. Used by the debug widget and by the 1080p decoder-backlog safety net (#473).
 * Returns false (and changes nothing) if there is no session to stop or a stop is already under
 * way. It calls chiaki_session_stop, which takes the session's and the stream connection's state
 * mutexes, so it must never be called with a video lock (`mtx` in video.c) held; the decode thread
 * calls it only after decode_frame_now() has returned. */
bool host_request_stream_resync(void);
