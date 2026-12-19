#pragma once
// 新界面（HONGKONG 定制）的统一配色、字体和小组件
// 对应网页模拟器里的样式，改这里就能整体换风格
#include <lvgl.h>

// ---------- 配色 ----------
#define UI_COLOR_ACCENT lv_color_hex(0xFF8A1F)     // 琥珀橙：焦点、开关、进度
#define UI_COLOR_PANEL lv_color_hex(0x12141B)      // 玻璃面板底色
#define UI_COLOR_CARD lv_color_hex(0x242733)       // 主菜单未选中卡片
#define UI_COLOR_ROW lv_color_hex(0x22252F)        // 列表行
#define UI_COLOR_ROW_FOCUS lv_color_hex(0x33261A)  // 列表行（选中）
#define UI_COLOR_ROW_EDIT lv_color_hex(0x3D2B1A)   // 列表行（改值中）
#define UI_COLOR_TEXT lv_color_hex(0xECEEF4)
#define UI_COLOR_SUB lv_color_hex(0x9CA0AE)
#define UI_COLOR_HINT lv_color_hex(0x8E93A2)
#define UI_COLOR_HOT lv_color_hex(0xFF6A50)        // 最高温
#define UI_COLOR_COLD lv_color_hex(0x50DCFF)       // 最低温
#define UI_COLOR_DANGER lv_color_hex(0xFF7A66)
#define UI_COLOR_OK lv_color_hex(0x7BE38F)
#define UI_COLOR_REC lv_color_hex(0xD22020)

// ---------- 字体（src/fonts 里由 tools/make_fonts.py 生成） ----------
#ifdef __cplusplus
extern "C"
{
#endif
    extern const lv_font_t ui_font_cn12;  // 中文 12px：副标题、提示
    extern const lv_font_t ui_font_cn14;  // 中文 14px：列表、菜单
    extern const lv_font_t ui_font_cn16b; // 中文 16px 粗：标题
    extern const lv_font_t ui_font_num11; // 数字 11px
    extern const lv_font_t ui_font_num15; // 数字 15px：温度读数
    extern const lv_font_t ui_font_num44; // 数字 44px：REC
#ifdef __cplusplus
}
#endif

// 去掉主题默认样式，得到一个干净、不可滚动的对象
lv_obj_t *ui_obj(lv_obj_t *parent);
// 深色玻璃面板
void ui_style_glass(lv_obj_t *obj, lv_coord_t radius = 14, lv_opa_t opa = 230);
// 文字
lv_obj_t *ui_label(lv_obj_t *parent, const lv_font_t *font, lv_color_t color, const char *text = "");

// 伪彩色板：名字 + 颜色条
#define UI_PALETTE_COUNT 15
extern const char *const ui_palette_names[UI_PALETTE_COUNT];
lv_color_t ui_palette_color(int palette, int t255);
lv_obj_t *ui_palette_bar_create(lv_obj_t *parent, lv_coord_t w, lv_coord_t h);
void ui_palette_bar_set(lv_obj_t *bar, int palette); // h > w 时画成竖条（上热下冷）

// 电池图标（外框 + 电量 + 百分比）
lv_obj_t *ui_battery_create(lv_obj_t *parent);
void ui_battery_set(lv_obj_t *battery, int percent, bool charging);

// 底部飘出的提示条，需在 LOCKLV 内调用
void ui_toast(const char *text, uint32_t show_ms = 1400);
