#include <my_main.h>
#include "ui_theme.h"

// 处理中键按下事件
#define MENU_BUTTON_2_BOX_WIDHT 230
#define MENU_BUTTON_2_BOX_HEIGHT 136
#define MENU_BUTTON_2_BOX_Y_SHOW 30
#define MENU_BUTTON_2_BUTTON_WIDTH_DEFAULT 60
#define MENU_BUTTON_2_BUTTON_HEIGHT_DEFAULT 100
#define MENU_BUTTON_2_BUTTON_WIDTH_FOCUSED 70
#define MENU_BUTTON_2_BUTTON_HEIGHT_FOCUSED 110
static MyCard card_menuPage;
static bool close_for_opening_submenu = false;
static int selected_menu_number = -1;
static bool expanded = false;

static lv_obj_t *menu_sub_label[3];
static void menu_sub_refresh(int i);

void event_button_clicked_cb(lv_event_t *e)
{
    lv_obj_t *target = lv_event_get_target(e);
    int code = e->code;
    int id = reinterpret_cast<int>(e->user_data);
    switch (code)
    {
    case LV_EVENT_CLICKED:
        selected_menu_number = id;
        close_for_opening_submenu = true;
        break;
    case LV_EVENT_FOCUSED:
        if (target->being_deleted)
            break;
        menu_sub_refresh(id);
        if (lv_obj_is_valid(menu_sub_label[id]))
            lv_obj_fade_in(menu_sub_label[id], 300, 0);
        if (expanded)
            lv_anim_size(target, MENU_BUTTON_2_BUTTON_WIDTH_FOCUSED, MENU_BUTTON_2_BUTTON_HEIGHT_FOCUSED, 500, 0);
        break;
    case LV_EVENT_DEFOCUSED:
        // 菜单被删除时 LVGL 还会发 DEFOCUSED：这时小字可能已释放，按钮的动画也已清掉，不能再加动画
        if (target->being_deleted)
            break;
        if (lv_obj_is_valid(menu_sub_label[id]))
            lv_obj_fade_out(menu_sub_label[id], 200, 0);
        if (expanded)
            lv_anim_size(target, MENU_BUTTON_2_BUTTON_WIDTH_DEFAULT, MENU_BUTTON_2_BUTTON_HEIGHT_DEFAULT, 500, 0);
        break;
    default:
        break;
    }
}

// 选中卡片下方的小字：相册张数 / 当前色板 / 亮度
static void menu_sub_refresh(int i)
{
    if (menu_sub_label[i] == NULL || !lv_obj_is_valid(menu_sub_label[i]))
        return;
    if (i == 0)
        lv_label_set_text_fmt(menu_sub_label[i], "%d 张", getTotalImages());
    else if (i == 1)
        lv_label_set_text(menu_sub_label[i], ui_palette_names[globalSettings.colorPalette % UI_PALETTE_COUNT]);
    else
        lv_label_set_text_fmt(menu_sub_label[i], "亮度 %d%%", (int)globalSettings.brightness * 100 / 255);
}

static lv_obj_t *menu_card(lv_obj_t *parent, int id, const char *icon, const char *name)
{
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_remove_style_all(btn);
    lv_obj_set_size(btn, MENU_BUTTON_2_BUTTON_WIDTH_DEFAULT, MENU_BUTTON_2_BUTTON_HEIGHT_DEFAULT);
    lv_obj_add_flag(btn, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
    lv_obj_clear_flag(btn, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(btn, 12, 0);
    // 未选中：半透明磨砂卡片，透出后面的画面
    lv_obj_set_style_bg_opa(btn, 34, 0);
    lv_obj_set_style_bg_color(btn, lv_color_white(), 0);
    lv_obj_set_style_border_width(btn, 1, 0);
    lv_obj_set_style_border_color(btn, lv_color_white(), 0);
    lv_obj_set_style_border_opa(btn, 30, 0);
    lv_obj_set_style_bg_opa(btn, 215, LV_STATE_FOCUSED);
    lv_obj_set_style_border_opa(btn, LV_OPA_COVER, LV_STATE_FOCUSED);
    lv_obj_set_style_text_color(btn, UI_COLOR_SUB, 0);
    // 选中：琥珀描边 + 发光 + 暖色渐变底
    lv_obj_set_style_bg_color(btn, lv_color_hex(0x3B2A1B), LV_STATE_FOCUSED);
    lv_obj_set_style_bg_grad_color(btn, lv_color_hex(0x261B12), LV_STATE_FOCUSED);
    lv_obj_set_style_bg_grad_dir(btn, LV_GRAD_DIR_VER, LV_STATE_FOCUSED);
    lv_obj_set_style_border_width(btn, 2, LV_STATE_FOCUSED);
    lv_obj_set_style_border_color(btn, UI_COLOR_ACCENT, LV_STATE_FOCUSED);
    lv_obj_set_style_shadow_width(btn, 14, LV_STATE_FOCUSED);
    lv_obj_set_style_shadow_color(btn, UI_COLOR_ACCENT, LV_STATE_FOCUSED);
    lv_obj_set_style_shadow_opa(btn, 140, LV_STATE_FOCUSED);
    lv_obj_set_style_text_color(btn, UI_COLOR_ACCENT, LV_STATE_FOCUSED);

    lv_obj_t *ic = lv_label_create(btn); // 图标颜色继承按钮的 text_color
    lv_label_set_text(ic, icon);
    lv_obj_set_style_text_font(ic, &ui_font_fontawesome24, 0);
    lv_obj_align(ic, LV_ALIGN_TOP_MID, 0, 14);

    lv_obj_t *nm = ui_label(btn, &ui_font_cn14, lv_color_hex(0xDADDE5), name);
    lv_obj_align(nm, LV_ALIGN_TOP_MID, 0, 47);

    menu_sub_label[id] = ui_label(btn, &ui_font_cn12, UI_COLOR_SUB, "");
    lv_obj_align(menu_sub_label[id], LV_ALIGN_TOP_MID, 0, 70);
    lv_obj_set_style_opa(menu_sub_label[id], 0, 0);

    lv_obj_add_event_cb(btn, event_button_clicked_cb, LV_EVENT_ALL, reinterpret_cast<void *>(id));
    return btn;
}

void menu_button_2_construct(lv_obj_t *parent)
{
    lv_obj_remove_style_all(parent);
    ui_style_glass(parent, 16, 165);
    lv_obj_set_align(parent, LV_ALIGN_TOP_MID);
    lv_obj_set_flex_flow(parent, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(parent, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
    lv_obj_set_style_pad_bottom(parent, 12, 0);
    lv_obj_set_style_pad_column(parent, 8, 0);
    lv_obj_clear_flag(parent, LV_OBJ_FLAG_SCROLLABLE);
    // 图标沿用原字体里的 相册 / 相机 / 齿轮
    menu_card(parent, 0, "\xEF\x80\xBE", "相册");
    menu_card(parent, 1, "\xEF\x80\xB0", "相机设置");
    menu_card(parent, 2, "\xEF\x80\x93", "系统设置");
}

static void card_menuPage_create()
{
    if (card_menuPage.obj == NULL || lv_obj_is_valid(card_menuPage.obj) == false)
    {
        card_menuPage.create(lv_layer_sys(), -50, 0, 0, 0, LV_ALIGN_TOP_MID);
        card_menuPage.show(CARD_ANIM_NONE);
        menu_button_2_construct(card_menuPage.obj);
        lv_group_focus_obj(lv_obj_get_child(card_menuPage.obj, 0));
    }
}
void menu_gallery_show();
void menu_gallery_loop(bool has_hal_go_back_event);
void menu_basic_show();
void menu_basic_hide();
void menu_system_show();
void menu_system_hide();

void refresh_menu_key()
{
    if (expanded == false)
    {
        if (HAL::key_press_event[1] == true)
        {
            HAL::key_press_event[1] = false;
            switch (current_mode)
            {
            case MODE_MAINPAGE:
                expanded = true;
                close_for_opening_submenu = false;
                LOCKLV();
                card_menuPage_create();
                lv_anim_size(card_menuPage.obj, MENU_BUTTON_2_BOX_WIDHT, MENU_BUTTON_2_BOX_HEIGHT, 500, 0);
                lv_anim_move(card_menuPage.obj, 0, MENU_BUTTON_2_BOX_Y_SHOW, 500, 0);
                current_mode = MODE_MAINMENU;
                UNLOCKLV();
                break;
            case MODE_GALLERY:
            case MODE_GALLERY_MENU:
                menu_gallery_loop(true);            // 在这里处理事件
                break;
            case MODE_CAMERA_SETTINGS:
                LOCKLV();
                menu_basic_hide();
                UNLOCKLV();
                current_mode = MODE_MAINPAGE;
                break;
            case MODE_SYSTEM_SETTINGS:
                LOCKLV();
                menu_system_hide();
                UNLOCKLV();
                current_mode = MODE_MAINPAGE;
                break;
            default:
                break;
            }
        }
        else
        {
            if (card_menuPage.obj != NULL && lv_obj_is_valid(card_menuPage.obj))
            {
                if (lv_obj_get_width(card_menuPage.obj) == 0)
                {
                    // 已收起，删除widget
                    LOCKLV();
                    lv_obj_del_delayed(card_menuPage.obj, 500);
                    card_menuPage.obj = NULL;
                    UNLOCKLV();
                }
            }
        }
    }
    else
    {
        if (close_for_opening_submenu || (HAL::key_press_event[1] == true))
        {
            if (close_for_opening_submenu == false)
            {
                current_mode = MODE_MAINPAGE;
            }
            else
            {
                switch (selected_menu_number)
                {
                case 0:
                    current_mode = MODE_GALLERY;
                    menu_gallery_show();        // 这里不需要锁定UI线程
                    break;
                case 1:
                    current_mode = MODE_CAMERA_SETTINGS;
                    LOCKLV();
                    menu_basic_show();
                    UNLOCKLV();
                    break;
                case 2:
                    current_mode = MODE_SYSTEM_SETTINGS;
                    LOCKLV();
                    menu_system_show();
                    UNLOCKLV();
                    break;
                default:
                    current_mode = MODE_MAINPAGE;
                    break;
                }
            }
            selected_menu_number = -1;
            close_for_opening_submenu = false;
            HAL::key_press_event[1] = false;
            expanded = false;
            LOCKLV();
            lv_anim_size(card_menuPage.obj, 0, 0, 500, 0);
            lv_anim_move(card_menuPage.obj, -50, 0, 500, 0);
            UNLOCKLV();
        }
    }
}