#include "my_main.h"
pthread_mutex_t lv_mutex;

/// @brief 热成像刷新线程
pthread_t thread_app;
void *thread_app_func(void *)
{
    static uint32_t last_color_palette = -1;
    static uint32_t last_show_center = -1;
    static int centerRefreshCounter = 0;
    static uint32_t last_use4117Cursors = -1;
    static uint32_t last_enableMinValueDisplay = -1;
    static uint32_t last_enableMaxValueDisplay = -1;
    static uint32_t last_emissivity = -1;
    static uint32_t last_distance = -1;
    while (cameraUtils.connected == false)
        usleep(100000);
    sleep(1);
    LOCKLV();
    widget_graph_updateSettings();
    ui_crosshairs_updateVisibility();
    widget_graph_check_visibility();
    UNLOCKLV();
    while (1)
    {
        if (last_color_palette != globalSettings.colorPalette)
        {
            last_color_palette = globalSettings.colorPalette;
            cameraUtils.setColorPalette(globalSettings.colorPalette);
        }
        // 模组自带的中心读数（视频左上角 Cal）来自黑体校准功能，和原始温度数据差 1~2℃，
        // 这里把它关掉，中心温度改由程序从原始数据里取、自己画（见 hud.cpp），与照片、相册测温一致
        if (last_show_center != 0)
        {
            last_show_center = 0;
            cameraUtils.setCenterMeasure(false);
        }
        if (current_mode == MODE_MAINPAGE && globalSettings.enableCenterValueDisplay)
        {
            if (++centerRefreshCounter >= 12) // 约 0.5 秒取一次（一帧原始数据约 80KB）
            {
                centerRefreshCounter = 0;
                cameraUtils.readJpegWithExtra(NULL);
            }
        }
        else
            cameraUtils.centerValid = false;
        if (last_use4117Cursors != globalSettings.use4117Cursors)
        {
            last_use4117Cursors = globalSettings.use4117Cursors;
            if (last_use4117Cursors)
                cameraUtils.set4117Cursor(globalSettings.enableMinValueDisplay, globalSettings.enableMaxValueDisplay);
            else
                cameraUtils.set4117Cursor(false, false);
            last_enableMaxValueDisplay = globalSettings.enableMaxValueDisplay;
            last_enableMinValueDisplay = globalSettings.enableMinValueDisplay;
        }
        if (last_enableMaxValueDisplay != globalSettings.enableMaxValueDisplay || last_enableMinValueDisplay != globalSettings.enableMinValueDisplay)
        {
            if (globalSettings.use4117Cursors)
                cameraUtils.set4117Cursor(globalSettings.enableMinValueDisplay, globalSettings.enableMaxValueDisplay);
            last_enableMaxValueDisplay = globalSettings.enableMaxValueDisplay;
            last_enableMinValueDisplay = globalSettings.enableMinValueDisplay;
        }
        // 发射率/距离：在设置菜单里改值时先不发，退出菜单后再一次性写给模组
        if ((last_emissivity != globalSettings.emissivity || last_distance != globalSettings.distanceCm) &&
            current_mode != MODE_CAMERA_SETTINGS)
        {
            last_emissivity = globalSettings.emissivity;
            last_distance = globalSettings.distanceCm;
            cameraUtils.setMeasureParams(last_emissivity, last_distance);
        }
        if (current_mode == MODE_MAINPAGE || current_mode == MODE_CAMERA_SETTINGS)
        {
            cameraUtils.getTemperature();
        }
        LOCKLV();
        ui_crosshairs_updatePos();
        widget_graph_check_visibility();
        hud_update();
        UNLOCKLV();
        usleep(40000);
    }
    return NULL;
}
pthread_t thread_ui;
void *thread_ui_func(void *)
{
    HAL::lv_loop();
}
// ---- 崩溃记录：出错时把 PC/LR 和栈上的代码地址追加到 /mnt/UDISK/crash.log，用 addr2line 对照即可定位 ----
#include <signal.h>
#include <ucontext.h>
#include <fcntl.h>
#include <unistd.h>
extern "C" char __executable_start, etext;
static void crash_put_hex(char *buf, int &n, unsigned v)
{
    static const char hex[] = "0123456789abcdef";
    buf[n++] = '0';
    buf[n++] = 'x';
    for (int i = 7; i >= 0; --i)
        buf[n++] = hex[(v >> (i * 4)) & 0xF];
}
static void crash_handler(int sig, siginfo_t *info, void *ctx)
{
    int fd = open("/mnt/UDISK/crash.log", O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd >= 0)
    {
        ucontext_t *uc = (ucontext_t *)ctx;
        char buf[512];
        int n = 0;
        const char *h = "sig ";
        while (*h)
            buf[n++] = *h++;
        buf[n++] = '0' + sig / 10;
        buf[n++] = '0' + sig % 10;
        h = " addr ";
        while (*h)
            buf[n++] = *h++;
        crash_put_hex(buf, n, (unsigned)(uintptr_t)info->si_addr);
        h = " pc ";
        while (*h)
            buf[n++] = *h++;
        crash_put_hex(buf, n, (unsigned)uc->uc_mcontext.arm_pc);
        h = " lr ";
        while (*h)
            buf[n++] = *h++;
        crash_put_hex(buf, n, (unsigned)uc->uc_mcontext.arm_lr);
        buf[n++] = '\n';
        write(fd, buf, n); // 先写下 PC/LR，万一扫栈越界也不丢
        fsync(fd);
        n = 0;
        h = "stack:";
        while (*h)
            buf[n++] = *h++;
        // 栈上看起来像代码地址的值（粗略的调用栈）
        unsigned *sp = (unsigned *)uc->uc_mcontext.arm_sp;
        unsigned lo = (unsigned)(uintptr_t)&__executable_start, hi = (unsigned)(uintptr_t)&etext;
        int found = 0;
        for (int i = 0; i < 512 && found < 24; ++i)
        {
            unsigned v = sp[i];
            if (v >= lo && v < hi)
            {
                buf[n++] = ' ';
                crash_put_hex(buf, n, v);
                ++found;
            }
        }
        buf[n++] = '\n';
        write(fd, buf, n);
        fsync(fd);
        close(fd);
    }
    signal(sig, SIG_DFL);
    raise(sig);
}
static void crash_handler_install()
{
    struct sigaction sa = {};
    sa.sa_sigaction = crash_handler;
    sa.sa_flags = SA_SIGINFO;
    sigaction(SIGSEGV, &sa, NULL);
    sigaction(SIGBUS, &sa, NULL);
    sigaction(SIGILL, &sa, NULL);
    sigaction(SIGABRT, &sa, NULL);
    sigaction(SIGFPE, &sa, NULL);
}

int main()
{
    crash_handler_install();
    sleep(1); // Why?
    system("mkdir " GALLERY_PATH);
    pthread_mutex_init(&lv_mutex, NULL);
    HAL::init();
    readFiles(GALLERY_PATH);
    lv_obj_clear_flag(lv_scr_act(), LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(lv_layer_top(), LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(lv_layer_sys(), LV_OBJ_FLAG_SCROLLABLE);
    printf("Loop begin\n");
    waitboot_scr_load(lv_scr_act());
    widget_graph_create();
    ui_crosshairs_create();
    hud_create();
    pthread_create(&thread_ui, NULL, thread_ui_func, NULL);
    cameraUtils.initHTTPClient();
    pthread_create(&thread_app, NULL, thread_app_func, NULL);
    void *result;
    pthread_join(thread_ui, &result);
    return 0;
}
