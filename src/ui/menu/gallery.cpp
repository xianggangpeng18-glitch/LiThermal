#include <my_main.h>
#include "ui_theme.h"
#include "photoRender.h"

static lv_obj_t *image_obj[5];
static lv_color_t canvas_buffer[5][240 * 180];
static lv_color_t canvas_fullscreen_buffer[320 * 240];
static int image_src_id[5];
static lv_draw_img_dsc_t canvas_draw_dsc;
lv_obj_t *lbl_fileid = NULL;
static int totalImages = 0;
static int centerImageID = 0; // 当前屏幕中间显示的图像在数组中的位置
typedef enum
{
    GALLERY_STATE_LIST,
    GALLERY_STATE_FULLSCREEN,
    GALLERY_STATE_MENU,
} gallery_state_t;
#define GALLERY_CARD_SHOW_Y -13
#define GALLERY_CARD_HIDE_Y -43
gallery_state_t current_state = GALLERY_STATE_LIST;
MyCard card_gallery;

static int image_pointer_left = 0; // 左边第一个的位置
static int image_spare_left = 0;   // 左边空闲出的控件个数
static const int image_pos_x_lut[4] = {20, 25, 35, 50};
static const int image_pos_y_lut[4] = {12, 8, 4, 0};
static const int image_fly_delay_lut[4] = {150, 100, 50, 0};
#define GALLERY_POS_RIGHT_X 400
static void opa_anim_cb(void *obj, int32_t v)
{
    lv_obj_set_style_opa((lv_obj_t *)obj, v, 0);
}

static void lv_anim_opa(lv_obj_t *obj, lv_opa_t opa, uint16_t time, uint16_t delay)
{
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, obj);
    lv_anim_set_values(&a, lv_obj_get_style_opa(obj, 0), opa);
    lv_anim_set_exec_cb(&a, opa_anim_cb);
    lv_anim_set_time(&a, time);
    lv_anim_set_delay(&a, delay);
    lv_anim_start(&a);
}

typedef enum
{
    PHOTO_TYPE_FILE_NOT_FOUND,
    PHOTO_TYPE_RAW_CAPTURE,
    PHOTO_TYPE_SCREENSHOT,
    PHOTO_TYPE_VIDEO,
} photo_type_t;

static photo_type_t getPhotoType(int id)
{
    char filename_buffer[128];
    struct stat s;
    sprintf(filename_buffer, GALLERY_PATH "/CAP%05d.jpeg", id);
    if (stat(filename_buffer, &s) != 0)
        return PHOTO_TYPE_FILE_NOT_FOUND;
    sprintf(filename_buffer, GALLERY_PATH "/CAP%05d.raw", id);
    if (stat(filename_buffer, &s) == 0)
        return PHOTO_TYPE_RAW_CAPTURE;
    sprintf(filename_buffer, GALLERY_PATH "/CAP%05d.mjpeg", id);
    if (stat(filename_buffer, &s) == 0)
        return PHOTO_TYPE_VIDEO;
    return PHOTO_TYPE_SCREENSHOT;
}

// 按图片实际宽度算缩放：新照片 320x240，旧照片和录像封面 160x120
static uint16_t zoom_to_width(const char *path, int target_w)
{
    lv_img_header_t header;
    if (lv_img_decoder_get_info(path, &header) != LV_RES_OK || header.w == 0)
        return 256 * target_w / 160;
    return 256 * target_w / header.w;
}

/// @brief 渲染图像/视频缩略图到canvas
/// @param obj_id 对应canvas在image_obj中的位置
extern "C" const lv_img_dsc_t clapperboard;
static void image_obj_render(int obj_id)
{
    char filename_buffer[128];
    if (image_src_id[obj_id] < 0)
        return;
    sprintf(filename_buffer, "/mnt/UDISK/DCIM/CAP%05d.jpeg", image_src_id[obj_id]);
    lv_obj_t *obj_canvas = lv_obj_get_child(image_obj[obj_id], 0);
    canvas_draw_dsc.antialias = 0;
    switch (getPhotoType(image_src_id[obj_id]))
    {
    case PHOTO_TYPE_RAW_CAPTURE:
        canvas_draw_dsc.zoom = zoom_to_width(filename_buffer, 240);
        lv_canvas_draw_img(obj_canvas, 0, 0, filename_buffer, &canvas_draw_dsc);
        break;
    case PHOTO_TYPE_SCREENSHOT:
        canvas_draw_dsc.zoom = 192;
        lv_canvas_draw_img(obj_canvas, 0, 0, filename_buffer, &canvas_draw_dsc);
        break;
    case PHOTO_TYPE_VIDEO:
        canvas_draw_dsc.zoom = zoom_to_width(filename_buffer, 240);
        lv_canvas_draw_img(obj_canvas, 0, 0, filename_buffer, &canvas_draw_dsc);
        canvas_draw_dsc.zoom = 256;
        lv_canvas_draw_img(obj_canvas, 10, 10, &clapperboard, &canvas_draw_dsc);
        break;
    default:
        printf("SKIP\n");
        break;
    }
}

// 相册里每张卡片：圆角、黑底，不留内边距（子对象 0 是画布，1 是删除按钮，不能多加子对象）
static void gallery_card_style(lv_obj_t *obj)
{
    lv_obj_set_style_radius(obj, 10, 0);
    lv_obj_set_style_border_width(obj, 0, 0);
    lv_obj_set_style_pad_all(obj, 0, 0);
    lv_obj_set_style_bg_color(obj, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
}

static void image_obj_create()
{
    canvas_draw_dsc.angle = 0;
    canvas_draw_dsc.antialias = 1;
    canvas_draw_dsc.blend_mode = LV_BLEND_MODE_NORMAL;
    canvas_draw_dsc.frame_id = 0;
    canvas_draw_dsc.opa = LV_OPA_COVER;
    canvas_draw_dsc.pivot.x = 0;
    canvas_draw_dsc.pivot.y = 0;
    canvas_draw_dsc.recolor = lv_color_black();
    canvas_draw_dsc.recolor_opa = 0;
    canvas_draw_dsc.zoom = 128 * 3;
    image_pointer_left = image_spare_left;
    LOCKLV();
    memset(image_src_id, 0xff, sizeof(image_src_id));
    for (int i = 3; i >= 0; --i)
    {
        if (i == 3)
            image_src_id[i] = getPrevImage(-1);
        else if (i >= image_spare_left)
            image_src_id[i] = getPrevImage(image_src_id[i + 1]);
        else
            image_src_id[i] = -1;
    }
    for (int i = 0; i < 4; ++i)
    {
        image_obj[i] = lv_obj_create(lv_layer_top());
        lv_obj_clear_flag(image_obj[i], LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_size(image_obj[i], 240, 180);
        lv_obj_align(image_obj[i], LV_ALIGN_LEFT_MID, image_pos_x_lut[i], image_pos_y_lut[i]);
        lv_obj_set_style_opa(image_obj[i], 0, 0);
        lv_obj_set_style_clip_corner(image_obj[i], true, 0);
        gallery_card_style(image_obj[i]);
        lv_obj_t *canvas_img = lv_canvas_create(image_obj[i]);
        lv_canvas_set_buffer(canvas_img, canvas_buffer[i], 240, 180, LV_IMG_CF_TRUE_COLOR);
        lv_obj_center(canvas_img);
        if (image_spare_left <= i)
            lv_anim_fly_up(image_obj[i], MY_FLY_ANIM_DEFAULT_HEIGHT, MY_FLY_UP_ANIM_DEFAULT_TIME, image_fly_delay_lut[i]);
        else
        {
            image_src_id[i] = -1;
        }
    }
    image_obj[4] = lv_obj_create(lv_layer_top());
    lv_obj_clear_flag(image_obj[4], LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(image_obj[4], 240, 180);
    lv_obj_align(image_obj[4], LV_ALIGN_LEFT_MID, GALLERY_POS_RIGHT_X, 0);
    lv_obj_set_style_opa(image_obj[4], 0, 0);
    lv_obj_set_style_clip_corner(image_obj[4], true, 0);
    gallery_card_style(image_obj[4]);
    lv_obj_t *canvas_img = lv_canvas_create(image_obj[4]);
    lv_canvas_set_buffer(canvas_img, canvas_buffer[4], 240, 180, LV_IMG_CF_TRUE_COLOR);
    lv_obj_center(canvas_img);
    for (int i = 0; i < 5; ++i)
    {
        image_obj_render(i);
    }
    UNLOCKLV();
}

static void image_obj_slide_left()
{
    int spare_obj = (image_pointer_left + 4 - image_spare_left) % 5;
    if (image_spare_left >= 3)
        return;
    // 处理空闲的obj
    for (int i = 0; i < 5; ++i)
    {
        if (lv_obj_get_child_cnt(image_obj[i]) == 2)
        {
            lv_obj_t *btn = lv_obj_get_child(image_obj[i], -1);
            lv_obj_clear_flag(btn, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_del_delayed(btn, 500);
        }
    }
    lv_obj_set_style_opa(image_obj[spare_obj], LV_OPA_COVER, 0);
    lv_obj_set_style_transform_angle(image_obj[spare_obj], 0, 0);
    lv_obj_set_pos(image_obj[spare_obj], GALLERY_POS_RIGHT_X, 0);
    lv_obj_move_foreground(image_obj[spare_obj]);
    lv_anim_del(image_obj[spare_obj], NULL);
    lv_anim_move(image_obj[spare_obj], image_pos_x_lut[3], 0, MY_MOVE_ANIM_DEFAULT_TIME, 0);
    image_src_id[spare_obj] = getNextImage(image_src_id[(image_pointer_left + 3 - image_spare_left) % 5]);
    image_obj_render(spare_obj);
    if (image_src_id[(spare_obj + 4) % 5] > image_src_id[spare_obj])
        centerImageID = 1;
    else
        centerImageID += 1;
    lv_label_set_text_fmt(lbl_fileid, "%d / %d", centerImageID, totalImages);

    for (int i = 1; i < 4 - image_spare_left; ++i)
    {
        lv_anim_move(image_obj[(image_pointer_left + i) % 5], image_pos_x_lut[i - 1 + image_spare_left], image_pos_y_lut[i - 1 + image_spare_left], MY_MOVE_ANIM_DEFAULT_TIME, image_fly_delay_lut[i]);
    }
    lv_anim_del(image_obj[image_pointer_left], NULL);
    lv_obj_fade_out(image_obj[image_pointer_left], MY_MOVE_ANIM_DEFAULT_TIME, 0);
    image_pointer_left = (image_pointer_left + 1) % 5;
}

static void image_obj_slide_right()
{
    int spare_obj = (image_pointer_left + 4) % 5;
    if (image_spare_left >= 3)
        return;
    // 处理空闲的obj
    for (int i = 0; i < 5; ++i)
    {
        if (lv_obj_get_child_cnt(image_obj[i]) == 2)
        {
            lv_obj_t *btn = lv_obj_get_child(image_obj[i], -1);
            lv_obj_clear_flag(btn, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_del_delayed(btn, 500);
        }
    }
    lv_obj_set_style_opa(image_obj[spare_obj], 0, 0);
    lv_obj_set_style_transform_angle(image_obj[spare_obj], 0, 0);
    lv_obj_set_pos(image_obj[spare_obj], image_pos_x_lut[image_spare_left], image_pos_y_lut[image_spare_left]);
    lv_obj_move_background(image_obj[spare_obj]);
    lv_anim_del(image_obj[spare_obj], NULL);
    lv_obj_fade_in(image_obj[spare_obj], MY_MOVE_ANIM_DEFAULT_TIME, 0);
    image_src_id[spare_obj] = getPrevImage(image_src_id[image_pointer_left]);
    image_obj_render(spare_obj);
    if (image_src_id[(image_pointer_left + (2 - image_spare_left) + 5) % 5] > image_src_id[(image_pointer_left + (3 - image_spare_left) + 5) % 5])
        centerImageID = totalImages;
    else
        centerImageID -= 1;
    lv_label_set_text_fmt(lbl_fileid, "%d / %d", centerImageID, totalImages);

    for (int i = 0; i < 3 - image_spare_left; ++i)
    {
        lv_anim_move(image_obj[(image_pointer_left + i) % 5], image_pos_x_lut[i + 1 + image_spare_left], image_pos_y_lut[i + 1 + image_spare_left], MY_MOVE_ANIM_DEFAULT_TIME, image_fly_delay_lut[i + image_spare_left]);
    }
    lv_anim_move(image_obj[(image_pointer_left + 3 - image_spare_left) % 5], GALLERY_POS_RIGHT_X, 0, MY_MOVE_ANIM_DEFAULT_TIME, 0);
    image_pointer_left = spare_obj;
}
static void menu_gallery_hide();
// 相当于右滑，但当前显示的照片动画不同
static void image_obj_del_current()
{
    if (image_spare_left > 3)
        return;
    // 删除对应图像
    {
        // TODO: 处理最后一张图像的情况
        // TODO: 图像个数减少时动画显示错误
        int img_id_to_remove = image_src_id[(image_pointer_left + 3 - image_spare_left) % 5];
        totalImages -= 1;
        centerImageID -= 1;
        if (centerImageID == 0)
        {
            centerImageID = totalImages;
        }
        freeFileName(img_id_to_remove);
        char command_buffer[128];
        sprintf(command_buffer, "rm " GALLERY_PATH "/CAP%05d.*", img_id_to_remove);
        system(command_buffer);
        if (totalImages == 0)
        {
            current_mode = MODE_MAINPAGE;
            menu_gallery_hide();
            return;
        }
    }
    int spare_obj = (image_pointer_left + 4) % 5;
    // 处理空闲的obj
    for (int i = 0; i < 5; ++i)
    {
        if (lv_obj_get_child_cnt(image_obj[i]) == 2)
        {
            lv_obj_t *btn = lv_obj_get_child(image_obj[i], -1);
            lv_obj_clear_flag(btn, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_del_delayed(btn, 500);
        }
    }
    if (totalImages >= 4)
    {
        lv_obj_set_style_opa(image_obj[spare_obj], 0, 0);
        lv_obj_set_style_transform_angle(image_obj[spare_obj], 0, 0);
        lv_obj_set_pos(image_obj[spare_obj], image_pos_x_lut[image_spare_left], image_pos_y_lut[image_spare_left]);
        lv_obj_move_background(image_obj[spare_obj]);
        lv_anim_del(image_obj[spare_obj], NULL);
        lv_obj_fade_in(image_obj[spare_obj], MY_MOVE_ANIM_DEFAULT_TIME, 0);
        image_src_id[spare_obj] = getPrevImage(image_src_id[image_pointer_left]);
        image_obj_render(spare_obj);
    }
    lv_label_set_text_fmt(lbl_fileid, "%d / %d", centerImageID, totalImages);

    for (int i = 0; i < 3 - image_spare_left; ++i)
    {
        lv_anim_move(image_obj[(image_pointer_left + i) % 5], image_pos_x_lut[i + 1 + image_spare_left], image_pos_y_lut[i + 1 + image_spare_left], MY_MOVE_ANIM_DEFAULT_TIME, image_fly_delay_lut[i + image_spare_left]);
    }
    lv_anim_del(image_obj[(image_pointer_left + 3 - image_spare_left) % 5], NULL);
    lv_my_anim_fall_down(image_obj[(image_pointer_left + 3 - image_spare_left) % 5], MY_POP_FALL_ANIM_DEFAULT_TIME, 0, false);
    if (totalImages < 4)
    {
        image_spare_left = 4 - totalImages;
    }
    else
    {
        image_spare_left = 0;
        image_pointer_left = spare_obj;
    }
}

static void image_obj_close()
{
    for (int i = 0; i < 4 - image_spare_left; ++i)
    {
        lv_anim_fall_fly(image_obj[(image_pointer_left + i) % 5], MY_FLY_ANIM_DEFAULT_HEIGHT, MY_FLY_DOWN_ANIM_DEFAULT_TIME, image_fly_delay_lut[i + image_spare_left]);
        lv_obj_del_delayed(image_obj[(image_pointer_left + i) % 5], MY_FLY_DOWN_ANIM_DEFAULT_TIME + image_fly_delay_lut[i + image_spare_left]);
    }
    lv_obj_del(image_obj[(image_pointer_left + 4 - image_spare_left) % 5]);
}
/////////////////////////////////////////////// 相册全屏显示控件
lv_obj_t *ffmpeg_fullscreen = NULL;

// ---- 全屏照片测温：转旋钮移动十字光标，录像键切换左右/上下，显示光标处温度 ----
static float probe_raw[PHOTO_RAW_W * PHOTO_RAW_H];
static lv_obj_t *probe_root = NULL, *probe_h = NULL, *probe_v = NULL, *probe_tag = NULL, *probe_hint = NULL;
static int probe_x = PHOTO_RAW_W / 2, probe_y = PHOTO_RAW_H / 2;
static bool probe_vertical = false;

// 白线下面垫半透明黑边（不用 outline：1px 细线画 outline 时 LVGL 会崩）
static lv_obj_t *probe_line(lv_obj_t *parent, int w, int h)
{
    lv_obj_t *box = ui_obj(parent);
    lv_obj_set_size(box, w + 2, h + 2);
    lv_obj_set_style_bg_color(box, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(box, 130, 0);
    lv_obj_t *o = ui_obj(box);
    lv_obj_set_pos(o, 1, 1);
    lv_obj_set_size(o, w, h);
    lv_obj_set_style_bg_color(o, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    return box;
}

static void probe_update()
{
    if (probe_root == NULL)
        return;
    int px = probe_x * 2 + 1, py = probe_y * 2 + 1;
    lv_obj_set_pos(probe_h, px - 10, py - 1);
    lv_obj_set_pos(probe_v, px - 1, py - 10);
    char buf[16];
    snprintf(buf, sizeof(buf), "%.1f°", probe_raw[probe_y * PHOTO_RAW_W + probe_x]);
    lv_label_set_text(probe_tag, buf);
    lv_obj_update_layout(probe_tag);
    int w = lv_obj_get_width(probe_tag);
    // 读数放在十字右下方（照片自带的中心温度标签在右上方，避免重叠）
    int x = px + 10 + w > 316 ? px - 10 - w : px + 10;
    int y = py + 8 + 22 > 238 ? py - 30 : py + 8;
    lv_obj_set_pos(probe_tag, x, y);
}

// 操作提示：在顶部显示 3 秒后淡出，切换方向时再出现
static void probe_hint_show()
{
    lv_label_set_text(probe_hint, probe_vertical ? "旋钮：上下移动  ·  录像键：切换左右" : "旋钮：左右移动  ·  录像键：切换上下");
    lv_anim_del(probe_hint, NULL);
    lv_obj_set_style_opa(probe_hint, LV_OPA_COVER, 0);
    lv_obj_fade_out(probe_hint, 400, 3000);
}

static void probe_create(int id)
{
    char path[128];
    sprintf(path, GALLERY_PATH "/CAP%05d.raw", id);
    if (!photo_raw_load(path, probe_raw))
        return;
    probe_x = PHOTO_RAW_W / 2;
    probe_y = PHOTO_RAW_H / 2;
    probe_vertical = false;
    probe_root = ui_obj(lv_layer_top());
    lv_obj_set_size(probe_root, 320, 240);
    probe_h = probe_line(probe_root, 19, 1);
    probe_v = probe_line(probe_root, 1, 19);
    probe_tag = ui_label(probe_root, &ui_font_num15, UI_COLOR_ACCENT, "");
    lv_obj_set_style_bg_color(probe_tag, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(probe_tag, 160, 0);
    lv_obj_set_style_radius(probe_tag, 5, 0);
    lv_obj_set_style_pad_hor(probe_tag, 5, 0);
    lv_obj_set_style_pad_ver(probe_tag, 1, 0);
    probe_hint = ui_label(probe_root, &ui_font_cn12, UI_COLOR_TEXT, "");
    lv_obj_set_style_bg_color(probe_hint, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(probe_hint, 150, 0);
    lv_obj_set_style_radius(probe_hint, 9, 0);
    lv_obj_set_style_pad_hor(probe_hint, 8, 0);
    lv_obj_set_style_pad_ver(probe_hint, 2, 0);
    lv_obj_align(probe_hint, LV_ALIGN_TOP_MID, 0, 6);
    probe_update();
    probe_hint_show();
    lv_obj_fade_in(probe_root, 400, 300);
}

static void probe_move(int dir)
{
    if (probe_root == NULL)
        return;
    if (probe_vertical)
        probe_y = LV_CLAMP(0, probe_y + dir * 2, PHOTO_RAW_H - 1);
    else
        probe_x = LV_CLAMP(0, probe_x + dir * 2, PHOTO_RAW_W - 1);
    probe_update();
}

static void probe_destroy()
{
    if (probe_root == NULL)
        return;
    lv_obj_fade_out(probe_root, 300, 0);
    lv_obj_del_delayed(probe_root, 300);
    probe_root = probe_h = probe_v = probe_tag = probe_hint = NULL;
}
static void full_screen_show(int id)
{
    photo_type_t type = getPhotoType(id);
    char file_name_buffer[128];
    
    canvas_draw_dsc.antialias = 1;

    if (type == PHOTO_TYPE_FILE_NOT_FOUND)
    {
        current_state = GALLERY_STATE_LIST;
        return;
    }
    if (ffmpeg_fullscreen != NULL)
        lv_obj_del(ffmpeg_fullscreen);
    if (type == PHOTO_TYPE_VIDEO)
    {
        sprintf(file_name_buffer, GALLERY_PATH "/CAP%05d.mjpeg", id);
        ffmpeg_fullscreen = lv_ffmpeg_player_create(lv_layer_top());
        lv_ffmpeg_player_set_src(ffmpeg_fullscreen, file_name_buffer);
        lv_ffmpeg_player_set_cmd(ffmpeg_fullscreen, LV_FFMPEG_PLAYER_CMD_START);
        lv_ffmpeg_player_set_auto_restart(ffmpeg_fullscreen, true);
        lv_obj_fade_in(ffmpeg_fullscreen, 500, 750);
    }
    else
    {
        sprintf(file_name_buffer, GALLERY_PATH "/CAP%05d.jpeg", id);
        ffmpeg_fullscreen = lv_canvas_create(lv_layer_top());
        lv_canvas_set_buffer(ffmpeg_fullscreen, canvas_fullscreen_buffer, 320, 240, LV_IMG_CF_TRUE_COLOR);
        canvas_draw_dsc.zoom = zoom_to_width(file_name_buffer, 320);
        lv_canvas_draw_img(ffmpeg_fullscreen, 0, 0, file_name_buffer, &canvas_draw_dsc);
        lv_obj_fade_in(ffmpeg_fullscreen, 500, 0);
    }
    lv_obj_center(ffmpeg_fullscreen);
    if (type == PHOTO_TYPE_RAW_CAPTURE)
        probe_create(id); // 有原始温度数据的照片可以逐点测温
    current_state = GALLERY_STATE_FULLSCREEN;
}

static void full_screen_hide()
{
    if (ffmpeg_fullscreen == NULL)
        return;
    probe_destroy();
    lv_obj_fade_out(ffmpeg_fullscreen, 500, 0);
    lv_obj_del_delayed(ffmpeg_fullscreen, 500);
    ffmpeg_fullscreen = NULL;
    current_state = GALLERY_STATE_LIST;
}

/////////////////////////////////////////////// 照片删除

void createDeleteButton(lv_obj_t *parent)
{
    lv_obj_t *button = lv_btn_create(parent);
    lv_obj_remove_style_all(button);
    lv_obj_set_size(button, 64, 28);
    lv_obj_align(button, LV_ALIGN_BOTTOM_RIGHT, -8, -8);
    lv_obj_set_style_radius(button, 14, 0);
    lv_obj_set_style_bg_color(button, lv_color_hex(0xE0483A), 0);
    lv_obj_set_style_bg_opa(button, LV_OPA_COVER, 0);
    lv_obj_set_style_shadow_width(button, 10, 0);
    lv_obj_set_style_shadow_color(button, lv_color_black(), 0);
    lv_obj_set_style_shadow_opa(button, 120, 0);
    lv_obj_t *label = ui_label(button, &ui_font_cn14, lv_color_white(), "删除");
    lv_obj_center(label);
    lv_obj_fade_in(button, 300, 0);
    lv_obj_set_user_data(button, NULL);
    lv_obj_add_event_cb(button, [](lv_event_t *e)
                        {
        if (e->target->user_data == NULL)
        {
            lv_label_set_text(lv_obj_get_child(e->target, 0), "确认删除");
            lv_anim_size(e->target, 92, 28);
            e->target->user_data = (void*)0x00000004;
        }
        else if (e->target->user_data == (void*)0x00000004)
        {
            image_obj_del_current();
            e->target->user_data = (void*)0x00000008;
            current_state = GALLERY_STATE_LIST;
        } }, LV_EVENT_CLICKED, NULL);
}
/////////////////////////////////////////////// 相册功能及相关状态
void menu_gallery_show()
{
    readFiles(GALLERY_PATH);
    totalImages = getTotalImages();
    centerImageID = totalImages;
    if (totalImages == 0)
    {
        current_mode = MODE_MAINPAGE;
        LOCKLV();
        ui_toast("相册里还没有照片");
        UNLOCKLV();
        return;
    }
    if (totalImages < 4)
    {
        image_spare_left = 4 - totalImages;
    }
    else
    {
        image_spare_left = 0;
    }
    image_obj_create();
    LOCKLV();
    card_gallery.create(lv_layer_top(), 0, GALLERY_CARD_HIDE_Y, 96, 33, LV_ALIGN_TOP_MID);
    card_gallery.show(CARD_ANIM_NONE);
    card_gallery.move(0, GALLERY_CARD_SHOW_Y);
    ui_style_glass(card_gallery.obj, 12, 210);
    lbl_fileid = ui_label(card_gallery.obj, &ui_font_num15, UI_COLOR_TEXT, "");
    lv_obj_align(lbl_fileid, LV_ALIGN_BOTTOM_MID, 0, -1);
    lv_label_set_text_fmt(lbl_fileid, "%d / %d", centerImageID, totalImages);
    UNLOCKLV();
    current_state = GALLERY_STATE_LIST;
    HAL::key_press_event[2] = false; // 菜单按钮事件
    HAL::key_press_event[3] = false; // 全屏切换按钮事件
}

static void menu_gallery_hide()
{
    image_obj_close();
    card_gallery.move(0, GALLERY_CARD_HIDE_Y);
    lv_obj_del_delayed(card_gallery.obj, MY_MOVE_ANIM_DEFAULT_TIME);
    card_gallery.obj = NULL;
    lbl_fileid = NULL;
}

void menu_gallery_loop(bool has_hal_go_back_event)
{
    if (has_hal_go_back_event)
    {
        if (current_state == GALLERY_STATE_LIST)
        {
            LOCKLV();
            menu_gallery_hide();
            current_mode = MODE_MAINPAGE;
            UNLOCKLV();
        }
        else if (current_state == GALLERY_STATE_FULLSCREEN)
        {
            LOCKLV();
            full_screen_hide();
            UNLOCKLV();
        }
    }
    switch (current_state)
    {
    case GALLERY_STATE_LIST:
        if (last_encoder_direction > 0)
        {
            LOCKLV();
            image_obj_slide_right();
            UNLOCKLV();
            last_encoder_direction = 0;
        }
        else if (last_encoder_direction < 0)
        {
            LOCKLV();
            image_obj_slide_left();
            UNLOCKLV();
            last_encoder_direction = 0;
        }
        if (HAL::key_press_event[2])
        {
            HAL::key_press_event[2] = false;
            // printf("Gallery menu requested\n");
            LOCKLV();
            for (int i = 0; i < 5; ++i)
            {
                if (i != ((image_pointer_left + 3 - image_spare_left) % 5))
                {
                    if (lv_obj_get_child_cnt(image_obj[i]) >= 2)
                    {
                        lv_obj_t *btn = lv_obj_get_child(image_obj[i], -1);
                        lv_obj_del(btn);
                    }
                }
            }
            createDeleteButton(image_obj[(image_pointer_left + 3 - image_spare_left) % 5]);
            UNLOCKLV();
            current_state = GALLERY_STATE_MENU;
        }
        if (HAL::key_press_event[3])
        {
            HAL::key_press_event[3] = false;
            LOCKLV();
            full_screen_show(image_src_id[(image_pointer_left + 3 - image_spare_left) % 5]);
            UNLOCKLV();
        }
        break;
    case GALLERY_STATE_FULLSCREEN:
        if (last_encoder_direction != 0)
        {
            LOCKLV();
            probe_move(last_encoder_direction > 0 ? 1 : -1);
            UNLOCKLV();
            last_encoder_direction = 0;
        }
        if (HAL::key_press_event[2])
        {
            HAL::key_press_event[2] = false;
            LOCKLV();
            probe_vertical = !probe_vertical;
            if (probe_root != NULL)
                probe_hint_show();
            UNLOCKLV();
        }
        if (HAL::key_press_event[3])
        {
            HAL::key_press_event[3] = false;
            LOCKLV();
            full_screen_hide();
            UNLOCKLV();
        }
        break; // 原来这里漏了 break，会落到下面的菜单分支
    case GALLERY_STATE_MENU:
        if (last_encoder_direction > 0)
        {
            LOCKLV();
            image_obj_slide_right();
            UNLOCKLV();
            last_encoder_direction = 0;
            current_state = GALLERY_STATE_LIST;
        }
        else if (last_encoder_direction < 0)
        {
            LOCKLV();
            image_obj_slide_left();
            UNLOCKLV();
            last_encoder_direction = 0;
            current_state = GALLERY_STATE_LIST;
        }
        if (HAL::key_press_event[2] || has_hal_go_back_event)
        {
            HAL::key_press_event[2] = false;
            LOCKLV();
            for (int i = 0; i < 5; ++i)
            {
                if (lv_obj_get_child_cnt(image_obj[i]) >= 2)
                {
                    lv_obj_t *btn = lv_obj_get_child(image_obj[i], -1);
                    lv_obj_del(btn);
                }
            }
            UNLOCKLV();
            current_state = GALLERY_STATE_LIST;
        }
        HAL::key_press_event[3] = false;
        break;
    default:
        break;
    }
}