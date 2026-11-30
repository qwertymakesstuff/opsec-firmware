/* OPSEC host screen renderer: draws firmware screens with the real canvas,
 * u8g2 and widget code and writes 128x64 PGM frames to out/. Use
 * scripts/opsec/render/render.py to build themed PNG previews. */
#include <furi.h>
#include <gui/canvas_i.h>
#include <gui/elements.h>
#include <assets_icons.h>
#include <opsec/opsec_ui.h>

extern uint32_t host_tick;

typedef void (*SceneDraw)(Canvas* canvas);

static void write_frame(Canvas* canvas, const char* name) {
    char path[256];
    snprintf(path, sizeof(path), "%s/%s.pgm", getenv("OUT") ? getenv("OUT") : "out", name);
    FILE* f = fopen(path, "wb");
    if(!f) { perror(path); exit(1); }
    fprintf(f, "P5\n128 64\n255\n");
    uint8_t* buf = canvas_get_buffer(canvas);
    for(int y = 0; y < 64; y++) {
        for(int x = 0; x < 128; x++) {
            int lit = (buf[(y / 8) * 128 + x] >> (y % 8)) & 1;
            fputc(lit ? 0 : 255, f);
        }
    }
    fclose(f);
    printf("%s\n", path);
}

static void render(Canvas* canvas, const char* name, SceneDraw draw) {
    canvas_reset(canvas);
    canvas_frame_set(canvas, 0, 0, 128, 64);
    draw(canvas);
    write_frame(canvas, name);
}

#include "scenes.inc"

int main(int argc, char** argv) {
    Canvas* canvas = canvas_init();
    const char* only = argc > 1 ? argv[1] : NULL;
    for(size_t i = 0; i < COUNT_OF(scenes); i++) {
        if(only && !strstr(scenes[i].name, only)) continue;
        host_tick = scenes[i].tick;
        render(canvas, scenes[i].name, scenes[i].draw);
    }
    return 0;
}
