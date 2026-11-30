#!/usr/bin/env bash
# Build the OPSEC host screen renderer. Requires a completed firmware build
# (for compiled icon assets): ./fbt firmware_all
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../../.." && pwd)"
ASSETS="${ASSETS:-$ROOT/build/f7-firmware-C/assets/compiled}"
OUT="$HERE/out"
mkdir -p "$OUT"

# Extract self-contained draw functions from files whose headers pull in
# whole services (kept in sync automatically on every build)
sed -n '/^\/\* OPSEC lock menu/,/^View\* desktop_lock_menu_get_view/p' \
  "$ROOT/applications/services/desktop/views/desktop_view_lock_menu.c" | sed '$d' \
  > "$OUT/lock_menu_draw.inc"
LOCKED_C="$ROOT/applications/services/desktop/views/desktop_view_locked.c"
{
  sed -n '/^\/\* OPSEC shutter/,/^static bool desktop_view_locked_doors_move/p' "$LOCKED_C" | sed '$d'
  sed -n '/^static void desktop_view_locked_draw(Canvas/,/^View\* desktop_view_locked_get_view/p' "$LOCKED_C" | sed '$d'
} > "$OUT/locked_draw.inc"
sed -n '/^\/\* OPSEC header: bold tab name/,/^static void archive_view_render/p' \
  "$ROOT/applications/main/archive/views/archive_browser_view.c" | sed '$d' \
  > "$OUT/archive_header.inc"
sed -n '/^#define INFO_ROWS/,/^void opsec_device_info_refresh/p' \
  "$ROOT/applications/settings/opsec_settings/opsec_device_info.c" | sed '$d' \
  > "$OUT/device_info.inc"

SRCS=(
  "$HERE/host_stubs.c"
  "$HERE/render.c"
  "$ROOT/applications/services/gui/canvas.c"
  "$ROOT/applications/services/gui/elements.c"
  "$ROOT/applications/services/gui/icon.c"
  "$ROOT/applications/services/gui/icon_animation.c"
  "$ROOT/applications/services/opsec/opsec_ui.c"
  "$ROOT/lib/toolbox/compress.c"
  "$ROOT/lib/heatshrink/heatshrink_decoder.c"
  "$ROOT/lib/heatshrink/heatshrink_encoder.c"
  "$ASSETS/assets_icons.c"
)
for f in "$ROOT"/lib/u8g2/*.c; do SRCS+=("$f"); done

gcc -std=gnu17 -O1 -g -w -DHOST_RENDER -DFURI_NDEBUG \
  -I"$HERE/stubs" -I"$ROOT/applications/services" -I"$ROOT/applications/services/gui" \
  -I"$ROOT/lib/u8g2" -I"$ROOT/lib/mlib" -I"$ROOT/lib/toolbox" -I"$ROOT/lib" -I"$ROOT" \
  -I"$ROOT/lib/nfc" -I"$ROOT/lib/lfrfid" -I"$ROOT/lib/flipper_format" -I"$ROOT/lib/flipper_application" -I"$ASSETS" "${SRCS[@]}" -o "$OUT/render" -lm -Wl,--warn-unresolved-symbols
echo "$OUT/render"
