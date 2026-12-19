"""生成开机画面：320x240，沿用原文件的 BMP 头（32bit BI_BITFIELDS, 自下而上）。
用法: python make_bootlogo.py <原bootlogo.bmp> <输出.bmp|-> <预览.png> [主标题] [状态文字] [进度0~1]
  状态文字为 "-" 时生成不带状态文字和进度条的背景（给程序里的开机界面用）。
小字（≤14px）在最终分辨率上直接绘制，保留字体微调，避免缩小后发糊。
"""
import sys
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter

SRC, OUT, PREVIEW = sys.argv[1], sys.argv[2], sys.argv[3]
TITLE = sys.argv[4] if len(sys.argv) > 4 else "HONGKONG"
STATUS = sys.argv[5] if len(sys.argv) > 5 else "正在启动系统…"
PROGRESS = float(sys.argv[6]) if len(sys.argv) > 6 else 0.12
FONT_DIR = "C:/Users/xianggang/AppData/Local/Temp/claude/s/567621647746/scratchpad/fonts/"

W, H, S = 320, 240, 4          # 4 倍超采样再缩小，边缘更平滑
SW, SH = W * S, H * S
F = "C:/Windows/Fonts/"

# 铁红(ironbow)色板：热成像最经典的配色
stops = [(0.00, (0, 0, 0)), (0.18, (28, 0, 70)), (0.38, (120, 0, 140)),
         (0.55, (205, 30, 70)), (0.70, (245, 100, 10)), (0.85, (255, 190, 20)),
         (1.00, (255, 255, 235))]
def ironbow(t):
    t = np.clip(t, 0, 1)
    out = np.zeros(t.shape + (3,), np.float32)
    for (a, ca), (b, cb) in zip(stops, stops[1:]):
        m = (t >= a) & (t <= b)
        k = ((t - a) / (b - a))[..., None]
        out[m] = (np.array(ca) * (1 - k) + np.array(cb) * k)[m]
    return out

# ---------- 背景：深色 + 微弱暗角 + 网格 ----------
yy, xx = np.mgrid[0:SH, 0:SW].astype(np.float32)
r = np.hypot((xx - SW / 2) / SW, (yy - SH * 0.45) / SH)
bg = np.zeros((SH, SW, 3), np.float32)
bg[...] = np.array([10, 11, 16]) + (1 - np.clip(r * 1.6, 0, 1))[..., None] * np.array([16, 12, 24])
grid = Image.new("L", (SW, SH), 0)
gd = ImageDraw.Draw(grid)
for x in range(0, SW, 20 * S):
    gd.line([(x, 0), (x, SH)], fill=255, width=1)
for y in range(0, SH, 20 * S):
    gd.line([(0, y), (SW, y)], fill=255, width=1)
bg += (np.asarray(grid, np.float32) / 255)[..., None] * np.array([18, 18, 26]) * (1 - np.clip(r * 1.3, 0, 1))[..., None]

# ---------- 主标题：做成“热成像”效果 ----------
font_title = ImageFont.truetype(F + "bahnschrift.ttf", 46 * S)
try:
    font_title.set_variation_by_name("Bold")
except Exception:
    pass
mask = Image.new("L", (SW, SH), 0)
md = ImageDraw.Draw(mask)
bb = md.textbbox((0, 0), TITLE, font=font_title)
tw, th = bb[2] - bb[0], bb[3] - bb[1]
if tw > SW * 0.76:   # 标题太长时自动缩小
    font_title = font_title.font_variant(size=int(46 * S * SW * 0.76 / tw))
    bb = md.textbbox((0, 0), TITLE, font=font_title)
    tw, th = bb[2] - bb[0], bb[3] - bb[1]
ty = int(SH * 0.40) - th // 2
md.text(((SW - tw) // 2 - bb[0], ty - bb[1]), TITLE, font=font_title, fill=255)
m = np.asarray(mask, np.float32) / 255
glow_wide = np.asarray(mask.filter(ImageFilter.GaussianBlur(26 * S)), np.float32) / 255
glow_mid = np.asarray(mask.filter(ImageFilter.GaussianBlur(7 * S)), np.float32) / 255
heat = glow_wide * 1.6 + glow_mid * 0.9
heat = heat / heat.max()
# 字内部：从下到上温度递增，像真实发热体
vert = np.clip(1 - (yy - ty) / max(th, 1), 0, 1)
heat_text = 0.78 + 0.22 * vert
field = np.maximum(heat * 0.72, m * heat_text)
img = bg + ironbow(field) * np.clip(field * 1.4, 0, 1)[..., None]

# ---------- HUD 元素 ----------
hud = Image.new("RGBA", (SW, SH), (0, 0, 0, 0))
hd = ImageDraw.Draw(hud)
cyan = (80, 220, 255, 230)
dim = (150, 160, 175, 200)
# 取景框四角
L, T, R, B, c = 14 * S, 14 * S, SW - 14 * S, SH - 14 * S, 18 * S
for (x, y, dx, dy) in [(L, T, 1, 1), (R, T, -1, 1), (L, B, 1, -1), (R, B, -1, -1)]:
    hd.line([(x, y), (x + dx * c, y)], fill=cyan, width=2 * S)
    hd.line([(x, y), (x, y + dy * c)], fill=cyan, width=2 * S)
# 中心准星（标题下方）
cx, cy = SW // 2, int(SH * 0.665)
hd.ellipse([cx - 6 * S, cy - 6 * S, cx + 6 * S, cy + 6 * S], outline=cyan, width=S)
for (a, b) in [((cx - 14 * S, cy), (cx - 8 * S, cy)), ((cx + 8 * S, cy), (cx + 14 * S, cy)),
               ((cx, cy - 14 * S), (cx, cy - 8 * S)), ((cx, cy + 8 * S), (cx, cy + 14 * S))]:
    hd.line([a, b], fill=cyan, width=S)
# 右侧温标
bx0, by0, bx1, by1 = SW - 30 * S, 52 * S, SW - 24 * S, SH - 80 * S
bar = ironbow(np.linspace(1, 0, by1 - by0))
bar_img = Image.fromarray(np.repeat(bar[:, None, :], bx1 - bx0, 1).astype(np.uint8))
hud.paste(bar_img.convert("RGBA"), (bx0, by0))
hd.rectangle([bx0 - S, by0 - S, bx1 + S, by1 + S], outline=dim, width=S)
# 小字和进度条在缩小后的 1x 画面上绘制（见下方）

h = np.asarray(hud, np.float32)
a = h[..., 3:4] / 255
img = img * (1 - a) + h[..., :3] * a

final = Image.fromarray(np.clip(img, 0, 255).astype(np.uint8)).resize((W, H), Image.LANCZOS).convert("RGBA")

# ---------- 1x 小字：与程序界面同一套 Noto Sans SC ----------
ov = Image.new("RGBA", (W, H), (0, 0, 0, 0))
od = ImageDraw.Draw(ov)
def font(bold, size):
    return ImageFont.truetype(FONT_DIR + ("NotoSansSC-Bold.otf" if bold else "NotoSansSC-Regular.otf"), size)
dim1 = (165, 172, 188, 255)
od.text((24, 20), "红外热成像", font=font(True, 12), fill=dim1)
od.text((SW // S - 50, 20), "\u25CF 准备就绪", font=font(True, 12), fill=(255, 100, 70, 255), anchor="ra")
bx0, by0, by1 = (SW - 30 * S) // S, 52, (SH - 80 * S) // S
od.text((bx0 - 3, by0 - 2), "高", font=font(False, 11), fill=dim1, anchor="rb")
od.text((bx0 - 3, by1 + 2), "低", font=font(False, 11), fill=dim1, anchor="rt")
od.text((W // 2, ty // S + th // S + 12), "红 外 热 成 像 仪", font=font(True, 14), fill=(215, 222, 235, 255), anchor="mt")
od.text((W // 2, H - 12), "基于 LiThermal 开源项目", font=font(False, 11), fill=(120, 126, 142, 255), anchor="mb")
if STATUS != "-":
    # 与程序里 boot_wait.cpp 的位置一致：文字 y180，进度条 (80,204) 160x3
    od.text((W // 2, 180), STATUS, font=font(False, 14), fill=(200, 204, 216, 255), anchor="mt")
    od.rounded_rectangle([80, 204, 239, 206], radius=1, fill=(60, 64, 80, 255))
    n = max(2, int(160 * PROGRESS))
    grad = ironbow(np.linspace(90 / 255, 242 / 255, n))
    ov.paste(Image.fromarray(np.repeat(grad[None, :, :], 3, 0).astype(np.uint8)).convert("RGBA"), (80, 204))
final = Image.alpha_composite(final, ov).convert("RGB")
final.save(PREVIEW)
if OUT == "-":
    sys.exit(0)

# ---------- 按原文件格式写 BMP ----------
src = open(SRC, "rb").read()
off = int.from_bytes(src[10:14], "little")
header = bytearray(src[:off])
assert header[:2] == b"BM" and int.from_bytes(header[18:22], "little") == W
assert int.from_bytes(header[22:26], "little", signed=True) == H  # 正数=自下而上
assert int.from_bytes(header[28:30], "little") == 32
rgb = np.asarray(final, np.uint8)
bgra = np.dstack([rgb[..., 2], rgb[..., 1], rgb[..., 0], np.full((H, W), 255, np.uint8)])
pix = bgra[::-1].tobytes()
assert len(pix) == len(src) - off
open(OUT, "wb").write(bytes(header) + pix)
print("ok", OUT, len(header) + len(pix), "bytes")
