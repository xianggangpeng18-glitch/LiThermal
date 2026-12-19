// 系统设置卡片
#include "my_main.h"
#include "ui_theme.h"
#include "ui_settings_list.h"
static MyCard mycardMenuSystem;
static lv_obj_t *list_system = NULL;
static lv_obj_t *lbl_info = NULL;

#define MENU_SYSTEM_CARD_WIDTH 300
#define MENU_SYSTEM_CARD_HEIGHT 200
#define MENU_SYSTEM_CARD_POS_Y 30
#define FACTORY_RESET_PRESSES 4
static int factory_reset_cnt;

int battery_get_percent();
int battery_get_mv();

static void update_info()
{
    if (lbl_info == NULL)
        return;
    int mv = battery_get_mv(); // 用电量模块缓存的值，避免和它抢串口
    int pct = battery_get_percent();
    char bat[32];
    if (mv > 0 && pct >= 0)
        snprintf(bat, sizeof(bat), "%d.%02dV  %d%%", mv / 1000, (mv % 1000) / 10, pct);
    else
        snprintf(bat, sizeof(bat), "--");
    lv_label_set_text_fmt(lbl_info, "电池 %s  ·  亮度 %d%%\n作者：小李电子实验室 · 开源协议 GPL 3.0\nHONGKONG 定制界面",
                          bat, (int)globalSettings.brightness * 100 / 255);
}

static void card_menu_system_construct(lv_obj_t *card)
{
    factory_reset_cnt = FACTORY_RESET_PRESSES;
    lv_obj_t *list = list_system = slist_create(card, "系统设置");
    slist_add_switch(list, "照片保留界面", []()
                     { return (bool)globalSettings.preserveUI; }, [](bool v)
                     { globalSettings.preserveUI = v; });
    slist_add_switch(list, "使用模组内置准星", []()
                     { return (bool)globalSettings.use4117Cursors; }, [](bool v)
                     { globalSettings.use4117Cursors = v; });
    slist_add_switch(list, "拍照动画反色", []()
                     { return (bool)globalSettings.useBlackFlashBang; }, [](bool v)
                     { globalSettings.useBlackFlashBang = v; });
    slist_add_action(list, "手动清除噪声", "执行 ›", [](lv_event_t *e)
                     {
        cameraUtils.calibrateManually();
        ui_toast("已清除噪声"); });
    slist_add_action(list, "恢复默认设置", "连按 4 次", [](lv_event_t *e)
                     {
        lv_obj_t *row = lv_event_get_target(e);
        --factory_reset_cnt;
        if (factory_reset_cnt <= 0)
        {
            factory_reset_cnt = FACTORY_RESET_PRESSES;
            settings_default();
            settings_save();
            slist_set_value_text(row, "已恢复");
            slist_refresh(list_system);
            widget_graph_updateSettings();
            ui_crosshairs_updateVisibility();
            Backlight_set(globalSettings.brightness);
            ui_toast("已恢复默认设置");
        }
        else
        {
            char buf[24];
            snprintf(buf, sizeof(buf), "再按 %d 次", factory_reset_cnt);
            slist_set_value_text(row, buf);
        } }, true);
    lbl_info = slist_add_note(list, "");
    update_info();
}

void menu_system_show()
{
    mycardMenuSystem.create(lv_layer_top(), 0, MENU_SYSTEM_CARD_POS_Y, MENU_SYSTEM_CARD_WIDTH, MENU_SYSTEM_CARD_HEIGHT, LV_ALIGN_TOP_MID);
    card_menu_system_construct(mycardMenuSystem.obj);
    lv_group_focus_obj(lv_obj_get_child(list_system, 0));
    mycardMenuSystem.show(CARD_ANIM_FLY_UP);
}

void menu_system_hide()
{
    slist_leave(list_system);
    list_system = NULL;
    lbl_info = NULL;
    mycardMenuSystem.del(CARD_ANIM_FLY_DOWN);
    settings_save();
}
