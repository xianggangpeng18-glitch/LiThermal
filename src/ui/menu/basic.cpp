// 相机设置卡片（伪彩色板 / 温度标记 / 曲线图表）
#include "my_main.h"
#include "ui_theme.h"
#include "ui_settings_list.h"
static MyCard mycardMenuBasic;
static lv_obj_t *list_basic = NULL;

static const char *const opt_size[] = {"小", "大"};
static const char *const opt_interval[] = {"40 毫秒", "100 毫秒", "0.5 秒", "1 秒", "2 秒", "5 秒", "10 秒"};
static const char *const opt_pos[] = {"左上", "右上", "右下", "左下"};

static void card_settings_disp(lv_obj_t *card)
{
    lv_obj_t *list = list_basic = slist_create(card, "相机设置");
    slist_add_choice(list, "伪彩色板", ui_palette_names, UI_PALETTE_COUNT, []()
                     { return (int)globalSettings.colorPalette; }, [](int v)
                     { globalSettings.colorPalette = v; }, true); // main.cpp 检测到变化后发给模组
    slist_add_switch(list, "最高温标记", []()
                     { return (bool)globalSettings.enableMaxValueDisplay; }, [](bool v)
                     { globalSettings.enableMaxValueDisplay = v; ui_crosshairs_updateVisibility(); });
    slist_add_switch(list, "最低温标记", []()
                     { return (bool)globalSettings.enableMinValueDisplay; }, [](bool v)
                     { globalSettings.enableMinValueDisplay = v; ui_crosshairs_updateVisibility(); });
    slist_add_switch(list, "中心温度", []()
                     { return (bool)globalSettings.enableCenterValueDisplay; }, [](bool v)
                     { globalSettings.enableCenterValueDisplay = v; });
    slist_add_switch(list, "温度曲线图表", []()
                     { return (bool)globalSettings.enableGraph; }, [](bool v)
                     { globalSettings.enableGraph = v; widget_graph_updateSettings(); });
    slist_add_choice(list, "图表尺寸", opt_size, 2, []()
                     { return (int)globalSettings.graphSize; }, [](int v)
                     { globalSettings.graphSize = v; widget_graph_updateSettings(); });
    slist_add_choice(list, "图表刷新间隔", opt_interval, 7, []()
                     { return (int)globalSettings.graphRefreshInterval; }, [](int v)
                     { globalSettings.graphRefreshInterval = v; widget_graph_updateSettings(); });
    slist_add_choice(list, "图表位置", opt_pos, 4, []()
                     { return (int)globalSettings.graphPos; }, [](int v)
                     { globalSettings.graphPos = v; widget_graph_updateSettings(); });
}

#define MENU_BASIC_CARD_WIDTH 300
#define MENU_BASIC_CARD_HEIGHT 200
#define MENU_BASIC_CARD_POS_Y 30

void menu_basic_show()
{
    mycardMenuBasic.create(lv_layer_top(), 0, MENU_BASIC_CARD_POS_Y, MENU_BASIC_CARD_WIDTH, MENU_BASIC_CARD_HEIGHT, LV_ALIGN_TOP_MID);
    card_settings_disp(mycardMenuBasic.obj);
    lv_group_focus_obj(lv_obj_get_child(list_basic, 0));
    mycardMenuBasic.show();
}

void menu_basic_hide()
{
    slist_leave(list_basic);
    list_basic = NULL;
    mycardMenuBasic.del();
    settings_save();
}
