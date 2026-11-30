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

### Design tokens

The brief's palette, expressed in what a 1-bit panel can display:

| Token | Intent | On the panel | LED |
|---|---|---|---|
| Background | near-black | unlit pixels (dark mode = hardware inversion) | |
| Surface | dark charcoal | sparse 1/8 dither (`opsec_ui_draw_surface`), never under text | |
| Text primary | off-white | lit pixels, `FontPrimary` / `FontSecondary` | |
| Text secondary | subdued gray | `OpsecUiFontMicro`, dotted rules | |
| Accent | muted tactical green | solid inverted fill (selection, OPSEC mark) | green |
| Warning | restrained amber / red | solid chip with `!` marker | amber / red |

Real gray, colour or gradients are not possible: each pixel is on or off,
and the backlight colour is fixed in hardware. Gray is suggested by density
(dither, dotted rules, smaller type), and colour exists only on the RGB LED.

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
| Chip | `opsec_ui_draw_chip()`: outline = idle, solid = attention, dotted = off, warning = solid with `!` |
| Surface | `opsec_ui_draw_surface()`: charcoal dither panel |
| Battery | `opsec_ui_draw_battery()`: 13x7 glyph with charge marker |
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
| LED | Green identity cues (boot, lock, unlock, confirm). Amber warning and red error cues are available to OPSEC apps |
| Home | **Dock** layout (default): clock, date, battery and status chips, plus a D-pad dock whose cells show what each physical button does: OK = menu (OPSEC mark), Up = lock, Down = files, Left / Right = favourites with their real app icons. **Focus** layout: centered clock. Classic dolphin desktop available in Settings > OPSEC |
| Idle / lock | The home screen switches to a locked variant: the dock collapses to a lock badge. The lock animation is a shutter, the unlock instructions are a card, and labels replace the dolphin art |
| Status | Low battery (10% or less, not charging) and SD errors show as warning chips. An active Bluetooth radio shows as a solid chip |
| Dolphin | XP keeps accumulating while the OPSEC home is shown. Switching to Classic restores animations, level-ups and Passport progress |
| Launcher | 4-row list (one more row than stock), inverted selection with bold label and position counter, new icon set. Apps are grouped by function: radio and access tags (Sub-GHz, NFC, 125 kHz RFID, iButton, Infrared), then hardware and USB (GPIO, Bad USB, U2F), then Apps and Settings |
| Pictograms | Dolphin illustrations on done / saved / deleted / success / waiting / warning screens are replaced by geometric pictograms of the same size, drawn only inside each original's silhouette so app text never collides |
| Loading | 8-frame dotted ring spinner replaces the hourglass in every loading state |
| Status icons | SD, SD error, muted, RPC session, dummy mode, hidden window and lock redrawn in the 1px outline style |
| File browsing | Archive header with tab position and navigation glyphs. Rounded selection bar shared with all lists |
| Status bar | Decorative strip and frames removed. Icon groups sit on cleared pads with dotted underlines |
| Lists | Submenu header rule, rounded selection, triangle value arrows in settings lists |
| Buttons | Bottom tabs with rounded corners, same footprint |
| Lock menu | List style, matches the home screen |
| Settings | New Settings > OPSEC: Dark Mode, Home Screen, Home Layout, Boot Splash, LED Cues, Device Info (name, firmware, battery charge, voltage and temperature, SD space, Bluetooth, uptime) |
| About | OPSEC screen first, firmware screen titled with OPSEC version. Hardware regulatory screens are unchanged |
| Build | `FIRMWARE_ORIGIN = "OPSEC"`, `DIST_SUFFIX = "opsec"` |

## Architecture

```
applications/services/opsec/      OPSEC service (record "opsec")
  opsec.h                         public API: settings, pubsub, LED cues
  opsec_ui.h                      public UI components
  opsec_settings.c                /int/.opsec.settings (saved_struct v1)
  opsec_splash.c                  boot splash
applications/settings/opsec_settings/   Settings > OPSEC, Device Info page
applications/services/desktop/views/desktop_view_opsec_home*   home screen
applications/services/gui/        canvas inversion, status bar, widgets
assets/icons/Opsec/               mark, wordmark, logotype
scripts/opsec/opsec_assets.py     pixel-art source for OPSEC assets
scripts/opsec/opsec_icons.py      main menu and status bar icon source
scripts/opsec/opsec_pictograms.py system pictograms and loading spinner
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

Apps that use `opsec_*` symbols require OPSEC firmware (API 88.7 or
later). Apps that don't use them run unchanged on both OPSEC and official
firmware.

## Compatibility

- The API changes are additions only (88.5 to 88.7). Existing FAPs keep
  loading.
- Replaced artwork keeps its asset names and pixel sizes, so code that draws
  it is unchanged.
- Widget functions keep their signatures and screen footprints. Only the
  rendering style changed.
- Display inversion is transparent to applications, including direct-draw
  apps.

## ACCESS AUDIT (flagship application)

ACCESS AUDIT (`applications/main/access_audit/`) is an OPSEC application for
assessing RFID/NFC access-control credentials and producing clear technical
security reports.

![ACCESS AUDIT screens](opsec/access_audit.png) It is a first-class main-menu app and a worked example of
building on OPSEC's identity and on the firmware's own drivers.

**What it does**

- **Automatic scan.** The radio drives one field at a time, so the worker
  alternates a 13.56 MHz NFC phase and a 125 kHz LF phase until a credential
  is captured. HF uses `NfcScanner` for detection and then polls the card's
  base protocol to activation; LF uses `lfrfid_worker` auto read. No
  key-recovery or brute force is performed.
- **Honest classification.** A conservative table maps the detected protocol
  to a technology, a protocol family, and an authentication model
  (identifier, static data, cryptographic, challenge-response, or *unknown*).
  Unknown is reported rather than guessed, and a readable UID is never
  treated as proof of a working clone.
- **Credential analysis.** Technology, protocol, identifier, activation
  metadata (ATQA/SAK for NFC-A, decoded data for LF), the authentication
  model and its consequences, reproducibility, and limitations.
- **Report.** A full plain-text technical report (scan result, technology,
  protocol, authentication findings, reproducibility, limitations and
  tailored recommendations) can be saved to
  `/ext/apps_data/access_audit/`.
- **Save & emulate.** When the capture is reproducible, the credential is
  saved in the standard `.nfc` / `.rfid` format and emulation is handed off
  to the stock NFC / 125 kHz RFID apps, which perform the real emulation.
  NFC captures are base-protocol (UID/activation) level, which the UI states
  plainly.

**Reuse.** Classification and the two custom views
(`helpers/`, `views/`) are the only new logic; all radio work, protocol
decoding, file formats and emulation reuse the firmware's existing drivers
and apps through the public API (88.7). The app adds no firmware symbols and
no new third-party dependencies.

**Scope and safety.** The tool performs only passive, non-destructive reads
for authorized assessment of credentials the operator owns or is permitted
to test. It recovers no keys, bypasses no hardware safety, and makes no
claim it cannot support from the data actually read.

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
`scripts/opsec/opsec_icons.py`, or the drawing functions in
`scripts/opsec/opsec_pictograms.py`, then run:

```bash
python3 scripts/opsec/opsec_assets.py
```

## Known limitations

- Colour is not possible: the panel is monochrome with a fixed backlight.
  The green accent exists only on the RGB LED.
- Some screens keep upstream artwork: the first-start slideshow, the 10px
  file-type icons in the file browser, and a few one-off illustrations in
  individual apps.
- Favourites that are SD-card apps outside the main menu show a generic app
  tile in the dock, because their icon is stored inside the .fap file.
- The Flipper hardware regulatory screens in About are intentionally kept.
