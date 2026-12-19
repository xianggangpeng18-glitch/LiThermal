// 开机等待界面：u-boot 开机图之后接着显示同款背景，下方是实时状态文字和进度条
// 阶段判断沿用原逻辑：等 usb0 网卡（模组枚举） → 等 HTTP 服务（固定约 12.5 秒） → 连接视频流
#include "my_main.h"
#include "ui_theme.h"
extern "C" const lv_img_dsc_t bootlogo_full; // 与 SD 卡 bootlogo.bmp 同一张图（不含进度条和文字）
#define STAGE_LOAD_NCM_PCT_START 106          // 和 u-boot 开机图上画好的 12% 进度对齐
#define STAGE_LOAD_NCM_PCT_STEP 20
#define STAGE_LOAD_HTTP_PCT_START 380
#define STAGE_LOAD_HTTP_PCT_STEP 20
#define STAGE_LOAD_BAR_TOTAL 880
static int current_bar_pos = STAGE_LOAD_NCM_PCT_START;
#define STAGE_FIRST 0
#define STAGE_WAIT_NCM 1
#define STAGE_WAIT_HTTP 2
#define STAGE_FIN 3
static int current_stage = STAGE_FIRST;

#define BOOT_BAR_X 80
#define BOOT_BAR_Y 204
#define BOOT_BAR_W 160
#define BOOT_BAR_H 3
static lv_obj_t *boot_root = NULL;
static lv_obj_t *bar_boot = NULL;
static lv_obj_t *lbl_status = NULL;
static lv_obj_t *lbl_pct = NULL;
static lv_obj_t *scan_line = NULL;

static void bar_width_cb(void *obj, int32_t v)
{
    lv_obj_set_width((lv_obj_t *)obj, v);
    if (lv_obj_is_valid(lbl_pct))
        lv_label_set_text_fmt(lbl_pct, "%d%%", (int)(v * 100 / BOOT_BAR_W));
}

// 进度条平滑走到 pos（0..STAGE_LOAD_BAR_TOTAL），每步 500ms
static void boot_set_progress(int pos)
{
    if (!lv_obj_is_valid(bar_boot))
        return;
    int w = pos * BOOT_BAR_W / STAGE_LOAD_BAR_TOTAL;
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, bar_boot);
    lv_anim_set_values(&a, lv_obj_get_style_width(bar_boot, 0), LV_MAX(w, 1));
    lv_anim_set_exec_cb(&a, bar_width_cb);
    lv_anim_set_time(&a, 500);
    lv_anim_start(&a);
}

static void boot_set_status(const char *text)
{
    if (lv_obj_is_valid(lbl_status) && strcmp(lv_label_get_text(lbl_status), text) != 0)
    {
        lv_label_set_text(lbl_status, text);
        lv_obj_fade_in(lbl_status, 250, 0);
    }
}

static void scan_y_cb(void *obj, int32_t v)
{
    lv_obj_set_y((lv_obj_t *)obj, v);
}

static void boot_ui_create(lv_obj_t *parent)
{
    boot_root = ui_obj(parent);
    lv_obj_set_size(boot_root, 320, 240);
    lv_obj_t *bg = lv_img_create(boot_root);
    lv_img_set_src(bg, &bootlogo_full);

    // 扫描线：从上往下反复扫过取景框
    scan_line = ui_obj(boot_root);
    lv_obj_set_size(scan_line, 260, 1);
    lv_obj_set_x(scan_line, 30);
    lv_obj_set_style_bg_color(scan_line, lv_color_hex(0xFFBE50), 0);
    lv_obj_set_style_bg_opa(scan_line, 110, 0);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, scan_line);
    lv_anim_set_values(&a, 40, 160);
    lv_anim_set_exec_cb(&a, scan_y_cb);
    lv_anim_set_time(&a, 1600);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_start(&a);

    lbl_status = ui_label(boot_root, &ui_font_cn12, lv_color_hex(0xC8CCD8), "等待热成像模组连接…");
    lv_obj_set_width(lbl_status, 320);
    lv_obj_set_style_text_align(lbl_status, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(lbl_status, 0, 180);

    lv_obj_t *track = ui_obj(boot_root);
    lv_obj_set_pos(track, BOOT_BAR_X, BOOT_BAR_Y);
    lv_obj_set_size(track, BOOT_BAR_W, BOOT_BAR_H);
    lv_obj_set_style_radius(track, 2, 0);
    lv_obj_set_style_bg_color(track, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(track, 30, 0);
    bar_boot = ui_obj(track);
    int w0 = STAGE_LOAD_NCM_PCT_START * BOOT_BAR_W / STAGE_LOAD_BAR_TOTAL;
    lv_obj_set_size(bar_boot, w0, BOOT_BAR_H);
    lv_obj_set_style_radius(bar_boot, 2, 0);
    lv_obj_set_style_bg_opa(bar_boot, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(bar_boot, ui_palette_color(5, 90), 0); // 铁红色带 0.35 → 0.95
    lv_obj_set_style_bg_grad_color(bar_boot, ui_palette_color(5, 242), 0);
    lv_obj_set_style_bg_grad_dir(bar_boot, LV_GRAD_DIR_HOR, 0);

    lbl_pct = ui_label(boot_root, &ui_font_num11, UI_COLOR_HINT, "");
    lv_obj_set_pos(lbl_pct, BOOT_BAR_X + BOOT_BAR_W + 4, BOOT_BAR_Y - 6);
    bar_width_cb(bar_boot, w0);
}

static void boot_ui_finish(uint32_t delay)
{
    if (!lv_obj_is_valid(boot_root))
        return;
    lv_obj_fade_out(boot_root, 500, delay);
    lv_obj_del_delayed(boot_root, delay + 520);
    boot_root = bar_boot = lbl_status = lbl_pct = scan_line = NULL;
}

void waitboot_scr_load(lv_obj_t *parent)
{
    boot_ui_create(parent);
    if (cameraUtils.checkCameraConnection() == true)
    {
        // 模组已经在线（比如程序重启），直接进主界面
        cameraUtils.setCameraIP();
        videoPlayer.init();
        videoPlayer.connect();
        boot_set_progress(STAGE_LOAD_BAR_TOTAL);
        boot_set_status("正在连接画面…");
        boot_ui_finish(500);
        return;
    }

    lv_timer_create([](lv_timer_t *t)
                    {
        switch(current_stage)
        {
            case STAGE_FIRST:
                current_stage = STAGE_WAIT_NCM;
                current_bar_pos = STAGE_LOAD_NCM_PCT_START;
                boot_set_status("等待热成像模组连接…");
                break;
            case STAGE_WAIT_NCM:
                if(cameraUtils.checkCameraConnection() == true)
                {
                    current_stage = STAGE_WAIT_HTTP;
                    current_bar_pos = STAGE_LOAD_HTTP_PCT_START;
                    cameraUtils.setCameraIP();
                    boot_set_status("正在启动测温服务…");
                    boot_set_progress(current_bar_pos);
                    break;
                }
                if(current_bar_pos < STAGE_LOAD_HTTP_PCT_START - STAGE_LOAD_NCM_PCT_STEP)
                    current_bar_pos += STAGE_LOAD_NCM_PCT_STEP;
                boot_set_progress(current_bar_pos);
                break;
            case STAGE_WAIT_HTTP:
                if(current_bar_pos < STAGE_LOAD_BAR_TOTAL)
                    current_bar_pos += STAGE_LOAD_HTTP_PCT_STEP;
                else
                {
                    videoPlayer.init();
                    videoPlayer.connect();
                    current_stage = STAGE_FIN;
                }
                if (current_bar_pos >= STAGE_LOAD_BAR_TOTAL - 80)
                    boot_set_status("正在连接画面…");
                boot_set_progress(current_bar_pos);
                break;
            case STAGE_FIN:
                current_bar_pos = STAGE_LOAD_BAR_TOTAL;
                boot_set_progress(current_bar_pos);
                // 视频流连上需要一点时间，背景多留一会再淡出，避免黑屏
                boot_ui_finish(3500);
                lv_timer_del(t);
                break;
            default:
                lv_timer_del(t);
                break;
        } }, 500, NULL);
}
