// 主画面叠加层：右上角色板标签 / 低电量提示、底部 最高·平均·最低 读数
// 中心温度由热成像模组自己叠加在视频里（左上角），这里不重复绘制
#include "my_main.h"
#include "ui_theme.h"

extern "C" const lv_img_dsc_t hud_shade_bottom; // 4x34 透明渐变，平铺成底部暗条
int battery_get_percent();
bool battery_is_charging();

static lv_obj_t *chip_palette = NULL, *chip_bar = NULL, *chip_name = NULL;
static lv_obj_t *chip_low = NULL, *chip_low_bat = NULL;
static lv_obj_t *bottom = NULL;
static lv_obj_t *val_max = NULL, *val_avg = NULL, *val_min = NULL;
static int shown_palette = -1;

static lv_obj_t *reading(lv_obj_t *parent, int x, const char *name, lv_color_t color)
{
    lv_obj_t *box = ui_obj(parent);
    lv_obj_set_size(box, 100, 20);
    lv_obj_set_pos(box, x, 11);
    lv_obj_set_flex_flow(box, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(box, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(box, 4, 0);
    lv_obj_t *dot = ui_obj(box);
    lv_obj_set_size(dot, 6, 6);
    lv_obj_set_style_radius(dot, 3, 0);
    lv_obj_set_style_bg_color(dot, color, 0);
    lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
    ui_label(box, &ui_font_cn12, UI_COLOR_SUB, name);
    return ui_label(box, &ui_font_num15, color, "--.-°");
}

void hud_create()
{
    lv_obj_t *scr = lv_scr_act();
    // 右上角：色板
    chip_palette = ui_obj(scr);
    lv_obj_set_size(chip_palette, LV_SIZE_CONTENT, 19);
    lv_obj_set_style_bg_color(chip_palette, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(chip_palette, 115, 0);
    lv_obj_set_style_radius(chip_palette, 10, 0);
    lv_obj_set_style_pad_hor(chip_palette, 5, 0);
    lv_obj_set_flex_flow(chip_palette, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(chip_palette, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(chip_palette, 4, 0);
    chip_bar = ui_palette_bar_create(chip_palette, 16, 6);
    chip_name = ui_label(chip_palette, &ui_font_cn12, UI_COLOR_TEXT, "");
    lv_obj_align(chip_palette, LV_ALIGN_TOP_RIGHT, -6, 5);

    // 低电量提示（只在未充电且电量 ≤15% 时出现）
    chip_low = ui_obj(scr);
    lv_obj_set_size(chip_low, LV_SIZE_CONTENT, 19);
    lv_obj_set_style_bg_color(chip_low, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(chip_low, 115, 0);
    lv_obj_set_style_radius(chip_low, 10, 0);
    lv_obj_set_style_pad_hor(chip_low, 5, 0);
    lv_obj_set_flex_flow(chip_low, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(chip_low, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    chip_low_bat = ui_battery_create(chip_low);
    lv_obj_add_flag(chip_low, LV_OBJ_FLAG_HIDDEN);

    // 底部读数条
    bottom = lv_img_create(scr);
    lv_img_set_src(bottom, &hud_shade_bottom);
    lv_obj_set_size(bottom, 320, 34); // 图片比对象小时会自动平铺
    lv_obj_align(bottom, LV_ALIGN_BOTTOM_LEFT, 0, 0);
    val_max = reading(bottom, 14, "最高", UI_COLOR_HOT);
    val_avg = reading(bottom, 118, "平均", UI_COLOR_TEXT);
    val_min = reading(bottom, 222, "最低", UI_COLOR_COLD);
    hud_update();
}

static void set_temp(lv_obj_t *lbl, float v)
{
    char buf[16];
    snprintf(buf, sizeof(buf), "%.1f°", v);
    lv_label_set_text(lbl, buf);
}

// 在 thread_app 里每 40ms 调用（已加锁）
void hud_update()
{
    if (bottom == NULL)
        return;
    bool main_page = current_mode == MODE_MAINPAGE;
    bool readable = cameraUtils.connected;

    // 视频画面对象是连上模组后才创建的，会盖在前面创建的对象上面，这里把叠加层提到最上
    if (videoPlayer.img_obj && lv_obj_is_valid(videoPlayer.img_obj) &&
        lv_obj_get_index(videoPlayer.img_obj) > lv_obj_get_index(bottom))
    {
        lv_obj_move_foreground(bottom);
        lv_obj_move_foreground(chip_palette);
        lv_obj_move_foreground(chip_low);
    }

    if (main_page && readable)
    {
        lv_obj_clear_flag(bottom, LV_OBJ_FLAG_HIDDEN);
        set_temp(val_max, cameraUtils.lastResult.maxTemperature);
        set_temp(val_avg, cameraUtils.lastResult.averageTemperature);
        set_temp(val_min, cameraUtils.lastResult.minTemperature);
    }
    else
        lv_obj_add_flag(bottom, LV_OBJ_FLAG_HIDDEN);

    if (readable)
        lv_obj_clear_flag(chip_palette, LV_OBJ_FLAG_HIDDEN);
    else
        lv_obj_add_flag(chip_palette, LV_OBJ_FLAG_HIDDEN); // 开机画面期间不显示
    if ((int)globalSettings.colorPalette != shown_palette)
    {
        shown_palette = globalSettings.colorPalette;
        ui_palette_bar_set(chip_bar, shown_palette);
        lv_label_set_text(chip_name, ui_palette_names[shown_palette % UI_PALETTE_COUNT]);
    }

    int pct = battery_get_percent();
    bool low = readable && pct >= 0 && pct <= 15 && !battery_is_charging() && current_mode != MODE_MAINMENU;
    if (low)
    {
        ui_battery_set(chip_low_bat, pct, false);
        lv_obj_clear_flag(chip_low, LV_OBJ_FLAG_HIDDEN);
        lv_obj_align_to(chip_low, chip_palette, LV_ALIGN_OUT_LEFT_MID, -4, 0);
    }
    else
        lv_obj_add_flag(chip_low, LV_OBJ_FLAG_HIDDEN);
}
