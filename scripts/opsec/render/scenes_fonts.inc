extern const uint8_t u8g2_font_5x7_tr[], u8g2_font_4x6_tr[], u8g2_font_tom_thumb_4x6_tr[],
    u8g2_font_profont10_tr[], u8g2_font_logisoso16_tn[], u8g2_font_logisoso20_tn[],
    u8g2_font_logisoso22_tn[], u8g2_font_5x8_tr[], u8g2_font_micro_tr[], u8g2_font_6x10_tr[];
static void scene_fonts_small(Canvas* c) {
    canvas_set_custom_u8g2_font(c, u8g2_font_5x7_tr); canvas_draw_str(c, 0, 8, "5x7 SD READY BT OFF 03/11");
    canvas_set_custom_u8g2_font(c, u8g2_font_4x6_tr); canvas_draw_str(c, 0, 17, "4x6 SD READY BT OFF 03/11 Settings");
    canvas_set_custom_u8g2_font(c, u8g2_font_tom_thumb_4x6_tr); canvas_draw_str(c, 0, 25, "TOM SD READY BT OFF 03/11 Settings");
    canvas_set_custom_u8g2_font(c, u8g2_font_profont10_tr); canvas_draw_str(c, 0, 34, "pf10 SD READY BT OFF 03/11");
    canvas_set_custom_u8g2_font(c, u8g2_font_5x8_tr); canvas_draw_str(c, 0, 43, "5x8 SD READY BT OFF Sett");
    canvas_set_custom_u8g2_font(c, u8g2_font_6x10_tr); canvas_draw_str(c, 0, 53, "6x10 SD READY BT Sett");
    canvas_set_font(c, FontKeyboard); canvas_draw_str(c, 0, 63, "KBD SD READY BT OFF 03/11");
}
static void scene_fonts_clock(Canvas* c) {
    canvas_set_custom_u8g2_font(c, u8g2_font_logisoso16_tn); canvas_draw_str(c, 0, 18, "14:32");
    canvas_set_custom_u8g2_font(c, u8g2_font_logisoso20_tn); canvas_draw_str(c, 60, 22, "14:32");
    canvas_set_custom_u8g2_font(c, u8g2_font_logisoso22_tn); canvas_draw_str(c, 0, 50, "14:32");
    canvas_set_font(c, FontBigNumbers); canvas_draw_str(c, 66, 50, "14:32");
}
