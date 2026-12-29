# This file works two ways: included from the root CMakeLists.txt (the Vita cross-compile run by
# ./tools/build.sh test) and configured on its own (the native run, ./tools/native_tests.sh).
# Repo-root paths therefore go through VITARPS5_ROOT, never CMAKE_SOURCE_DIR.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    cmake_minimum_required(VERSION 3.13)
    project(vitarps5_native_tests C)
    enable_testing()
endif()
set(VITARPS5_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/..)

# Test files (besides config_vita_tests.c) and the app/lib sources they exercise, shared by every
# target that runs config.c.
set(VITARPS5_CONFIG_SUPPORT_TESTS
    token_crypto_tests.c
    packet_path_tests.c
    json_escape_tests.c
)
set(VITARPS5_CONFIG_SOURCES
    ../vita/src/config.c
    ../vita/src/config_writer.c
    ../vita/src/config_migration.c
    ../vita/src/config_values.c
    ../vita/src/latency_policy.c
    ../vita/src/config_hosts.c
    ../vita/src/room_icons.c
    ../vita/src/psn_account_id.c
    ../vita/src/json_string.c
    ../vita/src/token_crypto.c
    ../vita/third_party/tomlc99/toml.c
    ../lib/src/reorderqueue.c
    ../lib/src/videoreceiver_gap.c
    ../lib/src/base64.c
    ../lib/src/packetstats.c
    ../lib/src/thread.c
    ../lib/src/time.c
)

# forced_logging_tests.c is config_vita_tests.c's stubs plus one test, built with
# VITARPS5_FORCE_LOGGING=1 (the beta profile) so config.c's forced-logging path is exercised. It
# has its own main(); the rest of the config suite runs in vitarps5_tests.
add_executable(vitarps5_tests config_vita_tests.c ${VITARPS5_CONFIG_SUPPORT_TESTS} ${VITARPS5_CONFIG_SOURCES})
add_executable(forced_logging_tests forced_logging_tests.c ${VITARPS5_CONFIG_SUPPORT_TESTS} ${VITARPS5_CONFIG_SOURCES})
set(VITARPS5_CONFIG_TARGETS vitarps5_tests forced_logging_tests)

# token_crypto.c uses OpenSSL EVP (AES-256-GCM, SHA-256, RAND_bytes).
# On the host build OpenSSL is always available through chiaki-lib's dependency.
find_package(OpenSSL REQUIRED)

# packetstats.c needs chiaki_mutex_* from thread.c, whose non-Vita/Switch/Windows
# path uses pthread. Link Threads explicitly for portability, even though it's
# already available implicitly via libSystem on this Darwin host.
find_package(Threads REQUIRED)

foreach(config_target ${VITARPS5_CONFIG_TARGETS})
    target_include_directories(${config_target} PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/stubs
        ${VITARPS5_ROOT}/vita/include
        ${VITARPS5_ROOT}/vita/third_party
        ${VITARPS5_ROOT}/lib/include
        ${VITARPS5_ROOT}/lib/src
    )

    # config_values.c includes the VitaSDK header <psp2/registrymgr.h>. A native build has no
    # VitaSDK, so it gets a stand-in. The Vita cross-compile must keep using the real header, so
    # the stand-in directory is added only when not cross-compiling.
    if(NOT CMAKE_CROSSCOMPILING)
        target_include_directories(${config_target} PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/stubs/native
        )
    endif()

    # Each target writes its own config file so parallel ctest runs cannot clash.
    target_compile_definitions(${config_target} PRIVATE
        CFG_FILENAME="${CMAKE_CURRENT_BINARY_DIR}/${config_target}.toml"
        VITARPS5_TEST_BUILD=1
    )

    target_link_libraries(${config_target} OpenSSL::Crypto Threads::Threads)
endforeach()

target_compile_definitions(forced_logging_tests PRIVATE VITARPS5_FORCE_LOGGING=1)

add_test(NAME vitarps5_config_tests COMMAND vitarps5_tests)
add_test(NAME vitarps5_forced_logging_tests COMMAND forced_logging_tests)

# bitstream_sps_tests.c has its own main() and #includes lib/src/bitstream.c
# directly (with a local chiaki_log() stub), so it is a standalone binary
# rather than another source file folded into vitarps5_tests above.
#
# NOTE: this project's Vita test harness (./tools/build.sh test) configures
# with the arm-vita-eabi toolchain but only ever runs `make vitarps5_tests`,
# so it cross-compiles that target (verifying it stays buildable) without
# executing it -- arm-vita-eabi ELFs can't run on the host. Every test in this
# file is built and run natively by ./tools/native_tests.sh.
add_executable(bitstream_sps_tests bitstream_sps_tests.c)

target_include_directories(bitstream_sps_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/stubs
    ${VITARPS5_ROOT}/lib/include
    ${VITARPS5_ROOT}/lib/src
)

add_test(NAME vitarps5_bitstream_sps_tests COMMAND bitstream_sps_tests)

# ui_chrome_layout_tests.c checks the pure hint-row collapse and banner ellipsis rules.
# Standalone binary with its own main(); run natively (see the file header).
add_executable(ui_chrome_layout_tests
    ui_chrome_layout_tests.c
    ../vita/src/ui/ui_chrome_layout.c
)

target_include_directories(ui_chrome_layout_tests PRIVATE
    ${VITARPS5_ROOT}/vita/include
)

add_test(NAME vitarps5_ui_chrome_layout_tests COMMAND ui_chrome_layout_tests)

# ui_detail_tests.c has its own main() and tests the pure XMB helpers (status-message word wrap,
# ease-out curve). Like bitstream_sps_tests it is cross-compiled but never run by
# ./tools/build.sh test; the native command is at the top of the file.
add_executable(ui_detail_tests ui_detail_tests.c ../vita/src/ui/ui_text_wrap.c)

target_include_directories(ui_detail_tests PRIVATE
    ${VITARPS5_ROOT}/vita/include
)

add_test(NAME vitarps5_ui_detail_tests COMMAND ui_detail_tests)

# ui_zone_select_tests.c has its own main() and tests the pure ZoneGrid selection rules (cell from
# point, finger-paint backtrack). Cross-compiled but never run by ./tools/build.sh test; the native
# command is at the top of the file.
add_executable(ui_zone_select_tests ui_zone_select_tests.c ../vita/src/ui/ui_zone_select.c)

target_include_directories(ui_zone_select_tests PRIVATE
    ${VITARPS5_ROOT}/vita/include
)

add_test(NAME vitarps5_ui_zone_select_tests COMMAND ui_zone_select_tests)

# ui_connecting_flow_tests.c has its own main() and tests the pure Connecting screen rules (flow,
# steps, title). Cross-compiled but never run by ./tools/build.sh test; the native command is at
# the top of the file.
add_executable(ui_connecting_flow_tests
    ui_connecting_flow_tests.c
    ../vita/src/ui/ui_connecting_flow.c
)

target_include_directories(ui_connecting_flow_tests PRIVATE
    ${VITARPS5_ROOT}/vita/include
)

add_test(NAME vitarps5_ui_connecting_flow_tests COMMAND ui_connecting_flow_tests)

# ui_console_status_tests.c checks the pure Error / Retrying message classification and the
# row status precedence. Standalone binary with its own main(); run natively (see the file header).
add_executable(ui_console_status_tests
    ui_console_status_tests.c
    ../vita/src/ui/ui_console_status.c
    ../vita/src/ip_address.c
)

target_include_directories(ui_console_status_tests PRIVATE
    ${VITARPS5_ROOT}/vita/include
)

add_test(NAME vitarps5_ui_console_status_tests COMMAND ui_console_status_tests)

# pairing_result_tests.c checks the pairing result decision and the result popup copy.
# Standalone binary with its own main(); run natively (see the file header).
add_executable(pairing_result_tests
    pairing_result_tests.c
    ../vita/src/host_registration_result.c
    ../vita/src/ui/ui_result_copy.c
    ../vita/src/psn_account_id.c
    ../lib/src/base64.c
)

target_include_directories(pairing_result_tests PRIVATE
    ${VITARPS5_ROOT}/vita/include
    ${VITARPS5_ROOT}/lib/include
)

add_test(NAME vitarps5_pairing_result_tests COMMAND pairing_result_tests)

# pin_digits_tests.c checks the pure PIN rules (digit stepping, full check, value with leading
# zeros). Standalone binary with its own main(); run natively (see the file header).
add_executable(pin_digits_tests
    pin_digits_tests.c
    ../vita/src/ui/ui_pin_digits.c
)

target_include_directories(pin_digits_tests PRIVATE
    ${VITARPS5_ROOT}/vita/include
)

add_test(NAME vitarps5_pin_digits_tests COMMAND pin_digits_tests)

# ui_console_rows_tests.c checks the pure Consoles list rules (Filter row, row-to-console
# mapping, focus, filter match). Standalone binary with its own main(); run natively (see the
# file header).
add_executable(ui_console_rows_tests
    ui_console_rows_tests.c
    ../vita/src/ui/ui_console_rows.c
)

target_include_directories(ui_console_rows_tests PRIVATE
    ${VITARPS5_ROOT}/vita/include
)

add_test(NAME vitarps5_ui_console_rows_tests COMMAND ui_console_rows_tests)

# ip_address_tests.c checks the typed-IP check used by Pair new device > Enter IP address.
# Standalone binary with its own main(); run natively (see the file header).
add_executable(ip_address_tests
    ip_address_tests.c
    ../vita/src/ip_address.c
)

target_include_directories(ip_address_tests PRIVATE
    ${VITARPS5_ROOT}/vita/include
)

add_test(NAME vitarps5_ip_address_tests COMMAND ip_address_tests)

# ui_controller_rules_tests.c checks the pure Controller page rules (what touching a zone does,
# the whole-side value or Mixed, assignments) against the real first-run seeds of controller.c.
# Standalone binary with its own main(); run natively (see the file header).
add_executable(ui_controller_rules_tests
    ui_controller_rules_tests.c
    ../vita/src/ui/ui_controller_rules.c
    ../vita/src/controller.c
)

target_include_directories(ui_controller_rules_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/stubs
    ${VITARPS5_ROOT}/vita/include
    ${VITARPS5_ROOT}/lib/include
)

add_test(NAME vitarps5_ui_controller_rules_tests COMMAND ui_controller_rules_tests)

# ui_downsample_tests.c checks the pure 2 x 2 pixel averaging behind the popup background freeze.
# Standalone binary with its own main(); run natively (see the file header).
add_executable(ui_downsample_tests
    ui_downsample_tests.c
    ../vita/src/ui/ui_downsample.c
)

target_include_directories(ui_downsample_tests PRIVATE
    ${VITARPS5_ROOT}/vita/include
)

add_test(NAME vitarps5_ui_downsample_tests COMMAND ui_downsample_tests)

# ui_stream_stats_tests.c checks the FPS value rule of the stream stats panel.
# Standalone binary with its own main(); run natively (see the file header).
add_executable(ui_stream_stats_tests
    ui_stream_stats_tests.c
    ../vita/src/ui/ui_stream_stats.c
)

target_include_directories(ui_stream_stats_tests PRIVATE
    ${VITARPS5_ROOT}/vita/include
)

add_test(NAME vitarps5_ui_stream_stats_tests COMMAND ui_stream_stats_tests)

# ui_wifi_level_tests.c checks the top bar Wi-Fi bar level rule (thresholds and hysteresis, GH #428).
# Standalone binary with its own main(); run natively (see the file header).
add_executable(ui_wifi_level_tests
    ui_wifi_level_tests.c
    ../vita/src/ui/ui_wifi_level.c
)

target_include_directories(ui_wifi_level_tests PRIVATE
    ${VITARPS5_ROOT}/vita/include
)

add_test(NAME vitarps5_ui_wifi_level_tests COMMAND ui_wifi_level_tests)

# ui_login_tests.c has its own main() and tests the phone login helpers (QR module size, keyboard
# text conversion). Cross-compiled but never run by ./tools/build.sh test; the native command is at
# the top of the file.
add_executable(ui_login_tests ui_login_tests.c ../vita/src/ui/ui_utf16.c)

target_include_directories(ui_login_tests PRIVATE
    ${VITARPS5_ROOT}/vita/include
)

add_test(NAME vitarps5_ui_login_tests COMMAND ui_login_tests)

# ui_gesture_tests.c has its own main() and tests the pure tap / long-press / swipe rules.
# Cross-compiled but never run by ./tools/build.sh test; the native command is at the top of the file.
add_executable(ui_gesture_tests ui_gesture_tests.c ../vita/src/ui/ui_gesture.c)

target_include_directories(ui_gesture_tests PRIVATE
    ${VITARPS5_ROOT}/vita/include
)

add_test(NAME vitarps5_ui_gesture_tests COMMAND ui_gesture_tests)

# psn_auth_rules_tests.c has its own main() and tests the pure PSN auth decision rules (refresh
# refused during a phone login, errors keep a login pending, a rejected refresh token is not
# retried). Cross-compiled but never run by ./tools/build.sh test; the native command is at the
# top of the file.
add_executable(psn_auth_rules_tests psn_auth_rules_tests.c ../vita/src/psn_auth_rules.c)

target_include_directories(psn_auth_rules_tests PRIVATE
    ${VITARPS5_ROOT}/vita/include
)

add_test(NAME vitarps5_psn_auth_rules_tests COMMAND psn_auth_rules_tests)

# latency_policy_tests.c has its own main() and tests the Latency Mode start-bitrate ladder, the PSN
# cap and the one-time Max migration (GH #420). Cross-compiled but never run by
# ./tools/build.sh test; the native command is at the top of the file.
add_executable(latency_policy_tests latency_policy_tests.c ../vita/src/latency_policy.c)

target_include_directories(latency_policy_tests PRIVATE
    ${VITARPS5_ROOT}/vita/include
)

add_test(NAME vitarps5_latency_policy_tests COMMAND latency_policy_tests)

# redact_tests.c has its own main() and tests lib/src/redact.c and the redacted hexdump (credentials in log output keep
# only their first 4 characters, GH #361). ./tools/build.sh test neither builds nor runs it; the
# native cc command at the top of redact_tests.c is how it is run.
add_executable(redact_tests redact_tests.c ../lib/src/redact.c ../lib/src/log.c)

target_include_directories(redact_tests PRIVATE
    ${VITARPS5_ROOT}/lib/include
)

add_test(NAME vitarps5_redact_tests COMMAND redact_tests)

# ui_splash_particles_tests.c checks the splash particle sampler: targets only on bright opaque
# logo pixels, the row stride, the output capacity. Standalone binary with its own main(); run
# natively (see the file header).
add_executable(ui_splash_particles_tests
    ui_splash_particles_tests.c
    ../vita/src/ui/ui_splash_particles.c
)

target_include_directories(ui_splash_particles_tests PRIVATE
    ${VITARPS5_ROOT}/vita/include
)

target_link_libraries(ui_splash_particles_tests m)

add_test(NAME vitarps5_ui_splash_particles_tests COMMAND ui_splash_particles_tests)

# ui_splash_timeline_tests.c checks the splash timeline maths: when the dissolve starts, when Home
# may take input, what a skip may do. Standalone binary with its own main(); run natively.
add_executable(ui_splash_timeline_tests
    ui_splash_timeline_tests.c
    ../vita/src/ui/ui_splash_timeline.c
    ../vita/src/ui/ui_splash_particles.c
)

target_include_directories(ui_splash_timeline_tests PRIVATE
    ${VITARPS5_ROOT}/vita/include
)

target_link_libraries(ui_splash_timeline_tests m)

add_test(NAME vitarps5_ui_splash_timeline_tests COMMAND ui_splash_timeline_tests)

# config_writer_tests.c checks the config writer's ordering and its failure reporting. Standalone
# binary with its own main(); run natively (see the file header).
add_executable(config_writer_tests
    config_writer_tests.c
    ../vita/src/config_writer.c
    ../lib/src/thread.c
    ../lib/src/time.c
)

target_include_directories(config_writer_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/stubs
    ${VITARPS5_ROOT}/vita/include
    ${VITARPS5_ROOT}/lib/include
    ${VITARPS5_ROOT}/lib/src
)

target_compile_definitions(config_writer_tests PRIVATE
    CFG_FILENAME="${CMAKE_CURRENT_BINARY_DIR}/config_writer_test.toml"
)

target_link_libraries(config_writer_tests Threads::Threads)

add_test(NAME vitarps5_config_writer_tests COMMAND config_writer_tests)

# press_meter_tests.c checks the pure press-to-picture jump detector behind the PIPE/PRESS log line
# (#413). Standalone binary with its own main(); run natively (see the file header).
add_executable(press_meter_tests
    press_meter_tests.c
    ../vita/src/press_meter.c
)

target_include_directories(press_meter_tests PRIVATE
    ${VITARPS5_ROOT}/vita/include
)

add_test(NAME vitarps5_press_meter_tests COMMAND press_meter_tests)

# audio_queue_tests.c checks the pure audio hand-off queue and its catch-up rule (#416).
# Standalone binary with its own main(); run natively (see the file header).
add_executable(audio_queue_tests
    audio_queue_tests.c
    ../vita/src/audio_queue.c
)

target_include_directories(audio_queue_tests PRIVATE
    ${VITARPS5_ROOT}/vita/include
)

add_test(NAME vitarps5_audio_queue_tests COMMAND audio_queue_tests)

# takion_probe_tests.c checks the window arithmetic (signed unaccounted remainder, averages, time
# buckets) behind PIPE/RECVTIME and PIPE/SOCKQ (#413). Header-only helper, standalone binary with
# its own main(); run natively (see the file header).
add_executable(takion_probe_tests
    takion_probe_tests.c
)

target_include_directories(takion_probe_tests PRIVATE
    ${VITARPS5_ROOT}/lib/include
)

add_test(NAME vitarps5_takion_probe_tests COMMAND takion_probe_tests)

# sps_probe_tests.c checks the pure SPS detector and repeat counter behind the PIPE/SPS log lines
# (#413). Standalone binary with its own main(); run natively (see the file header).
add_executable(sps_probe_tests
    sps_probe_tests.c
    ../vita/src/sps_probe.c
)

target_include_directories(sps_probe_tests PRIVATE
    ${VITARPS5_ROOT}/vita/include
)

add_test(NAME vitarps5_sps_probe_tests COMMAND sps_probe_tests)

# sps_rewrite_tests.c checks the SPS rewrite (#473) against real console SPS.
add_executable(sps_rewrite_tests
    sps_rewrite_tests.c
    ../vita/src/sps_rewrite.c
    ../vita/src/sps_probe.c
)

target_include_directories(sps_rewrite_tests PRIVATE
    ${VITARPS5_ROOT}/vita/include
)

add_test(NAME vitarps5_sps_rewrite_tests COMMAND sps_rewrite_tests)

# psn_account_id_tests.c checks the typed-in account ID parser and the "which ID is in use" rule
# (issue #201). Standalone binary with its own main(); run natively (see the file header).
add_executable(psn_account_id_tests
    psn_account_id_tests.c
    ../vita/src/psn_account_id.c
    ../lib/src/base64.c
)

target_include_directories(psn_account_id_tests PRIVATE
    ${VITARPS5_ROOT}/vita/include
    ${VITARPS5_ROOT}/lib/include
)

add_test(NAME vitarps5_psn_account_id_tests COMMAND psn_account_id_tests)

# manual_host_discovery_tests.c checks that discovery never overwrites or wipes a manual host
# (issue #234). Standalone binary with its own main(); run natively (see the file header). It
# builds against test/stubs/manual_hosts, a trimmed context.h, not the Vita one.
add_executable(manual_host_discovery_tests
    manual_host_discovery_tests.c
    ../vita/src/discovery.c
    ../vita/src/discovery_host.c
    ../vita/src/host_storage.c
    ../vita/src/config_hosts.c
    ../vita/third_party/tomlc99/toml.c
    ../lib/src/base64.c
)

target_include_directories(manual_host_discovery_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/stubs/manual_hosts
    ${VITARPS5_ROOT}/vita/include
    ${VITARPS5_ROOT}/lib/include
    ${VITARPS5_ROOT}/lib/src
    ${VITARPS5_ROOT}/vita/third_party
)

add_test(NAME vitarps5_manual_host_discovery_tests COMMAND manual_host_discovery_tests)

# ui_connection_ip_tests.c checks that a PSN console's Console IP is its display address, never
# its name (issue #94). Standalone binary with its own main(); run natively (see the file header).
add_executable(ui_connection_ip_tests
    ui_connection_ip_tests.c
    ../vita/src/ui/ui_value_labels.c
    ../vita/src/ui/ui_console_status.c
    ../vita/src/ip_address.c
)

target_include_directories(ui_connection_ip_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/stubs/manual_hosts
    ${VITARPS5_ROOT}/vita/include
    ${VITARPS5_ROOT}/lib/include
    ${VITARPS5_ROOT}/lib/src
    ${VITARPS5_ROOT}/vita/third_party
)

add_test(NAME vitarps5_ui_connection_ip_tests COMMAND ui_connection_ip_tests)

# audio_receiver_tests.c drives the lib audio receiver with recording sinks and checks the lost-frame
# concealment (#440). Standalone binary with its own main(); run natively (see the file header).
add_executable(audio_receiver_tests
    audio_receiver_tests.c
    ../lib/src/audioreceiver.c
    ../lib/src/log.c
    ../lib/src/packetstats.c
    ../lib/src/redact.c
    ../lib/src/thread.c
    ../lib/src/time.c
)

target_include_directories(audio_receiver_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/stubs
    ${VITARPS5_ROOT}/lib/include
    ${VITARPS5_ROOT}/lib/src
)

add_test(NAME vitarps5_audio_receiver_tests COMMAND audio_receiver_tests)

# touchpad_gesture_tests.c has its own main() and tests the front-touch touchpad click timing
# (single tap, two-finger tap, drag). Cross-compiled but never run by ./tools/build.sh test; the
# native command is at the top of the file.
add_executable(touchpad_gesture_tests touchpad_gesture_tests.c ../vita/src/touchpad_gesture.c)

target_include_directories(touchpad_gesture_tests PRIVATE
    ${VITARPS5_ROOT}/vita/include
)

add_test(NAME vitarps5_touchpad_gesture_tests COMMAND touchpad_gesture_tests)

# front_touch_zone_tests.c has its own main() and tests the front-touch start-zone rule (GH #460): a
# touch keeps the outcome of the zone it started in until it lifts. Cross-compiled but never run by
# ./tools/build.sh test; the native command is at the top of the file.
add_executable(front_touch_zone_tests front_touch_zone_tests.c ../vita/src/front_touch_zone.c)

target_include_directories(front_touch_zone_tests PRIVATE
    ${VITARPS5_ROOT}/vita/include
    ${VITARPS5_ROOT}/lib/include
)

add_test(NAME vitarps5_front_touch_zone_tests COMMAND front_touch_zone_tests)

# motion_frame_tests.c has its own main() and tests the Vita -> DualSense motion axis conversion
# (GH #455). Cross-compiled but never run by ./tools/build.sh test; the native command is at the
# top of the file.
add_executable(motion_frame_tests motion_frame_tests.c ../vita/src/motion_frame.c)

target_include_directories(motion_frame_tests PRIVATE
    ${VITARPS5_ROOT}/vita/include
)

add_test(NAME vitarps5_motion_frame_tests COMMAND motion_frame_tests)

# input_test_tests.c has its own main() and tests the debug Input test panel (GH #458): the
# sent-click measurement and which touches the panel swallows. Cross-compiled but never run by
# ./tools/build.sh test; the native command is at the top of the file.
add_executable(input_test_tests input_test_tests.c ../vita/src/input_test_click.c)

target_compile_definitions(input_test_tests PRIVATE VITARPS5_DEBUG_TOOLS=1)
target_include_directories(input_test_tests PRIVATE
    ${VITARPS5_ROOT}/vita/include
)

add_test(NAME vitarps5_input_test_tests COMMAND input_test_tests)

# mic_frame_tests.c has its own main() and tests the microphone grain -> 480-sample frame builder
# (GH #474). Cross-compiled but never run by ./tools/build.sh test; the native command is at the
# top of the file.
add_executable(mic_frame_tests mic_frame_tests.c ../vita/src/mic_frame.c)

target_include_directories(mic_frame_tests PRIVATE
    ${VITARPS5_ROOT}/vita/include
)

add_test(NAME vitarps5_mic_frame_tests COMMAND mic_frame_tests)

# input_combos_tests.c and mic_touch_tests.c have their own main(): the hold-to-fire combos (mute,
# debug panel) and the touch area of the on-screen mic control (GH #474). Cross-compiled but never
# run by ./tools/build.sh test; the native commands are at the top of the files.
add_executable(input_combos_tests input_combos_tests.c ../vita/src/input_combos.c)
target_include_directories(input_combos_tests PRIVATE
    ${VITARPS5_ROOT}/vita/include
)
add_test(NAME vitarps5_input_combos_tests COMMAND input_combos_tests)

add_executable(mic_touch_tests mic_touch_tests.c ../vita/src/mic_touch.c)
target_include_directories(mic_touch_tests PRIVATE
    ${VITARPS5_ROOT}/vita/include
)
add_test(NAME vitarps5_mic_touch_tests COMMAND mic_touch_tests)

# external_pad_tests.c has its own main() and tests the DualShock button and trigger translation
# (GH #479).
add_executable(external_pad_tests external_pad_tests.c ../vita/src/external_pad.c)
target_include_directories(external_pad_tests PRIVATE
    ${VITARPS5_ROOT}/vita/include
)
add_test(NAME vitarps5_external_pad_tests COMMAND external_pad_tests)

# mic_decide_tests.c has its own main() and tests the mic capture thread's decision (GH #474).
add_executable(mic_decide_tests mic_decide_tests.c ../vita/src/mic_decide.c)
target_include_directories(mic_decide_tests PRIVATE
    ${VITARPS5_ROOT}/vita/include
)
add_test(NAME vitarps5_mic_decide_tests COMMAND mic_decide_tests)
