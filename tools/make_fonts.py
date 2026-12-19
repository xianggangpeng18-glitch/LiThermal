"""生成界面字体（src/fonts/ui_font_cn*.c、ui_font_num*.c）

用法：python tools/make_fonts.py <字体目录> <lv_font_conv.js 路径>
字体目录里需要：NotoSansSC-Regular.otf、NotoSansSC-Bold.otf、
               BarlowSemiCondensed-SemiBold.ttf、BarlowSemiCondensed-Bold.ttf（均为 OFL 开源字体）
会扫描 src/ 和 include/ 下所有源码里出现的汉字，只把用到的字放进字体，改了文字后重新跑一遍即可。
"""
import pathlib
import re
import subprocess
import sys

root = pathlib.Path(__file__).resolve().parent.parent
font_dir = pathlib.Path(sys.argv[1])
conv = sys.argv[2]
symbol_font = root / "libs/lvgl/scripts/built_in_font/FontAwesome5-Solid+Brands+Regular.woff"

chars = set()
for p in list((root / "src").rglob("*.cpp")) + list((root / "include").rglob("*.h")):
    if p.name.startswith("httplib") or p.name.startswith("lottie"):
        continue
    text = p.read_text(encoding="utf-8", errors="ignore")
    for lit in re.findall(r'"((?:[^"\\\n]|\\.)*)"', text):
        chars.update(c for c in lit if ord(c) > 0x7E and not 0xE000 <= ord(c) <= 0xF8FF)  # 跳过图标私有区
chars.update("…·‹›°：，。")
cjk = "".join(sorted(chars))
print(f"{len(cjk)} 个非 ASCII 字符")

ascii_range = "0x20-0x7E"
# LVGL 自带符号：电量(满/3/2/1/空)、充电、电源、左右箭头
symbols = "0xF240,0xF241,0xF242,0xF243,0xF244,0xF0E7,0xF011,0xF053,0xF054"


def run(name, size, font, extra=None, rng=ascii_range, sym=None, hint_strong=False):
    out = root / "src/fonts" / f"{name}.c"
    cmd = ["node", conv, "--bpp", "4", "--size", str(size), "--no-compress", "--format", "lvgl",
           "--lv-include", "lvgl.h", "-o", str(out),
           "--font", str(font), "-r", rng]
    if hint_strong:
        cmd += ["--autohint-strong"]  # 小字号汉字：笔画对齐到整像素，减少发虚
    if extra:
        cmd += ["--symbols", extra]
    if sym:
        cmd += ["--font", str(symbol_font), "-r", sym]
    subprocess.run(cmd, check=True)
    print("生成", out.name)


reg = font_dir / "NotoSansSC-Regular.otf"
bold = font_dir / "NotoSansSC-Bold.otf"
num = font_dir / "BarlowSemiCondensed-SemiBold.ttf"
numb = font_dir / "BarlowSemiCondensed-Bold.ttf"
# 中文不要小于 12px：320x240 屏上更小的汉字笔画会糊在一起
run("ui_font_cn12", 12, reg, cjk, sym=symbols, hint_strong=True)
run("ui_font_cn14", 14, reg, cjk, sym=symbols, hint_strong=True)
run("ui_font_cn16b", 16, bold, cjk, hint_strong=True)
run("ui_font_num11", 11, num, "°", sym=symbols)
run("ui_font_num15", 15, num, "°")
run("ui_font_num44", 44, numb, rng="0x20,0x30-0x39,0x3A,0x43,0x45,0x52")
