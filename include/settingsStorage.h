#pragma once
#include <stdint.h>

typedef struct settingsStorage_t
{
    uint32_t __head;

    uint32_t brightness;
    uint32_t colorPalette;
    uint32_t enableGraph;
    uint32_t graphPos;
    uint32_t graphSize;
    uint32_t graphRefreshInterval;
    uint32_t enableMaxValueDisplay;
    uint32_t enableMinValueDisplay;
    uint32_t enableCenterValueDisplay;
    uint32_t preserveUI;
    uint32_t useBlackFlashBang;
    uint32_t use4117Cursors;
    uint32_t __tail;
    // ---- HONGKONG 版新增：放在 __tail 之后，旧设置文件读进来时这些为 0，不会被判成损坏 ----
    uint32_t extMagic;     // = SETTINGS_EXT_MAGIC 时下面的值有效
    uint32_t emissivity;   // 发射率 ×100（1~100）
    uint32_t distanceCm;   // 测温距离，厘米（30~200）
    uint32_t showScaleBar; // 主画面右侧温度色标
} settingsStorage_t;
extern settingsStorage_t globalSettings;
#define GRAPH_DATA_SOURCE_MAX 0
#define GRAPH_DATA_SOURCE_MIN 1

void settings_default();
void settings_load();
void settings_save();
