#pragma once
// 用模组返回的原始温度数据（160x120 float，.raw 文件）生成照片和读取任意点温度
#define PHOTO_RAW_W 160
#define PHOTO_RAW_H 120

// 按下快门的瞬间调用：把屏幕上正在显示的 320x240 视频帧存下来作为照片底图
// （视频经过模组的细节增强，比原始温度数据清晰得多）
void photo_grab_frame();

// 生成照片 <name>.jpeg：底图用 photo_grab_frame() 抓的视频帧（没抓到时才用原始温度数据上色），
// 再叠加最高/最低温标记、中心温度、色标、发射率（温度均取自 <name>.raw）。
// 失败返回 false（保留模组原来的照片）。在非 LVGL 线程调用，内部会短暂 LOCKLV。
bool photo_render_from_raw(const char *name);

// 读取原始温度数据到 out[PHOTO_RAW_W * PHOTO_RAW_H]
bool photo_raw_load(const char *raw_path, float *out);
