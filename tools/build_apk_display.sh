#!/usr/bin/env bash
# Presentation and log routing for tools/build_apk.sh; contains no build or signing logic.

build_apk_display_init() {
  BUILD_APK_DISPLAY_LOG=$1
  BUILD_APK_DISPLAY_STAGE="startup"
  : > "$BUILD_APK_DISPLAY_LOG"
  exec 3>&1 4>&2
  exec >> "$BUILD_APK_DISPLAY_LOG" 2>&1
  trap 'build_apk_display_failure "$?" "line $LINENO"' ERR
}

build_apk_display_stage() {
  BUILD_APK_DISPLAY_STAGE="$2"
  printf '\n[%s] %s\n' "$1" "$2" >&4
  printf '\n[%s] %s\n' "$1" "$2"
}

build_apk_display_done() {
  printf '  OK: %s\n' "$1" >&4
  printf 'OK: %s\n' "$1"
}

build_apk_display_abort() {
  build_apk_display_failure 1 "preflight" "$1"
}

build_apk_display_failure() {
  local status=$1 location=$2 detail=${3:-}
  trap - ERR
  if [ "$status" -eq 0 ]; then status=1; fi
  if [ -n "$detail" ]; then
    printf '%s\n' "$detail" >> "$BUILD_APK_DISPLAY_LOG"
  fi
  printf '\nFAILED during: %s (exit %s, %s)\n' \
    "$BUILD_APK_DISPLAY_STAGE" "$status" "$location" >&4
  if [ -n "$detail" ]; then printf 'Reason: %s\n' "$detail" >&4; fi
  printf 'Full build log: %s\n' "$BUILD_APK_DISPLAY_LOG" >&4
  printf '\nFAILED during: %s (exit %s, %s)\n' \
    "$BUILD_APK_DISPLAY_STAGE" "$status" "$location"
  if [ -n "$detail" ]; then printf 'Reason: %s\n' "$detail"; fi
  printf 'Full build log: %s\n' "$BUILD_APK_DISPLAY_LOG"
  exit "$status"
}

build_apk_display_complete() {
  printf '\nSUCCESS: APK created: %s\nBuild log: %s\n' \
    "$1" "$BUILD_APK_DISPLAY_LOG" >&4
  printf '\nBuild successful: %s\n' "$1"
  printf '%s\n' "$1" >&3
}