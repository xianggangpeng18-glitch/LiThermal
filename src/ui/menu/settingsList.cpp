#include "my_main.h"
#include "ui_theme.h"
#include "ui_settings_list.h"

#define ROW_W 284
#define ROW_H 30
#define SWITCH_W 28
#define SWITCH_H 14

typedef enum
{
    ROW_SWITCH,
    ROW_CHOICE,
    ROW_ACTION,
} row_type_t;

typedef struct
{
    row_type_t type;
    lv_obj_t *value;   // 右侧：开关轨道 / 值文字 / 动作文字
    lv_obj_t *preview; // 色板预览（可空）
    slist_get_bool_t get_b;
    slist_set_bool_t set_b;
    slist_get_int_t get_i;
    slist_set_int_t set_i;
    const char *const *options;
    int count;
    bool editing;
} row_data_t;

// 行被删除时释放数据，并清空指针：LVGL 删除过程中还会给这一行发 DEFOCUSED 等事件，
// 之后的回调读到 NULL 直接返回，不能再碰已释放的内存（musl 会把空闲内存还给系统，一读就崩）
static void row_free(lv_event_t *e)
{
    lv_obj_t *row = lv_event_get_target(e);
    lv_obj_set_user_data(row, NULL);
    lv_mem_free(lv_event_get_user_data(e));
}

static lv_obj_t *row_create(lv_obj_t *list, const char *name, row_type_t type, lv_color_t name_color)
{
    lv_obj_t *row = ui_obj(list);
    lv_obj_set_size(row, ROW_W, ROW_H);
    lv_obj_add_flag(row, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(row, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
    lv_obj_set_style_radius(row, 8, 0);
    lv_obj_set_style_bg_opa(row, 26, 0); // 半透明行
    lv_obj_set_style_bg_color(row, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(row, 210, LV_STATE_FOCUSED);
    lv_obj_set_style_bg_opa(row, 225, LV_STATE_EDITED);
    lv_obj_set_style_bg_color(row, UI_COLOR_ROW_FOCUS, LV_STATE_FOCUSED);
    lv_obj_set_style_border_color(row, UI_COLOR_ACCENT, LV_STATE_FOCUSED);
    lv_obj_set_style_border_width(row, 1, LV_STATE_FOCUSED);
    lv_obj_set_style_bg_color(row, UI_COLOR_ROW_EDIT, LV_STATE_EDITED);
    lv_obj_set_style_border_width(row, 2, LV_STATE_EDITED);
    lv_obj_set_style_border_color(row, UI_COLOR_ACCENT, LV_STATE_EDITED);

    lv_obj_t *lbl = ui_label(row, &ui_font_cn14, name_color, name);
    lv_obj_align(lbl, LV_ALIGN_LEFT_MID, 10, 0);

    row_data_t *d = (row_data_t *)lv_mem_alloc(sizeof(row_data_t));
    lv_memset_00(d, sizeof(row_data_t));
    d->type = type;
    lv_obj_set_user_data(row, d);
    lv_obj_add_event_cb(row, row_free, LV_EVENT_DELETE, d);
    lv_group_add_obj(lv_group_get_default(), row);
    return row;
}

/* ---------- 开关 ---------- */
static void switch_draw(lv_obj_t *track, bool on, bool anim)
{
    lv_obj_t *knob = lv_obj_get_child(track, 0);
    lv_obj_set_style_bg_color(track, on ? UI_COLOR_ACCENT : lv_color_hex(0x4A4E5C), 0);
    lv_coord_t x = on ? SWITCH_W - SWITCH_H + 2 : 2;
    if (anim)
        lv_anim_move(knob, x, 2, 150, 0);
    else
        lv_obj_set_pos(knob, x, 2);
}

static void switch_event(lv_event_t *e)
{
    lv_obj_t *row = lv_event_get_target(e);
    row_data_t *d = (row_data_t *)lv_obj_get_user_data(row);
    if (d == NULL)
        return;
    bool v = !d->get_b();
    d->set_b(v);
    switch_draw(d->value, v, true);
}

lv_obj_t *slist_add_switch(lv_obj_t *list, const char *name, slist_get_bool_t get, slist_set_bool_t set)
{
    lv_obj_t *row = row_create(list, name, ROW_SWITCH, UI_COLOR_TEXT);
    row_data_t *d = (row_data_t *)lv_obj_get_user_data(row);
    d->get_b = get;
    d->set_b = set;
    lv_obj_t *track = ui_obj(row);
    lv_obj_set_size(track, SWITCH_W, SWITCH_H);
    lv_obj_set_style_radius(track, SWITCH_H / 2, 0);
    lv_obj_set_style_bg_opa(track, LV_OPA_COVER, 0);
    lv_obj_align(track, LV_ALIGN_RIGHT_MID, -10, 0);
    lv_obj_t *knob = ui_obj(track);
    lv_obj_set_size(knob, SWITCH_H - 4, SWITCH_H - 4);
    lv_obj_set_style_radius(knob, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(knob, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(knob, LV_OPA_COVER, 0);
    d->value = track;
    switch_draw(track, get(), false);
    lv_obj_add_event_cb(row, switch_event, LV_EVENT_CLICKED, NULL);
    return row;
}

/* ---------- 多选一 ---------- */
static void choice_draw(lv_obj_t *row)
{
    row_data_t *d = (row_data_t *)lv_obj_get_user_data(row);
    if (d == NULL)
        return;
    int v = d->get_i();
    if (v < 0 || v >= d->count)
        v = 0;
    if (d->editing)
        lv_label_set_text_fmt(d->value, "‹  %s  ›", d->options[v]);
    else
        lv_label_set_text(d->value, d->options[v]);
    lv_obj_set_style_text_color(d->value, d->editing ? UI_COLOR_ACCENT : UI_COLOR_SUB, 0);
    if (d->preview)
        ui_palette_bar_set(d->preview, v);
}

static void choice_set_editing(lv_obj_t *row, bool editing)
{
    row_data_t *d = (row_data_t *)lv_obj_get_user_data(row);
    if (d == NULL)
        return;
    d->editing = editing;
    if (editing)
        lv_obj_add_state(row, LV_STATE_EDITED);
    else
        lv_obj_clear_state(row, LV_STATE_EDITED);
    choice_draw(row);
}

static void choice_event(lv_event_t *e)
{
    lv_obj_t *row = lv_event_get_target(e);
    row_data_t *d = (row_data_t *)lv_obj_get_user_data(row);
    if (d == NULL || row->being_deleted)
        return;
    lv_group_t *g = (lv_group_t *)lv_obj_get_group(row);
    switch (lv_event_get_code(e))
    {
    case LV_EVENT_CLICKED:
        // 按下：进入/退出改值。改值时旋钮的转动会变成 LV_EVENT_KEY 发给本行
        choice_set_editing(row, !d->editing);
        lv_group_set_editing(g, d->editing);
        break;
    case LV_EVENT_KEY:
    {
        if (!d->editing)
            break;
        uint32_t key = lv_event_get_key(e);
        int step = 0;
        if (key == LV_KEY_RIGHT || key == LV_KEY_UP)
            step = 1;
        else if (key == LV_KEY_LEFT || key == LV_KEY_DOWN)
            step = -1;
        if (step == 0)
            break;
        int v = d->get_i() + step;
        if (v < 0)
            v = d->count - 1;
        if (v >= d->count)
            v = 0;
        d->set_i(v);
        choice_draw(row);
        break;
    }
    case LV_EVENT_DEFOCUSED:
        if (d->editing)
            choice_set_editing(row, false);
        break;
    default:
        break;
    }
}

lv_obj_t *slist_add_choice(lv_obj_t *list, const char *name, const char *const *options, int count,
                           slist_get_int_t get, slist_set_int_t set, bool palette_preview)
{
    lv_obj_t *row = row_create(list, name, ROW_CHOICE, UI_COLOR_TEXT);
    row_data_t *d = (row_data_t *)lv_obj_get_user_data(row);
    d->get_i = get;
    d->set_i = set;
    d->options = options;
    d->count = count;
    lv_obj_t *box = ui_obj(row);
    lv_obj_set_size(box, LV_SIZE_CONTENT, ROW_H);
    lv_obj_set_flex_flow(box, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(box, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(box, 6, 0);
    lv_obj_align(box, LV_ALIGN_RIGHT_MID, -10, 0);
    if (palette_preview)
        d->preview = ui_palette_bar_create(box, 26, 8);
    d->value = ui_label(box, &ui_font_cn14, UI_COLOR_SUB, "");
    choice_draw(row);
    lv_obj_add_event_cb(row, choice_event, LV_EVENT_ALL, NULL);
    return row;
}

/* ---------- 动作 ---------- */
lv_obj_t *slist_add_action(lv_obj_t *list, const char *name, const char *value, lv_event_cb_t cb, bool danger)
{
    lv_obj_t *row = row_create(list, name, ROW_ACTION, danger ? UI_COLOR_DANGER : UI_COLOR_TEXT);
    row_data_t *d = (row_data_t *)lv_obj_get_user_data(row);
    d->value = ui_label(row, &ui_font_cn14, UI_COLOR_SUB, value);
    lv_obj_align(d->value, LV_ALIGN_RIGHT_MID, -10, 0);
    lv_obj_add_event_cb(row, cb, LV_EVENT_CLICKED, NULL);
    return row;
}

void slist_set_value_text(lv_obj_t *row, const char *text)
{
    row_data_t *d = (row_data_t *)lv_obj_get_user_data(row);
    if (d == NULL)
        return;
    lv_label_set_text(d->value, text);
}

lv_obj_t *slist_add_note(lv_obj_t *list, const char *text)
{
    lv_obj_t *lbl = ui_label(list, &ui_font_cn12, UI_COLOR_HINT, text);
    lv_obj_set_width(lbl, ROW_W);
    lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_line_space(lbl, 3, 0);
    lv_obj_set_style_pad_ver(lbl, 6, 0);
    return lbl;
}

/* ---------- 整体 ---------- */
lv_obj_t *slist_create(lv_obj_t *card, const char *title)
{
    ui_style_glass(card, 14, 190);
    lv_obj_t *t = ui_label(card, &ui_font_cn16b, UI_COLOR_TEXT, title);
    lv_obj_set_pos(t, 14, 6);
    lv_obj_t *hint = ui_label(card, &ui_font_cn12, UI_COLOR_HINT, "菜单键返回");
    lv_obj_align(hint, LV_ALIGN_TOP_RIGHT, -14, 10);

    lv_obj_t *list = ui_obj(card);
    lv_obj_set_pos(list, 8, 32);
    lv_obj_set_size(list, ROW_W + 8, lv_obj_get_style_height(card, 0) - 38); // 布局还没刷新，读样式里的高度
    lv_obj_add_flag(list, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(list, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(list, LV_SCROLLBAR_MODE_ACTIVE);
    lv_obj_set_style_width(list, 3, LV_PART_SCROLLBAR);
    lv_obj_set_style_radius(list, 2, LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_color(list, UI_COLOR_ACCENT, LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_opa(list, 150, LV_PART_SCROLLBAR);
    lv_obj_set_style_pad_right(list, 1, LV_PART_SCROLLBAR);
    lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(list, 4, 0);
    lv_obj_set_style_pad_bottom(list, 4, 0);
    return list;
}

void slist_refresh(lv_obj_t *list)
{
    uint32_t n = lv_obj_get_child_cnt(list);
    for (uint32_t i = 0; i < n; ++i)
    {
        lv_obj_t *row = lv_obj_get_child(list, i);
        if (!lv_obj_has_flag(row, LV_OBJ_FLAG_CLICKABLE))
            continue; // 说明文字
        row_data_t *d = (row_data_t *)lv_obj_get_user_data(row);
        if (d == NULL)
            continue;
        if (d->type == ROW_SWITCH)
            switch_draw(d->value, d->get_b(), true);
        else if (d->type == ROW_CHOICE)
            choice_draw(row);
    }
}

void slist_leave(lv_obj_t *list)
{
    if (list == NULL || !lv_obj_is_valid(list))
        return;
    lv_group_t *g = lv_group_get_default();
    if (g)
        lv_group_set_editing(g, false);
    uint32_t n = lv_obj_get_child_cnt(list);
    for (uint32_t i = 0; i < n; ++i)
    {
        lv_obj_t *row = lv_obj_get_child(list, i);
        if (!lv_obj_has_flag(row, LV_OBJ_FLAG_CLICKABLE))
            continue;
        row_data_t *d = (row_data_t *)lv_obj_get_user_data(row);
        if (d != NULL && d->type == ROW_CHOICE && d->editing)
            choice_set_editing(row, false);
    }
    // 卡片落下前先把所有行移出按键组：
    // 否则删除时焦点会在一行行“正在删除”的对象之间跳，还会触发滚动动画
    for (uint32_t i = 0; i < n; ++i)
        lv_obj_clear_flag(lv_obj_get_child(list, i), LV_OBJ_FLAG_SCROLL_ON_FOCUS);
    for (uint32_t i = 0; i < n; ++i)
    {
        lv_obj_t *row = lv_obj_get_child(list, i);
        if (lv_obj_get_group(row))
            lv_group_remove_obj(row);
    }
}
