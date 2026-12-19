#pragma once
// 用模组返回的原始温度数据（160x120 float，.raw 文件）生成照片和读取任意点温度
#define PHOTO_RAW_W 160
#define PHOTO_RAW_H 120

// 读取 <name>.raw，按当前色板渲染成 320x240 照片（带最高/最低温标记、中心温度、色标、发射率），
// 覆盖写入 <name>.jpeg。失败返回 false（保留模组原来的照片）。
// 在非 LVGL 线程调用，内部会短暂 LOCKLV。
bool photo_render_from_raw(const char *name);

// 读取原始温度数据到 out[PHOTO_RAW_W * PHOTO_RAW_H]
bool photo_raw_load(const char *raw_path, float *out);
