"""Produce the printed guide and a three-frame strip from a native --overhead-4k take."""
import argparse
from functools import lru_cache
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont, ImageOps

here = Path(__file__).resolve().parents[1]
cli = argparse.ArgumentParser()
cli.add_argument("take", type=Path, help="verified --overhead-4k output directory")
cli.add_argument("output", type=Path)
args = cli.parse_args()
args.output.mkdir(exist_ok=True, parents=True)

navy, ivory, pale, muted = "#0b1121", "#fff5e4", "#dee5f0", "#acbbd5"
amber, line = "#ffd297", "#394258"


@lru_cache(None)
def font(size, bold):
    face = "msyhbd.ttc" if bold else "msyh.ttc"
    return ImageFont.truetype("C:/Windows/Fonts/" + face, size)


class Sheet:
    def __init__(self, size):
        self.im = Image.new("RGB", size, navy)
        self.d = ImageDraw.Draw(self.im)
        self.w, self.h = size

    def put(self, x, y, text, size, color=ivory, bold=False, width=None, anchor="lm"):
        limit = width or (x if anchor == "rm" else self.w - x)
        for pt in range(size, int(.84 * size), -1):
            face = font(pt, bold)
            if self.d.textlength(text, font=face) <= limit:
                self.d.text((x, y), text, font=face, fill=color, anchor=anchor)
                return
        raise ValueError("Caption exceeds its allocated space: " + text)

    def photo(self, frame, x, y, width, height):
        path = args.take / f"5-{frame}.png"
        with Image.open(path) as im:
            if im.size != (3840, 2160):
                raise ValueError(f"Expected a 4K capture for {path}")
            photo = ImageOps.fit(im.convert("RGB"), (width, height), Image.Resampling.LANCZOS)
        self.im.paste(photo, (x, y))

    def logo(self, x, y, width):
        with Image.open(here / "art" / "logo.png") as im:
            logo = im.convert("RGBA")
        logo.thumbnail((width, width * 3 // 10), Image.Resampling.LANCZOS)
        self.im.paste(logo, (x, y - logo.height // 2), logo)

    def key(self, x, y, label, w):
        self.d.rounded_rectangle((x, y - 39, x + w, y + 39), 13,
                                 fill="#2a2630", outline="#906e45", width=2)
        self.put(x + w // 2, y - 2, label, 38, amber, True, w - 18, "mm")

    def rule(self, y):
        self.d.line((96, y, self.w - 96, y), line, 2)

    def save(self, filename):
        self.im.save(args.output / filename, quality=96, subsampling=0)
        print(filename, self.im.size)


def guide():
    p = Sheet((2048, 2870))
    p.logo(96, 111, 393)
    p.put(1952, 105, "玩家手册     /     04    亲手点燃", 37, amber, True, anchor="rm")
    p.rule(206)
    p.put(92, 316, "在脚边点燃，抬头看花开", 86, ivory, True)
    p.put(96, 430, "按 B 选「菊花」或「浏阳·火树银花」。七个场景都能玩，默认开场是远景。", 43, pale)
    p.photo(312, 96, 506, 1856, 887)
    p.put(96, 1461, "浏阳河畔    /    浏阳·火树银花", 38, amber, True)
    p.put(1952, 1461, "第一人称    ·    4K 实机画面", 35, muted, anchor="rm")
    p.rule(1538)
    for x, frame, no, title, body in [
            (96, 115, "01", "放下烟花，点亮引线",
             ["按 N 进入近景，对准脚边的平地。", "单击左键放下，松开，再按住约一秒。",
              "看到引线冒火星后松手。提前松手会中断。"]),
            (1056, 183, "02", "往后退，自己抬头",
             ["按 S 后退，按住 Shift + S 可以跑开。", "看到筒口喷焰，把鼠标向上推，看向头顶。",
              "镜头不会跟拍。反转纵轴时，向下移动鼠标。"])]:
        p.put(x, 1628, no, 40, amber, True)
        p.put(x + 89, 1624, title, 49, ivory, True, 796)
        p.photo(frame, x, 1707, 896, 504)
        for i, row in enumerate(body):
            p.put(x, 2292 + i * 68, row, 39, pale, width=897)
    p.rule(2514)
    for x, key, w, meaning in [(96, "N", 110, "返回远景"), (569, "Y", 110, "收回未点燃的烟花"),
                               (1360, "F9", 125, "开始录制或保存")]:
        p.key(x, 2611, key, w)
        p.put(x + w + 31, 2609, meaning, 39, ivory, True)
    p.put(96, 2733, "卡住时按 O，在设置里点「脱离卡死」。回到场景起点后，烟花和录像都会继续。", 36, amber)
    p.put(96, 2800, "喷花和鞭炮在地面燃放。仙女棒点亮后，可用鼠标在空中画出光轨。", 35, muted)
    p.save("04 脚边点燃.jpg")


def strip():
    p = Sheet((2592, 758))
    p.logo(44, 76, 286)
    p.put(390, 78, "脚边点燃  ·  手动抬头", 51, ivory, True)
    p.put(2548, 80, "浏阳河畔     /     火树银花     ·     4K 实机截帧", 35, muted, anchor="rm")
    for i, (frame, action) in enumerate([(115, "按住左键，点亮引线"), (183, "按 S 后退，看烟花出筒"),
                                          (727, "移动鼠标，抬头看花开")]):
        x = 44 + i * 840
        p.photo(frame, x, 151, 824, 464)
        p.d.line((x, 615, x + 78, 615), amber, 5)
        p.put(x, 678, f"0{i + 1}", 38, amber, True)
        p.put(x + 84, 674, action, 45, ivory, True, 736)
    p.save("脚边点燃与手动抬头.jpg")


guide()
strip()
