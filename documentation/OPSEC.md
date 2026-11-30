# OPSEC Firmware {#opsec}

OPSEC is a custom firmware for Flipper Zero built on the official firmware.
It changes identity, look and feel, and keeps hardware support, services,
applications and the application API of the official firmware.

![OPSEC screens](opsec/screens.png)

## Design principles

- **Built for the panel.** The display is a 128x64 1-bit LCD with a fixed
  backlight. OPSEC does not simulate colour. Hierarchy comes from type
  weight, spacing, inversion and dotted rules.
- **Dark by default.** Dark mode uses the display controller's hardware
  inversion. Drawing code is unchanged, so every application, including
  third-party apps, appears in dark mode at no CPU cost.
- **Quiet identity.** The OPSEC mark appears on boot and in About. Elsewhere
  the identity comes from consistent components, not logos.
- **LED used sparingly.** The RGB LED gives short, dim, green cues only:
  boot, lock and unlock. Users can turn them off.
- **Compatibility first.** Shared widgets keep their geometry and API.
  Changes stay inside each widget's existing footprint.

### Typography

| Role | Font | Use |
|---|---|---|
| Title / focus | `FontPrimary` (Helvetica Bold 8) | Headers, selected list rows |
| Body | `FontSecondary` | Labels, list rows |
| Data | `FontKeyboard` (ProFont 11) | Values, identifiers |
| Micro | `OpsecUiFontMicro` (4x6) | Chips, counters, metadata |
| Clock | `OpsecUiFontClock` (Logisoso 20) | Home clock, large readouts |

### Components (`opsec/opsec_ui.h`)

| Component | Function |
|---|---|
| Header | `opsec_ui_draw_header()`: bold title, micro meta text, 1px rule |
| Rule | `opsec_ui_draw_rule()`: solid or dotted separator |
| Chip | `opsec_ui_draw_chip()`: outline = idle, solid = attention, dotted = off |
| Hint | `opsec_ui_draw_hint()`: key glyph and label for on-screen legends |
| Selection | `opsec_ui_draw_selection()`: standard inverted row |
| Meter | `opsec_ui_draw_meter()`: thin level or progress bar |
| Glyphs | `opsec_ui_draw_glyph()`: 5x5 OK / arrows / back |

Chip semantics are system-wide. Solid means "this needs your attention"
(an active radio, an error). Outline means "on / available". Dotted means
"off / unavailable".

## What changed

| Area | Change |
|---|---|
| Boot | OPSEC splash (wordmark reveal, rule, version) and a dim green LED fade |
| Home | OPSEC home: clock, date, SD / BT / PIN / mute status chips. Classic desktop with the dolphin available in Settings > OPSEC |
| Dolphin | XP keeps accumulating while the OPSEC home is shown. Switching to Classic restores animations, level-ups and Passport progress |
| Launcher | 4-row list (one more row than stock), inverted selection with bold label and position counter, new icon set |
| Status bar | Decorative strip and frames removed. Icon groups sit on cleared pads with dotted underlines |
| Lists | Submenu header rule, rounded selection, triangle value arrows in settings lists |
| Buttons | Bottom tabs with rounded corners, same footprint |
| Lock menu | List style, matches the home screen |
| Settings | New Settings > OPSEC: Dark Mode, Home Screen, Boot Splash, LED Cues |
| About | OPSEC screen first, firmware screen titled with OPSEC version. Hardware regulatory screens are unchanged |
| Build | `FIRMWARE_ORIGIN = "OPSEC"`, `DIST_SUFFIX = "opsec"` |

## Architecture

```
applications/services/opsec/      OPSEC service (record "opsec")
  opsec.h                         public API: settings, pubsub, LED cues
  opsec_ui.h                      public UI components
  opsec_settings.c                /int/.opsec.settings (saved_struct v1)
  opsec_splash.c                  boot splash
applications/settings/opsec_settings/   Settings > OPSEC
applications/services/desktop/views/desktop_view_opsec_home*   home screen
applications/services/gui/        canvas inversion, status bar, widgets
assets/icons/Opsec/               mark, wordmark, logotype
scripts/opsec/opsec_assets.py     pixel-art source for OPSEC assets
scripts/opsec/opsec_icons.py      main menu icon set source
scripts/opsec/render/             host screen renderer
```

- **Dark mode:** `canvas_set_inverted()` requests ST756x hardware inversion,
  applied on the next commit. Frames sent to screen streaming (qFlipper,
  mobile app) are inverted in software so mirrors match the device.
- **Home style switching:** the desktop rebuilds its view stacks with either
  the OPSEC home or the dolphin animation view as background. Animations are
  frozen with the existing stall/resume mechanism. Nothing is freed, and
  switching back is instant.
- **Settings changes** are published on the OPSEC pubsub. The desktop and
  the GUI react live, with no reboot.

### Building an OPSEC application

```c
#include <opsec/opsec.h>
#include <opsec/opsec_ui.h>

static void draw(Canvas* canvas, void* ctx) {
    opsec_ui_draw_header(canvas, "NFC Audit", "2/5");
    opsec_ui_draw_chip(canvas, 2, 16, "MIFARE", OpsecUiChipOutline);
    opsec_ui_draw_chip(canvas, 36, 16, "WEAK KEY", OpsecUiChipSolid);
    opsec_ui_draw_hint(canvas, 2, 62, OpsecUiGlyphOk, "Details");
}

// Completed operation: short green cue (respects the user's LED setting)
Opsec* opsec = furi_record_open(RECORD_OPSEC);
opsec_cue(opsec, OpsecCueConfirm);
furi_record_close(RECORD_OPSEC);
```

Apps that use `opsec_*` symbols require OPSEC firmware (API 88.6 or
later). Apps that don't use them run unchanged on both OPSEC and official
firmware.

## Compatibility

- The API changes are additions only (88.5 to 88.6). Existing FAPs keep
  loading.
- Widget functions keep their signatures and screen footprints. Only the
  rendering style changed.
- Display inversion is transparent to applications, including direct-draw
  apps.

## Building

```bash
git submodule update --init --recursive
./fbt COMPACT=1 DEBUG=0 updater_package   # dist/f7-C/flipper-z-f7-update-opsec.tgz
./fbt flash_usb_full                       # flash over USB
```

### Previewing screens without hardware

The host renderer compiles the real canvas, u8g2, widget and OPSEC drawing
code for Linux and writes PNGs:

```bash
./fbt firmware_all                         # compiles icon assets
scripts/opsec/render/build.sh
python3 scripts/opsec/render/render.py     # scripts/opsec/render/out/*.png
```

### Editing OPSEC artwork

Edit the ASCII grids in `scripts/opsec/opsec_assets.py` or
`scripts/opsec/opsec_icons.py`, then run:

```bash
python3 scripts/opsec/opsec_assets.py
```

## Known limitations

- Colour is not possible: the panel is monochrome with a fixed backlight.
  The green accent exists only on the RGB LED.
- Some app-specific screens keep upstream artwork: Archive tab header, first
  start slideshow, dolphin-themed popups in individual apps.
- The Flipper hardware regulatory screens in About are intentionally kept.
