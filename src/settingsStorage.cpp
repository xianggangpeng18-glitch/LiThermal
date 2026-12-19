#include <my_main.h>
#define SETTINGS_HEAD 0x80000001
#define SETTINGS_TAIL 0x1715600D
#define SETTINGS_EXT_MAGIC 0x484B0001
settingsStorage_t globalSettings;
static void settings_default_ext()
{
    globalSettings.extMagic = SETTINGS_EXT_MAGIC;
    globalSettings.emissivity = 98; // 模组出厂为测体温设置的 0.98
    globalSettings.distanceCm = 100;
    globalSettings.showScaleBar = true;
}
void settings_default()
{
    globalSettings.__head = SETTINGS_HEAD;
    globalSettings.brightness = 170;
    globalSettings.colorPalette = IR_COLOR_PALETTE_DEFAULT;
    globalSettings.enableGraph = false;
    globalSettings.graphPos = 0;
    globalSettings.graphRefreshInterval = 0;
    globalSettings.graphSize = 0;
    globalSettings.enableMaxValueDisplay = false;
    globalSettings.enableMinValueDisplay = false;
    globalSettings.enableCenterValueDisplay = true;
    globalSettings.preserveUI = false;
    globalSettings.useBlackFlashBang = false;
    globalSettings.use4117Cursors = false;
    globalSettings.__tail = SETTINGS_TAIL;
    settings_default_ext();
}

void settings_load()
{
    FILE *fp = fopen(SETTINGS_PATH, "rb");
    if (fp == NULL)
    {
        printf("[Warning] No settings file\n");
        settings_default();
        settings_save();
        return;
    }
    memset(&globalSettings, 0, sizeof(globalSettings));
    fread(&globalSettings, sizeof(globalSettings), 1, fp);
    fclose(fp);
    if (globalSettings.__tail != SETTINGS_TAIL || globalSettings.__head != SETTINGS_HEAD)
    {
        printf("[Warning] Corrupted settings storage\n");
        settings_default();
        settings_save();
        return;
    }
    if (globalSettings.extMagic != SETTINGS_EXT_MAGIC) // 旧版设置文件：新增项取默认值，其余保留
    {
        settings_default_ext();
        settings_save();
    }
    if (globalSettings.emissivity < 1 || globalSettings.emissivity > 100)
        globalSettings.emissivity = 98;
    if (globalSettings.distanceCm < 30 || globalSettings.distanceCm > 200)
        globalSettings.distanceCm = 100;
}

void settings_save()
{
    FILE *fp = fopen(SETTINGS_PATH, "wb");
    if (fp == NULL)
    {
        printf("[Error] Unable to save settings\n");
        return;
    }
    fwrite(&globalSettings, sizeof(globalSettings), 1, fp);
    fclose(fp);
}
