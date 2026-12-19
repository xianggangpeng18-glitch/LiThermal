#include "my_main.h"
#include "ui_theme.h"

static void doPoweroff()
{
    printf("Poweroff!\n");
    settings_save();
    global_poweroff_request = true;// 此处通知HAL线程关机，然后返回，在此注册背光渐暗动画。主线程等待动画完全结束（500ms 左右）再启动关机流程
}
bool poweroff_started = true;
static MyCard mycardPower;
static lv_obj_t *blackOverlay = NULL;
static int32_t animation_opa = 0;
static lv_obj_t *lbl_power_off_prompt = NULL;
static lv_obj_t *power_bar = NULL; // 卡片底部的长按进度条
static void lv_ui_poweroff()
{
    if (blackOverlay != NULL)
        return;
    LOCKLV();
    blackOverlay = lv_obj_create(lv_layer_sys());
    mycardPower.create(lv_layer_sys());
    lv_obj_set_style_border_width(blackOverlay, 0, 0);
    lv_obj_set_style_radius(blackOverlay, 0, 0);
    lv_obj_set_size(blackOverlay, 320, 240);
    lv_obj_set_style_opa(blackOverlay, 0, 0);
    lv_obj_set_style_bg_color(blackOverlay, lv_color_hex(0x000000), 0);
    ui_style_glass(mycardPower.obj, 12, 235);
    lv_obj_set_style_clip_corner(mycardPower.obj, true, 0);
    if (lbl_power_off_prompt == NULL || (lv_obj_is_valid(lbl_power_off_prompt) == false))
    {
        lv_obj_t *icon = ui_label(mycardPower.obj, &ui_font_cn12, UI_COLOR_ACCENT, LV_SYMBOL_POWER);
        lv_obj_align(icon, LV_ALIGN_LEFT_MID, 12, -1);
        lbl_power_off_prompt = ui_label(mycardPower.obj, &ui_font_cn12, UI_COLOR_TEXT, "");
        lv_obj_align(lbl_power_off_prompt, LV_ALIGN_LEFT_MID, 32, -1);
        power_bar = ui_obj(mycardPower.obj);
        lv_obj_set_size(power_bar, 0, 3);
        lv_obj_align(power_bar, LV_ALIGN_BOTTOM_LEFT, 0, 0);
        lv_obj_set_style_bg_opa(power_bar, LV_OPA_COVER, 0);
        lv_obj_set_style_bg_color(power_bar, lv_color_hex(0xFFC14A), 0);
        lv_obj_set_style_bg_grad_color(power_bar, lv_color_hex(0xE0483A), 0);
        lv_obj_set_style_bg_grad_dir(power_bar, LV_GRAD_DIR_HOR, 0);
    }
    mycardPower.show(CARD_ANIM_NONE);
    mycardPower.move(10, 10, false);
    mycardPower.size(150, 42);
    lv_obj_move_foreground(mycardPower.obj);
    lv_obj_move_background(blackOverlay);
    lv_timer_create([](lv_timer_t *timer)
                    {
        if (animation_opa < 0)
            animation_opa = 0;
        if (animation_opa > 255)
            animation_opa = 255;
        lv_obj_set_style_opa(blackOverlay, animation_opa, 0);
        lv_label_set_text_fmt(lbl_power_off_prompt, "长按 %d 秒后关机", ((255 - animation_opa) >> 6) + 1);
        if (lv_obj_is_valid(power_bar))
            lv_obj_set_width(power_bar, 150 * animation_opa / 255);
        if (poweroff_started)
        {
            if (animation_opa == 255)
            {
                lv_label_set_text(lbl_power_off_prompt, "正在关机");
                lv_obj_fade_out(mycardPower.obj, 500, 0);
                doPoweroff();
                lv_timer_del(timer);
                return;
            }
            else
            {
                animation_opa += 2;
            }
        }
        else
        {
            if (animation_opa == 0)
            {
                animation_opa = 0;
                lv_obj_del(blackOverlay);
                blackOverlay = NULL;
                mycardPower.size(0, 0);
                lv_timer_del(timer);
                return;
            }
            else
            {
                animation_opa -= 8;
            }
        } }, 25, NULL);
    UNLOCKLV();
}

void refresh_poweroff_key()
{
    if (HAL::key_pressed[0] == true)
    {
        poweroff_started = true;
        lv_ui_poweroff();
    }
    else
    {
        poweroff_started = false;
    }
}
