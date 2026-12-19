// 相机设置卡片（伪彩色板 / 温度标记 / 曲线图表）
#include "my_main.h"
#include "ui_theme.h"
#include "ui_settings_list.h"
static MyCard mycardMenuBasic;
static lv_obj_t *list_basic = NULL;

static const char *const opt_size[] = {"小", "大"};
static const char *const opt_interval[] = {"40 毫秒", "100 毫秒", "0.5 秒", "1 秒", "2 秒", "5 秒", "10 秒"};
static const char *const opt_pos[] = {"左上", "右上", "右下", "左下"};
// 发射率：被测物表面越“亮”（金属）越低。模组出厂按测人体设为 0.98
static const char *const opt_emis[] = {"人体皮肤 0.98", "哑光表面 0.95", "塑料木材 0.90", "氧化金属 0.80", "半光金属 0.50"};
static const int val_emis[] = {98, 95, 90, 80, 50};
static const char *const opt_dist[] = {"30 厘米", "50 厘米", "1 米", "2 米"};
static const int val_dist[] = {30, 50, 100, 200};
#define N_EMIS 5
#define N_DIST 4
static int index_of(const int *vals, int n, int v)
{
    int best = 0;
    for (int i = 1; i < n; ++i)
        if (abs(vals[i] - v) < abs(vals[best] - v))
            best = i;
    return best;
}

static void card_settings_disp(lv_obj_t *card)
{
    lv_obj_t *list = list_basic = slist_create(card, "相机设置");
    slist_add_choice(list, "伪彩色板", ui_palette_names, UI_PALETTE_COUNT, []()
                     { return (int)globalSettings.colorPalette; }, [](int v)
                     { globalSettings.colorPalette = v; }, true); // main.cpp 检测到变化后发给模组
    slist_add_choice(list, "发射率", opt_emis, N_EMIS, []()
                     { return index_of(val_emis, N_EMIS, globalSettings.emissivity); }, [](int v)
                     { globalSettings.emissivity = val_emis[v]; }); // 退出菜单后由 main.cpp 发给模组
    slist_add_choice(list, "测温距离", opt_dist, N_DIST, []()
                     { return index_of(val_dist, N_DIST, globalSettings.distanceCm); }, [](int v)
                     { globalSettings.distanceCm = val_dist[v]; });
    slist_add_switch(list, "温度色标", []()
                     { return (bool)globalSettings.showScaleBar; }, [](bool v)
                     { globalSettings.showScaleBar = v; });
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
