#pragma once
// 设置卡片里的列表：一行一个设置项，旋钮上下选，按下切换/进入改值
#include <lvgl.h>

typedef bool (*slist_get_bool_t)();
typedef void (*slist_set_bool_t)(bool v);
typedef int (*slist_get_int_t)();
typedef void (*slist_set_int_t)(int v);

// 在卡片上画好标题栏并返回列表容器
lv_obj_t *slist_create(lv_obj_t *card, const char *title);
// 开关
lv_obj_t *slist_add_switch(lv_obj_t *list, const char *name, slist_get_bool_t get, slist_set_bool_t set);
// 多选一：按下进入改值（‹ 值 ›），转旋钮改，再按退出。改动立即生效
lv_obj_t *slist_add_choice(lv_obj_t *list, const char *name, const char *const *options, int count,
                           slist_get_int_t get, slist_set_int_t set, bool palette_preview = false);
// 动作：按下触发 cb，value 是右侧小字
lv_obj_t *slist_add_action(lv_obj_t *list, const char *name, const char *value, lv_event_cb_t cb, bool danger = false);
// 底部说明文字（不可选中）
lv_obj_t *slist_add_note(lv_obj_t *list, const char *text);
// 修改动作行右侧的文字
void slist_set_value_text(lv_obj_t *row, const char *text);
// 从存储重新读取所有行的显示（恢复默认后用）
void slist_refresh(lv_obj_t *list);
// 关闭卡片前调用：退出改值状态
void slist_leave(lv_obj_t *list);
