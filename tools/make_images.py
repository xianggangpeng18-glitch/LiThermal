"""生成界面用到的小图（LVGL C 数组，仅 32 位色深）

用法：python tools/make_images.py <开机背景.png>
  开机背景 = make_bootlogo.py 以 bare 模式生成的图（无进度条、无状态文字），320x240
输出：src/imgs/bootlogo_full.c、src/imgs/marker_max.c、src/imgs/marker_min.c、src/imgs/hud_shade_bottom.c
"""
import pathlib
import sys

from PIL import Image, ImageDraw

root = pathlib.Path(__file__).resolve().parent.parent
out_dir = root / "src/imgs"


def write_c(name, img, alpha):
    img = img.convert("RGBA")
    w, h = img.size
    data = bytearray()
    for r, g, b, a in img.getdata():
        data += bytes((b, g, r, a if alpha else 0xFF))
    lines = []
    for i in range(0, len(data), 24):
        lines.append("  " + ", ".join(f"0x{v:02x}" for v in data[i:i + 24]) + ",")
    cf = "LV_IMG_CF_TRUE_COLOR_ALPHA" if alpha else "LV_IMG_CF_TRUE_COLOR"
    src = f"""// 由 tools/make_images.py 生成，请勿手改
#include "lvgl.h"
#if LV_COLOR_DEPTH != 32
#error "{name} 只生成了 32 位色深的数据"
#endif

static const LV_ATTRIBUTE_MEM_ALIGN LV_ATTRIBUTE_LARGE_CONST uint8_t {name}_map[] = {{
{chr(10).join(lines)}
}};

const lv_img_dsc_t {name} = {{
  .header.cf = {cf},
  .header.always_zero = 0,
  .header.reserved = 0,
  .header.w = {w},
  .header.h = {h},
  .data_size = {len(data)},
  .data = {name}_map,
}};
"""
    (out_dir / f"{name}.c").write_text(src, encoding="utf-8")
    print("生成", name, w, "x", h)


def triangle(color, up):
    s = 8  # 超采样抗锯齿
    big = Image.new("RGBA", (14 * s, 14 * s), (0, 0, 0, 0))
    d = ImageDraw.Draw(big)
    if up:
        pts = [(7 * s, 1 * s), (13 * s, 12 * s), (1 * s, 12 * s)]
    else:
        pts = [(1 * s, 2 * s), (13 * s, 2 * s), (7 * s, 13 * s)]
    d.polygon(pts, fill=(0, 0, 0, 150))  # 深色描边，亮背景上也看得清
    cx = sum(p[0] for p in pts) / 3
    cy = sum(p[1] for p in pts) / 3
    inner = [(cx + (x - cx) * 0.74, cy + (y - cy) * 0.74) for x, y in pts]
    d.polygon(inner, fill=color + (255,))
    return big.resize((14, 14), Image.LANCZOS)


def shade(h=34):
    img = Image.new("RGBA", (4, h))
    for y in range(h):
        t = y / (h - 1)
        a = int(185 * (t ** 1.4))
        for x in range(4):
            img.putpixel((x, y), (6, 7, 10, a))
    return img


write_c("marker_max", triangle((0xFF, 0x6A, 0x50), True), True)
write_c("marker_min", triangle((0x50, 0xDC, 0xFF), False), True)
write_c("hud_shade_bottom", shade(), True)
if len(sys.argv) > 1:
    bg = Image.open(sys.argv[1]).convert("RGB")
    assert bg.size == (320, 240), bg.size
    write_c("bootlogo_full", bg, False)
