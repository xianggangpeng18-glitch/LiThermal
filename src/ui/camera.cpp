#include <my_main.h>
#include "ui_theme.h"
#include "photoRender.h"
static void flash_bang_effect()
{
    LOCKLV();
    lv_obj_t *mask_camera = lv_obj_create(lv_scr_act());
    lv_obj_set_size(mask_camera, 320, 240);
    lv_obj_set_style_border_width(mask_camera, 0, 0);
    if (globalSettings.useBlackFlashBang == false)
        lv_obj_set_style_bg_color(mask_camera, lv_color_white(), 0);
    else
        lv_obj_set_style_bg_color(mask_camera, lv_color_black(), 0);
    lv_obj_set_style_radius(mask_camera, 0, 0);
    lv_obj_set_style_opa(mask_camera, 128, 0);
    lv_obj_fade_out(mask_camera, 300, 0);
    lv_obj_del_delayed(mask_camera, 300);
    UNLOCKLV();
}

/* ---------- 拍照后左下角的缩略图：从画面中间缩小飞到角落，停留后淡出 ---------- */
#define THUMB_W 72
#define THUMB_H 54
#define THUMB_X 10
#define THUMB_Y (240 - 20 - THUMB_H)
extern uint8_t IR_frame_buffer[320 * 240 * 4];
static lv_obj_t *thumb_obj = NULL;
static lv_color_t thumb_buf[THUMB_W * THUMB_H];

static void anim_zoom_cb(void *obj, int32_t v)
{
    lv_obj_set_style_transform_zoom((lv_obj_t *)obj, v, 0);
}

static void photo_thumbnail_show()
{
    if (lv_obj_is_valid(thumb_obj))
        lv_obj_del(thumb_obj);
    thumb_obj = ui_obj(lv_layer_top());
    lv_obj_set_size(thumb_obj, THUMB_W + 4, THUMB_H + 4);
    lv_obj_set_style_bg_color(thumb_obj, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(thumb_obj, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(thumb_obj, 6, 0);
    lv_obj_set_style_clip_corner(thumb_obj, true, 0);
    lv_obj_t *cv = lv_canvas_create(thumb_obj);
    lv_canvas_set_buffer(cv, thumb_buf, THUMB_W, THUMB_H, LV_IMG_CF_TRUE_COLOR);
    lv_obj_set_pos(cv, 2, 2);
    // 最近邻缩小当前画面
    const uint32_t *src = (const uint32_t *)IR_frame_buffer;
    uint32_t *dst = (uint32_t *)thumb_buf;
    for (int y = 0; y < THUMB_H; ++y)
        for (int x = 0; x < THUMB_W; ++x)
            dst[y * THUMB_W + x] = src[(y * 240 / THUMB_H) * 320 + x * 320 / THUMB_W] | 0xFF000000;
    lv_obj_invalidate(cv);

    // 起点：屏幕中央放大 2 倍，然后缩回并移到左下角
    lv_obj_set_style_transform_pivot_x(thumb_obj, (THUMB_W + 4) / 2, 0);
    lv_obj_set_style_transform_pivot_y(thumb_obj, (THUMB_H + 4) / 2, 0);
    lv_obj_set_pos(thumb_obj, 160 - (THUMB_W + 4) / 2, 120 - (THUMB_H + 4) / 2);
    lv_obj_set_style_transform_zoom(thumb_obj, 512, 0);
    lv_obj_set_style_opa(thumb_obj, 0, 0);
    lv_obj_fade_in(thumb_obj, 200, 150);
    lv_anim_move(thumb_obj, THUMB_X, THUMB_Y, 500, 150);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, thumb_obj);
    lv_anim_set_values(&a, 512, 256);
    lv_anim_set_exec_cb(&a, anim_zoom_cb);
    lv_anim_set_time(&a, 500);
    lv_anim_set_delay(&a, 150);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
    lv_anim_start(&a);
    // 停留后淡出
    lv_obj_t *obj = thumb_obj;
    lv_timer_t *tm = lv_timer_create([](lv_timer_t *tm)
                                     {
        lv_obj_t *o = (lv_obj_t *)tm->user_data;
        if (lv_obj_is_valid(o) && o == thumb_obj)
        {
            lv_obj_fade_out(o, 300, 0);
            lv_obj_del_delayed(o, 320);
            thumb_obj = NULL;
        } }, 2300, obj);
    lv_timer_set_repeat_count(tm, 1);
}

#define TJE_IMPLEMENTATION
#include "utils/tiny_jpeg.h"
void camera_take_photo_from_stream()
{
    if (cameraUtils.connected == false)
        return;
    if (globalSettings.preserveUI == false)
    {
        const char *name = allocateNewFilename();
        if (name == NULL)
        {
            LOCKLV();
            ui_toast("存储空间已满");
            UNLOCKLV();
            return;
        }
        photo_grab_frame(); // 先抓快门瞬间的画面，再去取温度数据（HTTP 需要一点时间）
        cameraUtils.readJpegWithExtra(name);
        // 视频帧做底图 + 原始数据的测温标注，生成 320x240 照片；失败时保留模组给的那张
        if (!photo_render_from_raw(name))
            printf("photo_render_from_raw failed, keep module jpeg\n");
    }
    else
    {
        char data[128];
        sprintf(data, "%s.jpeg", allocateNewFilename());
        LOCKLV();
        lv_img_dsc_t *snapshot = lv_snapshot_take(lv_scr_act(), LV_IMG_CF_TRUE_COLOR);
        tje_encode_to_file(data, 320, 240, 4, snapshot->data);
        lv_snapshot_free(snapshot);
        UNLOCKLV();
    }
    flash_bang_effect();
    LOCKLV();
    photo_thumbnail_show();
    UNLOCKLV();
}
extern bool packet_dumping;

/* ---------- 录像：中间弹出大 REC 卡片，顶部中间常驻红色计时胶囊 ---------- */
static MyCard card_rec_big;
static lv_obj_t *rec_pill = NULL, *rec_dot = NULL, *rec_time = NULL;
static lv_timer_t *tm_rec = NULL;
static time_t rec_start = 0;
#define REC_PILL_W 84
#define REC_PILL_H 18
#define REC_PILL_SHOW_Y 4
#define REC_PILL_HIDE_Y -24

static void rec_tick(lv_timer_t *tm)
{
    if (!lv_obj_is_valid(rec_pill))
        return;
    int sec = (int)(time(NULL) - rec_start);
    lv_label_set_text_fmt(rec_time, "REC %02d:%02d", sec / 60, sec % 60);
    // 圆点闪烁
    if (lv_obj_get_style_opa(rec_dot, 0) <= 5)
        lv_obj_fade_in(rec_dot, 450, 0);
    else
        lv_obj_fade_out(rec_dot, 450, 0);
    // 相册里不显示
    if (current_mode == MODE_GALLERY || current_mode == MODE_GALLERY_MENU)
        lv_obj_add_flag(rec_pill, LV_OBJ_FLAG_HIDDEN);
    else
        lv_obj_clear_flag(rec_pill, LV_OBJ_FLAG_HIDDEN);
}

static void rec_ui_start()
{
    // 大 REC 卡片：沿用原来的弹出 / 下落动画
    card_rec_big.obj = NULL;
    card_rec_big.create(lv_layer_top(), 0, 0, 150, 64, LV_ALIGN_CENTER);
    ui_style_glass(card_rec_big.obj, 16, 225);
    lv_obj_t *dot = ui_obj(card_rec_big.obj);
    lv_obj_set_size(dot, 14, 14);
    lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(dot, lv_color_hex(0xFF3B30), 0);
    lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
    lv_obj_align(dot, LV_ALIGN_LEFT_MID, 20, 0);
    lv_obj_t *t = ui_label(card_rec_big.obj, &ui_font_num44, lv_color_hex(0xFF3B30), "REC");
    lv_obj_align(t, LV_ALIGN_CENTER, 12, 0);
    card_rec_big.show(CARD_ANIM_POP_UP);
    lv_timer_t *tm = lv_timer_create([](lv_timer_t *tm)
                                     {
        if (card_rec_big.obj && lv_obj_is_valid(card_rec_big.obj))
            card_rec_big.del(CARD_ANIM_FALL_DOWN);
        card_rec_big.obj = NULL; }, 1300, NULL);
    lv_timer_set_repeat_count(tm, 1);

    // 顶部计时胶囊
    rec_pill = ui_obj(lv_layer_top());
    lv_obj_set_size(rec_pill, REC_PILL_W, REC_PILL_H);
    lv_obj_set_style_radius(rec_pill, REC_PILL_H / 2, 0);
    lv_obj_set_style_bg_color(rec_pill, UI_COLOR_REC, 0);
    lv_obj_set_style_bg_opa(rec_pill, 235, 0);
    lv_obj_align(rec_pill, LV_ALIGN_TOP_MID, 0, REC_PILL_HIDE_Y);
    rec_dot = ui_obj(rec_pill);
    lv_obj_set_size(rec_dot, 6, 6);
    lv_obj_set_style_radius(rec_dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(rec_dot, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(rec_dot, LV_OPA_COVER, 0);
    lv_obj_align(rec_dot, LV_ALIGN_LEFT_MID, 8, 0);
    rec_time = ui_label(rec_pill, &ui_font_num11, lv_color_white(), "REC 00:00");
    lv_obj_align(rec_time, LV_ALIGN_LEFT_MID, 19, 0);
    lv_anim_move(rec_pill, 0, REC_PILL_SHOW_Y, MY_MOVE_ANIM_DEFAULT_TIME, 300);
    rec_start = time(NULL);
    tm_rec = lv_timer_create(rec_tick, 500, NULL);
}

static void rec_ui_stop()
{
    if (tm_rec)
    {
        lv_timer_del(tm_rec);
        tm_rec = NULL;
    }
    if (lv_obj_is_valid(rec_pill))
    {
        lv_anim_move(rec_pill, 0, REC_PILL_HIDE_Y, MY_MOVE_ANIM_DEFAULT_TIME, 0);
        lv_obj_del_delayed(rec_pill, MY_MOVE_ANIM_DEFAULT_TIME + 20);
    }
    rec_pill = rec_dot = rec_time = NULL;
}

void camera_record_toggle_dump_stream()
{
    if (cameraUtils.connected == false)
        return;
    if (packet_dumping == true)
    {
        flash_bang_effect();
        LOCKLV();
        rec_ui_stop();
        UNLOCKLV();
        codec_enablePacketDumping(false, NULL);
        LOCKLV();
        ui_toast("视频已保存");
        UNLOCKLV();
    }
    else
    {
        char file_name_buffer[128];
        const char *name_partial = allocateNewFilename();
        if (name_partial == NULL)
        {
            LOCKLV();
            ui_toast("存储空间已满");
            UNLOCKLV();
            return;
        }
        cameraUtils.readJpegWithExtra(name_partial);
        sprintf(file_name_buffer, "%s.mjpeg", name_partial);
        codec_enablePacketDumping(true, file_name_buffer);
        sprintf(file_name_buffer, "%s.raw", name_partial);
        remove(file_name_buffer); // 避免识别成照片
        LOCKLV();
        rec_ui_start();
        UNLOCKLV();
    }
}
