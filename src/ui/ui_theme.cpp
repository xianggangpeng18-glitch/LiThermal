#include "my_main.h"
#include "ui_theme.h"

lv_obj_t *ui_obj(lv_obj_t *parent)
{
    lv_obj_t *obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_CLICKABLE);
    return obj;
}

void ui_style_glass(lv_obj_t *obj, lv_coord_t radius, lv_opa_t opa)
{
    lv_obj_set_style_bg_color(obj, UI_COLOR_PANEL, 0);
    lv_obj_set_style_bg_opa(obj, opa, 0);
    lv_obj_set_style_radius(obj, radius, 0);
    lv_obj_set_style_border_width(obj, 1, 0);
    lv_obj_set_style_border_color(obj, lv_color_white(), 0);
    lv_obj_set_style_border_opa(obj, 16, 0);
    lv_obj_set_style_pad_all(obj, 0, 0);
    lv_obj_set_style_text_color(obj, UI_COLOR_TEXT, 0);
    lv_obj_set_style_shadow_width(obj, 0, 0);
    lv_obj_set_style_outline_width(obj, 0, 0);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
}

lv_obj_t *ui_label(lv_obj_t *parent, const lv_font_t *font, lv_color_t color, const char *text)
{
    lv_obj_t *lbl = lv_label_create(parent);
    lv_obj_set_style_text_font(lbl, font, 0);
    lv_obj_set_style_text_color(lbl, color, 0);
    lv_label_set_text(lbl, text);
    return lbl;
}

/* ---------------- 伪彩色板 ---------------- */
// 顺序与 cameraUtils.h 的 IR_COLOR_PALETTE_* 一致
const char *const ui_palette_names[UI_PALETTE_COUNT] = {
    "白热", "黑热", "融合 1", "融合 2", "彩虹", "铁红 1", "铁红 2", "深褐色",
    "色彩 1", "色彩 2", "冰火", "雨", "红热", "绿热", "深蓝"};

typedef struct
{
    uint8_t pos;
    uint32_t color;
} pal_stop_t;
#define PS(p, c) {(uint8_t)((p) * 255), c}
static const pal_stop_t pal0[] = {PS(0, 0x000000), PS(1, 0xFFFFFF)};
static const pal_stop_t pal1[] = {PS(0, 0xFFFFFF), PS(1, 0x000000)};
static const pal_stop_t pal2[] = {PS(0, 0x000010), PS(.25, 0x3A0A8C), PS(.5, 0xC4206A), PS(.72, 0xF47A10), PS(.9, 0xFFD23A), PS(1, 0xFFFBE8)};
static const pal_stop_t pal3[] = {PS(0, 0x02021A), PS(.3, 0x1C2FA8), PS(.5, 0xA1309A), PS(.75, 0xFF8A1F), PS(1, 0xFFF6D0)};
static const pal_stop_t pal4[] = {PS(0, 0x1A0060), PS(.2, 0x0040FF), PS(.4, 0x00D0FF), PS(.55, 0x20E050), PS(.75, 0xFFE000), PS(.9, 0xFF4000), PS(1, 0xFF0040)};
static const pal_stop_t pal5[] = {PS(0, 0x000000), PS(.18, 0x1C0046), PS(.38, 0x78008C), PS(.55, 0xCD1E46), PS(.7, 0xF5640A), PS(.85, 0xFFBE14), PS(1, 0xFFFFEB)};
static const pal_stop_t pal6[] = {PS(0, 0x0A0010), PS(.3, 0x5A0A6E), PS(.55, 0xE0303A), PS(.8, 0xFFB000), PS(1, 0xFFFFFF)};
static const pal_stop_t pal7[] = {PS(0, 0x1A0E05), PS(.5, 0x8A5A2B), PS(1, 0xF5E3C0)};
static const pal_stop_t pal8[] = {PS(0, 0x000000), PS(.15, 0x2020C0), PS(.35, 0x00B0B0), PS(.5, 0x20C020), PS(.65, 0xE0E000), PS(.82, 0xE02000), PS(1, 0xFFFFFF)};
static const pal_stop_t pal9[] = {PS(0, 0xC000C0), PS(.2, 0x2030FF), PS(.4, 0x00E0FF), PS(.6, 0x00E040), PS(.8, 0xFFE000), PS(1, 0xFF2000)};
static const pal_stop_t pal10[] = {PS(0, 0xE0FFFF), PS(.2, 0x20A0FF), PS(.42, 0x000830), PS(.5, 0x000000), PS(.58, 0x300000), PS(.8, 0xFF3000), PS(1, 0xFFFF80)};
static const pal_stop_t pal11[] = {PS(0, 0x200040), PS(.2, 0x2050C0), PS(.4, 0x20C0C0), PS(.5, 0xE0E0E0), PS(.6, 0xF0C020), PS(.8, 0xE04020), PS(1, 0xFF80FF)};
static const pal_stop_t pal12[] = {PS(0, 0x000000), PS(.74, 0xBBBBBB), PS(.75, 0xC00000), PS(1, 0xFF5040)};
static const pal_stop_t pal13[] = {PS(0, 0x001000), PS(.6, 0x20A030), PS(1, 0xD0FFC0)};
static const pal_stop_t pal14[] = {PS(0, 0x000014), PS(.4, 0x0A2A80), PS(.75, 0x3A8AE0), PS(1, 0xE8F6FF)};
#define PAL(x) {x, sizeof(x) / sizeof(x[0])}
static const struct
{
    const pal_stop_t *stops;
    int n;
} palettes[UI_PALETTE_COUNT] = {PAL(pal0), PAL(pal1), PAL(pal2), PAL(pal3), PAL(pal4), PAL(pal5), PAL(pal6), PAL(pal7),
                                 PAL(pal8), PAL(pal9), PAL(pal10), PAL(pal11), PAL(pal12), PAL(pal13), PAL(pal14)};

lv_color_t ui_palette_color(int palette, int t)
{
    if (palette < 0 || palette >= UI_PALETTE_COUNT)
        palette = 0;
    const pal_stop_t *s = palettes[palette].stops;
    int n = palettes[palette].n;
    int k = 0;
    while (k < n - 2 && t > s[k + 1].pos)
        ++k;
    int span = s[k + 1].pos - s[k].pos;
    int f = span > 0 ? (t - s[k].pos) * 255 / span : 0;
    if (f < 0)
        f = 0;
    if (f > 255)
        f = 255;
    return lv_color_mix(lv_color_hex(s[k + 1].color), lv_color_hex(s[k].color), f);
}

static void palette_bar_free(lv_event_t *e)
{
    lv_img_dsc_t *dsc = (lv_img_dsc_t *)lv_canvas_get_img(lv_event_get_target(e));
    if (dsc && dsc->data)
        lv_mem_free((void *)dsc->data);
}

lv_obj_t *ui_palette_bar_create(lv_obj_t *parent, lv_coord_t w, lv_coord_t h)
{
    lv_obj_t *cv = lv_canvas_create(parent);
    void *buf = lv_mem_alloc(LV_CANVAS_BUF_SIZE_TRUE_COLOR(w, h));
    lv_canvas_set_buffer(cv, buf, w, h, LV_IMG_CF_TRUE_COLOR);
    lv_obj_set_style_radius(cv, 2, 0);
    lv_obj_set_style_clip_corner(cv, true, 0);
    lv_obj_add_event_cb(cv, palette_bar_free, LV_EVENT_DELETE, NULL);
    return cv;
}

void ui_palette_bar_set(lv_obj_t *bar, int palette)
{
    lv_img_dsc_t *dsc = lv_canvas_get_img(bar);
    int w = dsc->header.w, h = dsc->header.h;
    if (h > w) // 竖条：上热下冷
    {
        for (int y = 0; y < h; ++y)
        {
            lv_color_t c = ui_palette_color(palette, 255 - y * 255 / (h - 1));
            for (int x = 0; x < w; ++x)
                lv_canvas_set_px_color(bar, x, y, c);
        }
        lv_obj_invalidate(bar);
        return;
    }
    for (int x = 0; x < w; ++x)
    {
        lv_color_t c = ui_palette_color(palette, w > 1 ? x * 255 / (w - 1) : 0);
        for (int y = 0; y < h; ++y)
            lv_canvas_set_px_color(bar, x, y, c);
    }
    lv_obj_invalidate(bar);
}

/* ---------------- 电池图标 ---------------- */
// 结构：容器(flex 行) → [外框 → 电量条] [正极] [闪电] [百分比]
// 充电闪电：9x11 像素画（白色主体 + 深色描边），叠在电池壳中间
static const uint8_t bolt_fill_map[] = {0,0,0,0,0,0,0,0,0,0,0,0,0,0,255,255,0,0,0,0,0,0,255,255,0,0,0,0,0,0,255,255,0,0,0,0,0,0,255,255,255,255,255,255,0,0,255,255,255,255,255,255,0,0,0,0,0,0,255,255,0,0,0,0,0,0,255,255,0,0,0,0,0,0,255,255,0,0,0,0,0,0,255,255,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
static const uint8_t bolt_edge_map[] = {0,0,0,0,255,255,255,255,0,0,0,0,255,255,255,255,255,0,0,0,255,255,255,255,255,255,0,0,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,0,0,255,255,255,255,255,255,0,0,255,255,255,255,255,255,0,0,0,255,255,255,255,255,0,0,0,0,255,255,255,255,0,0,0,0,0};
static const lv_img_dsc_t bolt_fill_dsc = {{LV_IMG_CF_ALPHA_8BIT, 0, 0, 9, 11}, sizeof(bolt_fill_map), bolt_fill_map};
static const lv_img_dsc_t bolt_edge_dsc = {{LV_IMG_CF_ALPHA_8BIT, 0, 0, 9, 11}, sizeof(bolt_edge_map), bolt_edge_map};

static lv_obj_t *bolt_img(lv_obj_t *frame, const lv_img_dsc_t *dsc, lv_color_t c, lv_opa_t opa)
{
    lv_obj_t *img = lv_img_create(frame);
    lv_img_set_src(img, dsc);
    lv_obj_set_style_img_recolor(img, c, 0);
    lv_obj_set_style_img_recolor_opa(img, LV_OPA_COVER, 0);
    lv_obj_set_style_img_opa(img, opa, 0);
    lv_obj_align(img, LV_ALIGN_CENTER, 0, 0);
    lv_obj_add_flag(img, LV_OBJ_FLAG_HIDDEN);
    return img;
}

lv_obj_t *ui_battery_create(lv_obj_t *parent)
{
    // 结构：[外壳 24x13 + 电量条] [正极 2x5] [百分比]；充电时电量条变绿并呼吸闪烁
    lv_obj_t *root = ui_obj(parent);
    lv_obj_set_size(root, LV_SIZE_CONTENT, 14);
    lv_obj_set_flex_flow(root, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(root, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(root, 0, 0);

    lv_obj_t *frame = ui_obj(root);
    lv_obj_set_size(frame, 24, 13);
    lv_obj_set_style_radius(frame, 3, 0);
    lv_obj_set_style_border_width(frame, 1, 0);
    lv_obj_set_style_border_color(frame, UI_COLOR_TEXT, 0);
    lv_obj_set_style_border_opa(frame, 170, 0);
    lv_obj_set_style_bg_color(frame, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(frame, 60, 0);
    lv_obj_t *level = ui_obj(frame); // 外壳内部 22x11，四周留 1px 缝
    lv_obj_set_pos(level, 1, 1);
    lv_obj_set_size(level, 20, 9);
    lv_obj_set_style_radius(level, 2, 0);
    lv_obj_set_style_bg_opa(level, LV_OPA_COVER, 0);
    lv_obj_add_flag(level, LV_OBJ_FLAG_HIDDEN); // 还没读到电量时只显示空壳
    bolt_img(frame, &bolt_edge_dsc, lv_color_hex(0x14161C), 200); // 子对象 1：描边
    bolt_img(frame, &bolt_fill_dsc, lv_color_white(), LV_OPA_COVER); // 子对象 2：主体

    lv_obj_t *tip = ui_obj(root);
    lv_obj_set_size(tip, 2, 5);
    lv_obj_set_style_bg_color(tip, UI_COLOR_TEXT, 0);
    lv_obj_set_style_bg_opa(tip, 170, 0);
    lv_obj_set_style_radius(tip, 1, 0);
    lv_obj_set_style_translate_x(tip, 1, 0);

    lv_obj_t *txt = ui_label(root, &ui_font_num11, UI_COLOR_TEXT, "--%");
    lv_obj_set_style_pad_left(txt, 6, 0);
    return root;
}

void ui_battery_set(lv_obj_t *battery, int percent, bool charging)
{
    if (battery == NULL || !lv_obj_is_valid(battery))
        return;
    bool unknown = percent < 0; // 充电中但还不知道电量：电量条画满，文字显示 --%
    if (percent < 0)
        percent = 100;
    if (percent > 100)
        percent = 100;
    lv_color_t col = charging ? UI_COLOR_OK : (percent <= 15 ? lv_palette_main(LV_PALETTE_RED) : UI_COLOR_TEXT);
    lv_obj_t *frame = lv_obj_get_child(battery, 0);
    lv_obj_t *level = lv_obj_get_child(frame, 0);
    lv_obj_clear_flag(level, LV_OBJ_FLAG_HIDDEN);
    for (int i = 1; i <= 2; ++i) // 充电闪电
    {
        if (charging)
            lv_obj_clear_flag(lv_obj_get_child(frame, i), LV_OBJ_FLAG_HIDDEN);
        else
            lv_obj_add_flag(lv_obj_get_child(frame, i), LV_OBJ_FLAG_HIDDEN);
    }
    lv_obj_set_width(level, LV_MAX(2, (20 * percent + 50) / 100));
    lv_obj_set_style_bg_color(level, col, 0);
    // 充电：电量条呼吸闪烁；只在状态变化时启停动画
    bool anim_running = lv_anim_get(level, NULL) != NULL;
    if (charging && !anim_running)
    {
        lv_anim_t a;
        lv_anim_init(&a);
        lv_anim_set_var(&a, level);
        lv_anim_set_values(&a, LV_OPA_COVER, 90);
        lv_anim_set_time(&a, 900);
        lv_anim_set_playback_time(&a, 900);
        lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
        lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
        lv_anim_set_exec_cb(&a, [](void *o, int32_t v)
                            { lv_obj_set_style_bg_opa((lv_obj_t *)o, v, 0); });
        lv_anim_start(&a);
    }
    else if (!charging && anim_running)
    {
        lv_anim_del(level, NULL);
        lv_obj_set_style_bg_opa(level, LV_OPA_COVER, 0);
    }
    lv_obj_t *txt = lv_obj_get_child(battery, 2);
    if (unknown)
        lv_label_set_text(txt, "--%");
    else
        lv_label_set_text_fmt(txt, "%d%%", percent);
    lv_obj_set_style_text_color(txt, col, 0);
}

/* ---------------- 提示条 ---------------- */
void ui_toast(const char *text, uint32_t show_ms)
{
    lv_obj_t *t = ui_obj(lv_layer_sys());
    ui_style_glass(t, 12, 235);
    lv_obj_set_size(t, LV_SIZE_CONTENT, 24);
    lv_obj_set_style_pad_hor(t, 16, 0);
    lv_obj_set_flex_flow(t, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(t, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    ui_label(t, &ui_font_cn14, UI_COLOR_TEXT, text);
    lv_obj_align(t, LV_ALIGN_BOTTOM_MID, 0, -42);
    lv_anim_fly_up(t, 30, 500, 0);
    // 停留后下落消失（lv_anim_fall_fly 会删掉对象上已有的动画，所以用定时器延后启动）
    lv_timer_t *tm = lv_timer_create([](lv_timer_t *tm)
                                     {
        lv_obj_t *t = (lv_obj_t *)tm->user_data;
        if (lv_obj_is_valid(t))
        {
            lv_anim_fall_fly(t, 30, 400, 0);
            lv_obj_del_delayed(t, 420);
        } }, 500 + show_ms, t);
    lv_timer_set_repeat_count(tm, 1);
}
