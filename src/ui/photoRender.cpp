// 拍照后处理：模组给的 JPEG 只有 160x120 且压缩很重。
// 底图改用快门瞬间屏幕上的 320x240 视频帧：这台测体温版模组的原始温度数据经过了平滑，
// 而且 32~35℃ 之间有断档，直接上色会丢失细节、出现色块（实测键盘按键轮廓完全消失）；
// 原始数据只用来读温度、定位最高/最低温点
#include "my_main.h"
#include "ui_theme.h"
#include "photoRender.h"
#include "utils/tiny_jpeg.h" // 实现在 camera.cpp 里（TJE_IMPLEMENTATION）

extern "C" const lv_img_dsc_t marker_max;
extern "C" const lv_img_dsc_t marker_min;

#define OUT_W 320
#define OUT_H 240

static float raw[PHOTO_RAW_W * PHOTO_RAW_H];
static lv_color_t photo_buf[OUT_W * OUT_H];
static bool frame_grabbed = false;
extern uint8_t IR_frame_buffer[320 * 240 * 4]; // videoPlayer.cpp：当前显示的视频帧
extern volatile uint32_t IR_frame_count;

void photo_grab_frame()
{
    frame_grabbed = false;
    if (!cameraUtils.connected || IR_frame_count == 0)
        return;
    const uint32_t *src = (const uint32_t *)IR_frame_buffer;
    uint32_t *dst = (uint32_t *)photo_buf;
    for (int i = 0; i < OUT_W * OUT_H; ++i)
        dst[i] = src[i] | 0xFF000000;
    frame_grabbed = true;
}

bool photo_raw_load(const char *raw_path, float *out)
{
    FILE *f = fopen(raw_path, "rb");
    if (f == NULL)
        return false;
    size_t n = fread(out, sizeof(float), PHOTO_RAW_W * PHOTO_RAW_H, f);
    fclose(f);
    if (n != PHOTO_RAW_W * PHOTO_RAW_H)
        return false;
    for (int i = 0; i < PHOTO_RAW_W * PHOTO_RAW_H; ++i)
        if (!isfinite(out[i]) || out[i] < -100 || out[i] > 1000)
            return false;
    return true;
}

// 半透明圆角底 + 文字，(x, y) 为底框左上角
static void draw_tag(lv_obj_t *cv, int x, int y, const char *txt, const lv_font_t *font, lv_color_t color)
{
    lv_point_t sz;
    lv_txt_get_size(&sz, txt, font, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    lv_draw_rect_dsc_t rd;
    lv_draw_rect_dsc_init(&rd);
    rd.bg_color = lv_color_black();
    rd.bg_opa = 140;
    rd.radius = 4;
    lv_canvas_draw_rect(cv, x, y, sz.x + 8, sz.y + 2, &rd);
    lv_draw_label_dsc_t ld;
    lv_draw_label_dsc_init(&ld);
    ld.font = font;
    ld.color = color;
    lv_canvas_draw_text(cv, x + 4, y + 1, sz.x + 2, &ld, txt);
}

static int tag_width(const char *txt, const lv_font_t *font)
{
    lv_point_t sz;
    lv_txt_get_size(&sz, txt, font, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    return sz.x + 8;
}

// 温度点标记：图标 + 读数，读数放在不出画面的一侧
static void draw_point(lv_obj_t *cv, int idx, float t, const lv_img_dsc_t *icon, lv_color_t color)
{
    int px = (idx % PHOTO_RAW_W) * 2 + 1, py = (idx / PHOTO_RAW_W) * 2 + 1;
    lv_draw_img_dsc_t id;
    lv_draw_img_dsc_init(&id);
    lv_canvas_draw_img(cv, px - 7, py - 7, icon, &id);
    char buf[16];
    snprintf(buf, sizeof(buf), "%.1f°", t);
    int w = tag_width(buf, &ui_font_num11);
    int x = px + 10;
    if (x + w > OUT_W - 44) // 右侧留给色标
        x = px - 10 - w;
    int y = LV_CLAMP(2, py - 8, OUT_H - 20);
    draw_tag(cv, LV_CLAMP(2, x, OUT_W - 44 - w), y, buf, &ui_font_num11, color);
}

bool photo_render_from_raw(const char *name)
{
    if (name == NULL)
        return false;
    char path[160];
    snprintf(path, sizeof(path), "%s.raw", name);
    if (!photo_raw_load(path, raw))
        return false;

    int imin = 0, imax = 0;
    for (int i = 1; i < PHOTO_RAW_W * PHOTO_RAW_H; ++i)
    {
        if (raw[i] < raw[imin])
            imin = i;
        if (raw[i] > raw[imax])
            imax = i;
    }
    float tmin = raw[imin], tmax = raw[imax];
    float span = tmax - tmin;
    float lo = tmin;
    if (span < 1.0f) // 画面几乎同温时避免噪声被拉满
    {
        lo = (tmin + tmax) / 2 - 0.5f;
        span = 1.0f;
    }

    // 色板查找表（色标用；没有视频帧时也用它给原始数据上色）
    int pal = globalSettings.colorPalette % UI_PALETTE_COUNT;
    static lv_color_t lut[256];
    for (int i = 0; i < 256; ++i)
        lut[i] = ui_palette_color(pal, i);

    // 没抓到视频帧时：温度双线性插值到 320x240 再上色
    for (int y = 0; y < OUT_H && !frame_grabbed; ++y)
    {
        float sy = (y + 0.5f) * 0.5f - 0.5f;
        if (sy < 0)
            sy = 0;
        int y0 = (int)sy;
        int y1 = y0 + 1 < PHOTO_RAW_H ? y0 + 1 : y0;
        float fy = sy - y0;
        for (int x = 0; x < OUT_W; ++x)
        {
            float sx = (x + 0.5f) * 0.5f - 0.5f;
            if (sx < 0)
                sx = 0;
            int x0 = (int)sx;
            int x1 = x0 + 1 < PHOTO_RAW_W ? x0 + 1 : x0;
            float fx = sx - x0;
            float a = raw[y0 * PHOTO_RAW_W + x0] * (1 - fx) + raw[y0 * PHOTO_RAW_W + x1] * fx;
            float b = raw[y1 * PHOTO_RAW_W + x0] * (1 - fx) + raw[y1 * PHOTO_RAW_W + x1] * fx;
            float t = a * (1 - fy) + b * fy;
            int k = (int)((t - lo) / span * 255.0f + 0.5f);
            photo_buf[y * OUT_W + x] = lut[LV_CLAMP(0, k, 255)];
        }
    }
    float tc = (raw[59 * PHOTO_RAW_W + 79] + raw[59 * PHOTO_RAW_W + 80] + raw[60 * PHOTO_RAW_W + 79] + raw[60 * PHOTO_RAW_W + 80]) / 4;

    // 叠加标注（借一个隐藏的画布对象来用 LVGL 的绘图函数）
    LOCKLV();
    lv_obj_t *cv = lv_canvas_create(lv_layer_top());
    lv_obj_add_flag(cv, LV_OBJ_FLAG_HIDDEN);
    lv_canvas_set_buffer(cv, photo_buf, OUT_W, OUT_H, LV_IMG_CF_TRUE_COLOR);
    char buf[32];

    // 右侧色标
    lv_draw_rect_dsc_t rd;
    lv_draw_rect_dsc_init(&rd);
    rd.bg_color = lv_color_black();
    rd.bg_opa = 140;
    rd.radius = 3;
    lv_canvas_draw_rect(cv, OUT_W - 16, 44, 10, 152, &rd);
    for (int y = 0; y < 148; ++y)
    {
        lv_color_t c = lut[255 - y * 255 / 147];
        for (int x = 0; x < 6; ++x)
            photo_buf[(46 + y) * OUT_W + OUT_W - 14 + x] = c;
    }
    snprintf(buf, sizeof(buf), "%.1f", tmax);
    draw_tag(cv, OUT_W - 4 - tag_width(buf, &ui_font_num11), 24, buf, &ui_font_num11, UI_COLOR_HOT);
    snprintf(buf, sizeof(buf), "%.1f", tmin);
    draw_tag(cv, OUT_W - 4 - tag_width(buf, &ui_font_num11), 200, buf, &ui_font_num11, UI_COLOR_COLD);

    // 中心温度
    if (globalSettings.enableCenterValueDisplay)
    {
        lv_draw_line_dsc_t ld;
        lv_draw_line_dsc_init(&ld);
        ld.width = 3;
        ld.color = lv_color_black();
        ld.opa = 120;
        const int cx = OUT_W / 2, cy = OUT_H / 2;
        lv_point_t h[2] = {{cx - 8, cy}, {cx + 8, cy}}, v[2] = {{cx, cy - 8}, {cx, cy + 8}};
        lv_canvas_draw_line(cv, h, 2, &ld);
        lv_canvas_draw_line(cv, v, 2, &ld);
        ld.width = 1;
        ld.color = lv_color_white();
        ld.opa = LV_OPA_COVER;
        lv_canvas_draw_line(cv, h, 2, &ld);
        lv_canvas_draw_line(cv, v, 2, &ld);
        snprintf(buf, sizeof(buf), "%.1f°", tc);
        draw_tag(cv, cx + 6, cy - 22, buf, &ui_font_num11, UI_COLOR_TEXT);
    }
    // 最高/最低温点（受“最高温标记/最低温标记”开关控制）
    if (globalSettings.enableMinValueDisplay)
        draw_point(cv, imin, tmin, &marker_min, UI_COLOR_COLD);
    if (globalSettings.enableMaxValueDisplay)
        draw_point(cv, imax, tmax, &marker_max, UI_COLOR_HOT);

    // 左下：本次测温用的发射率
    snprintf(buf, sizeof(buf), "发射率 %d.%02d", (int)globalSettings.emissivity / 100, (int)globalSettings.emissivity % 100);
    draw_tag(cv, 6, OUT_H - 22, buf, &ui_font_cn12, UI_COLOR_SUB);

    lv_obj_del(cv);
    UNLOCKLV();
    frame_grabbed = false;

    // 先写临时文件再改名，避免写到一半断电留下坏图
    char tmp[176];
    snprintf(path, sizeof(path), "%s.jpeg", name);
    snprintf(tmp, sizeof(tmp), "%s.tmp", name);
    if (!tje_encode_to_file(tmp, OUT_W, OUT_H, 4, (const unsigned char *)photo_buf))
    {
        remove(tmp);
        return false;
    }
    if (rename(tmp, path) != 0)
    {
        remove(tmp);
        return false;
    }
    return true;
}
