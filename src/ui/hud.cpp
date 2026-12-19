// 主画面叠加层：右上角色板标签 / 低电量提示、右侧温度色标、底部 最高·平均·最低 读数
// 中心温度：模组自带的 Cal 读数与原始数据不一致，已关闭，改为这里绘制（数据见 main.cpp）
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
static lv_obj_t *scale = NULL, *scale_bar = NULL, *scale_max = NULL, *scale_min = NULL;
static int scale_palette = -1;
static lv_obj_t *center_h = NULL, *center_v = NULL, *center_tag = NULL;

static lv_obj_t *plain_rect(lv_obj_t *parent, int x, int y, int w, int h, lv_color_t c, lv_opa_t opa)
{
    lv_obj_t *o = ui_obj(parent);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_set_style_bg_color(o, c, 0);
    lv_obj_set_style_bg_opa(o, opa, 0);
    return o;
}

// 十字线：白线下面垫一条半透明黑边（不用 outline：1px 细线画 outline 时 LVGL 会崩）
// 返回容器，(x, y) 为容器左上角，len 为线长，horizontal 表示横线
static lv_obj_t *cross_line(lv_obj_t *parent, int x, int y, int len, bool horizontal)
{
    lv_obj_t *box = ui_obj(parent);
    lv_obj_set_pos(box, x, y);
    lv_obj_set_size(box, horizontal ? len + 2 : 3, horizontal ? 3 : len + 2);
    plain_rect(box, 0, 0, horizontal ? len + 2 : 3, horizontal ? 3 : len + 2, lv_color_black(), 110);
    plain_rect(box, 1, 1, horizontal ? len : 1, horizontal ? 1 : len, lv_color_white(), LV_OPA_COVER);
    lv_obj_add_flag(box, LV_OBJ_FLAG_HIDDEN);
    return box;
}

// 色标两端的温度小标签：半透明黑底，便于在亮画面上看清
static lv_obj_t *scale_label(lv_obj_t *parent, lv_color_t color)
{
    lv_obj_t *l = ui_label(parent, &ui_font_num11, color, "--.-");
    lv_obj_set_style_bg_color(l, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(l, 130, 0);
    lv_obj_set_style_radius(l, 4, 0);
    lv_obj_set_style_pad_hor(l, 3, 0);
    lv_obj_set_style_pad_ver(l, 1, 0);
    return l;
}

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

    // 中心十字 + 温度（数据来自模组原始温度数据，与照片一致）
    center_h = cross_line(scr, 160 - 9, 120 - 1, 17, true);
    center_v = cross_line(scr, 160 - 1, 120 - 9, 17, false);
    center_tag = scale_label(scr, UI_COLOR_TEXT);
    lv_obj_set_style_text_font(center_tag, &ui_font_num15, 0);
    lv_obj_set_pos(center_tag, 168, 120 - 26);
    lv_obj_add_flag(center_tag, LV_OBJ_FLAG_HIDDEN);

    // 右侧温度色标：色带上端=画面最高温，下端=最低温（模组按画面温度范围自动拉伸色板）
    scale = ui_obj(scr);
    lv_obj_set_size(scale, 40, 172);
    lv_obj_align(scale, LV_ALIGN_TOP_RIGHT, -4, 28);
    scale_max = scale_label(scale, UI_COLOR_HOT);
    lv_obj_align(scale_max, LV_ALIGN_TOP_RIGHT, 0, 0);
    lv_obj_t *frame = ui_obj(scale);
    lv_obj_set_size(frame, 10, 132);
    lv_obj_align(frame, LV_ALIGN_TOP_RIGHT, -2, 19);
    lv_obj_set_style_bg_color(frame, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(frame, 140, 0);
    lv_obj_set_style_radius(frame, 3, 0);
    scale_bar = ui_palette_bar_create(frame, 6, 128);
    lv_obj_center(scale_bar);
    scale_min = scale_label(scale, UI_COLOR_COLD);
    lv_obj_align(scale_min, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
    lv_obj_add_flag(scale, LV_OBJ_FLAG_HIDDEN);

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
        lv_obj_move_foreground(scale);
        lv_obj_move_foreground(center_h);
        lv_obj_move_foreground(center_v);
        lv_obj_move_foreground(center_tag);
    }

    if (main_page && readable && globalSettings.enableCenterValueDisplay && cameraUtils.centerValid)
    {
        char buf[16];
        snprintf(buf, sizeof(buf), "%.1f°", cameraUtils.lastCenterTemperature);
        lv_label_set_text(center_tag, buf);
        lv_obj_clear_flag(center_h, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(center_v, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(center_tag, LV_OBJ_FLAG_HIDDEN);
    }
    else
    {
        lv_obj_add_flag(center_h, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(center_v, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(center_tag, LV_OBJ_FLAG_HIDDEN);
    }

    // 曲线图表放在右侧时让开，避免重叠
    bool graph_right = globalSettings.enableGraph && (globalSettings.graphPos == 1 || globalSettings.graphPos == 2);
    if (main_page && readable && globalSettings.showScaleBar && !graph_right)
    {
        lv_obj_clear_flag(scale, LV_OBJ_FLAG_HIDDEN);
        if ((int)globalSettings.colorPalette != scale_palette)
        {
            scale_palette = globalSettings.colorPalette;
            ui_palette_bar_set(scale_bar, scale_palette);
        }
        char buf[16];
        snprintf(buf, sizeof(buf), "%.1f", cameraUtils.lastResult.maxTemperature);
        lv_label_set_text(scale_max, buf);
        snprintf(buf, sizeof(buf), "%.1f", cameraUtils.lastResult.minTemperature);
        lv_label_set_text(scale_min, buf);
    }
    else
        lv_obj_add_flag(scale, LV_OBJ_FLAG_HIDDEN);

    if (main_page && readable)
    {
        lv_obj_clear_flag(bottom, LV_OBJ_FLAG_HIDDEN);
        set_temp(val_max, cameraUtils.lastResult.maxTemperature);
        set_temp(val_avg, cameraUtils.lastResult.averageTemperature);
        set_temp(val_min, cameraUtils.lastResult.minTemperature);
    }
    else
        lv_obj_add_flag(bottom, LV_OBJ_FLAG_HIDDEN);

    if (readable && current_mode != MODE_MAINMENU) // 主菜单时右上角让给电池卡片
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
