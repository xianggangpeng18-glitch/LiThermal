#include <my_main.h>
#include "ui_theme.h"
#define BATTERY_CARD_SHOW_Y -13
#define BATTERY_CARD_HIDE_Y -43
#define BATTERY_CARD_WIDTH 70
#define BATTERY_CARD_HEIGHT 33
#define BATTERY_CARD_X (320 - BATTERY_CARD_WIDTH - 8)

// ---------------- 可调参数 ----------------
// 采样周期：battery_card_check() 每 25ms 调用一次，40 次 = 1 秒
#define BATTERY_SAMPLE_TICKS 40
// 电压校准偏移(mV)：单片机测的是它自己的供电电压，可能比电池两端低（经过二极管/LDO）。
// 校准方法：万用表量电池两端电压，减去屏幕显示的电压，把差值填到这里。
#define BATTERY_VOLTAGE_OFFSET_MV 15  // 实测：万用表 3.770V，屏幕 3.75~3.76V
// 带载压降补偿(mV)：工作时电流会把电压拉低，测得电压 + 此值后再查表。
// 校准方法：充满后拔掉充电器开机，若显示明显低于 100%，适当调大。
#define BATTERY_LOAD_COMP_MV 0
// 充电时电压会虚高，查表前减去此值(mV)
#define BATTERY_CHARGE_COMP_MV 150
// 充电时测得电压超过此值(mV)就不可信了（实测插着 USB 可到 4.6~4.7V），
// 这时电量保持充电前的数值，只显示充电状态
#define BATTERY_CHARGE_TRUST_MV 4300
// 不充电时超过此值视为读错
#define BATTERY_MAX_VALID_MV 4400
// 低电量阈值(%)：低于此值电量显示为红色
#define BATTERY_LOW_PERCENT 15
// 低电压自动关机：滤波后电压低于此值(mV)并持续 N 秒(未充电)，则关机保护电池。设为 0 关闭
// 电池放电截止约 3.0V，建议 3200（留 0.2V 余量，赶在保护板硬断电之前正常关机）。
// 已校准（偏移 +15mV），启用 3200mV 低压关机
#define BATTERY_CUTOFF_MV 3200
#define BATTERY_CUTOFF_SECONDS 15
// -----------------------------------------

static MyCard card_Battery;
static lv_obj_t *lbl_battery = NULL;
static bool expanded = false;

// 单节锂电池 电压(mV) -> 电量(%) 对照表，电压从高到低
static const struct
{
    int16_t mv;
    int8_t percent;
} ocv_table[] = {
    {4180, 100}, {4100, 92}, {4050, 86}, {4000, 80}, {3950, 72},
    {3900, 64}, {3860, 56}, {3830, 48}, {3800, 40}, {3780, 33},
    {3760, 26}, {3740, 20}, {3710, 14}, {3680, 9},  {3640, 5},
    {3550, 3},  {3450, 2},  {3350, 1},  {3200, 0},
};
#define OCV_TABLE_SIZE (sizeof(ocv_table) / sizeof(ocv_table[0]))

static int voltage_to_percent(int mv)
{
    if (mv >= ocv_table[0].mv)
        return 100;
    for (unsigned i = 1; i < OCV_TABLE_SIZE; ++i)
    {
        if (mv >= ocv_table[i].mv)
        {
            // 两点之间线性插值
            int dv = ocv_table[i - 1].mv - ocv_table[i].mv;
            int dp = ocv_table[i - 1].percent - ocv_table[i].percent;
            return ocv_table[i].percent + (mv - ocv_table[i].mv) * dp / dv;
        }
    }
    return 0;
}

// 中值滤波去掉偶发的跳变，再做一阶低通，让显示稳定
#define MEDIAN_SIZE 5
static int median_buf[MEDIAN_SIZE];
static int median_count = 0;
static int median_pos = 0;
static int filtered_mv = -1;

static int filter_voltage(int mv)
{
    median_buf[median_pos] = mv;
    median_pos = (median_pos + 1) % MEDIAN_SIZE;
    if (median_count < MEDIAN_SIZE)
        ++median_count;
    int sorted[MEDIAN_SIZE];
    for (int i = 0; i < median_count; ++i)
        sorted[i] = median_buf[i];
    for (int i = 1; i < median_count; ++i) // 插入排序
    {
        int v = sorted[i], j = i - 1;
        while (j >= 0 && sorted[j] > v)
        {
            sorted[j + 1] = sorted[j];
            --j;
        }
        sorted[j + 1] = v;
    }
    int med = sorted[median_count / 2];
    if (filtered_mv < 0)
        filtered_mv = med;
    else
        filtered_mv += (med - filtered_mv) / 4;
    return filtered_mv;
}

static int shown_percent = -1;
static int shown_mv = -1;
static bool shown_charging = false;

static void battery_card_construct(lv_obj_t *parent)
{
    ui_style_glass(parent, 10, 170);
    lbl_battery = ui_battery_create(parent); // 电池图标 + 百分比
    lv_obj_align(lbl_battery, LV_ALIGN_BOTTOM_MID, 0, -2);
}

static void battery_card_update_label()
{
    if (lbl_battery == NULL || lv_obj_is_valid(lbl_battery) == false || (shown_percent < 0 && !shown_charging))
        return;
    ui_battery_set(lbl_battery, shown_percent, shown_charging);
}

// 给主画面低电量提示用；还没采到数据时返回 -1
int battery_get_percent() { return shown_percent; }
int battery_get_mv() { return shown_mv; } // 滤波后的电压
bool battery_is_charging() { return shown_charging; }

static void battery_card_create()
{
    if (card_Battery.obj == NULL || lv_obj_is_valid(card_Battery.obj) == false)
    {
        card_Battery.obj = NULL;
        card_Battery.create(lv_layer_sys(), BATTERY_CARD_X, BATTERY_CARD_HIDE_Y, BATTERY_CARD_WIDTH, BATTERY_CARD_HEIGHT, LV_ALIGN_TOP_LEFT);
        card_Battery.show(CARD_ANIM_NONE);
        battery_card_construct(card_Battery.obj);
        battery_card_update_label();
    }
}

/// @brief 采样一次电池状态并更新显示用的百分比
/// @return 显示内容是否变化
static bool battery_sample()
{
    static int low_seconds = 0;
    bool charging = PowerManager_isCharging();
    int mv = PowerManager_getBatteryVoltage();
    if (mv <= 0)
        return false;
    mv += BATTERY_VOLTAGE_OFFSET_MV;
    if (!charging && mv > BATTERY_MAX_VALID_MV)
        return false;
    // 充电状态变化时清空滤波，避免充电时的虚高电压带到放电里（反之亦然）
    static bool last_charging = false;
    if (charging != last_charging)
    {
        last_charging = charging;
        median_count = 0;
        median_pos = 0;
        filtered_mv = -1;
    }
    int v = filter_voltage(mv);
    int percent;
    if (charging && v > BATTERY_CHARGE_TRUST_MV)
        percent = shown_percent; // 电压不可信：保持充电前的电量（还没有时为 -1，显示 --%）
    else
        percent = voltage_to_percent(charging ? v - BATTERY_CHARGE_COMP_MV : v + BATTERY_LOAD_COMP_MV);

    // 防抖：放电时电量只降不升，充电时只升不降，避免数字来回跳
    // 首次采样或充电状态切换时直接采用新值
    bool keep_trend = (shown_percent >= 0 && percent >= 0 && charging == shown_charging);
    if (keep_trend && !charging && percent > shown_percent)
        percent = shown_percent;
    if (keep_trend && charging && percent < shown_percent)
        percent = shown_percent;
    if (charging && percent >= 100)
        percent = 99; // 还在恒流阶段，不显示满电

    // 低电压保护
    if (BATTERY_CUTOFF_MV > 0 && !charging && median_count >= MEDIAN_SIZE && v < BATTERY_CUTOFF_MV)
    {
        if (++low_seconds >= BATTERY_CUTOFF_SECONDS * 1000 / (BATTERY_SAMPLE_TICKS * 25))
        {
            printf("Battery low (%dmV), powering off\n", v);
            global_poweroff_request = true;
        }
    }
    else
        low_seconds = 0;

    bool changed = (percent != shown_percent) || (charging != shown_charging);
    shown_percent = percent;
    shown_mv = v;
    shown_charging = charging;
    return changed;
}

void battery_card_check()
{
    static int cnt = BATTERY_SAMPLE_TICKS;
    // 无论在哪个界面都持续采样，保证滤波数据连续、低电保护生效
    bool changed = false;
    if (++cnt >= BATTERY_SAMPLE_TICKS)
    {
        cnt = 0;
        changed = battery_sample();
    }

    if (current_mode == MODE_MAINMENU)
    {
        if (expanded == false)
        {
            expanded = true;
            LOCKLV();
            battery_card_create();
            battery_card_update_label();
            card_Battery.move(BATTERY_CARD_X, BATTERY_CARD_SHOW_Y);
            UNLOCKLV();
        }
        else if (changed)
        {
            LOCKLV();
            battery_card_update_label();
            UNLOCKLV();
        }
    }
    else
    {
        if (expanded)
        {
            expanded = false;
            LOCKLV();
            card_Battery.move(BATTERY_CARD_X, BATTERY_CARD_HIDE_Y);
            UNLOCKLV();
        }
    }
}
