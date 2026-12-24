"""Render two printable quick guides from the native regression captures."""
from pathlib import Path
import argparse
from PIL import Image, ImageDraw, ImageFont

base = Path(__file__).resolve().parents[2]
cli = argparse.ArgumentParser()
cli.add_argument('game', type=Path)
cli.add_argument('studio', type=Path)
cli.add_argument('gala', type=Path)
cli.add_argument('destination', type=Path)
args = cli.parse_args()
out = args.destination
out.mkdir(exist_ok=True, parents=True)

gold, cream, light, faint = '#ffd194', '#fff6e7', '#dce2f0', '#9faec9'
line = '#394353'
W, H = 2048, 2870
margin = 96
fonts = {}


def write(x, y, text, size, color, bold=False, width=1800, anchor='lm'):
    while True:
        key = (size, bold)
        if key not in fonts:
            fonts[key] = ImageFont.truetype('C:/Windows/Fonts/msyh' + ('bd' if bold else '') + '.ttc', size)
        f = fonts[key]
        if d.textlength(text, font=f) <= width:
            break
        size -= 1
    d.text((x, y), text, font=f, fill=color, anchor=anchor)


def shot(file, x, y, width):
    im = Image.open(file).convert('RGB')
    im = im.resize((width, round(width * 9 / 16)), Image.Resampling.LANCZOS)
    page.paste(im, (x, y))


def key(x, y, name, meaning):
    color = '#282733' if name != 'F9' else gold
    d.rounded_rectangle((x, y-44, x+215, y+44), 13, color, outline='#90714f', width=2)
    write(x+107, y-2, name, 42, gold if name != 'F9' else '#352113', True, 183, 'mm')
    write(x+249, y-2, meaning, 39, light, width=655)


def caption(x, index, name, text):
    write(x, 2514, index, 36, gold, True)
    write(x+103, 2511, name, 43, cream, True, 770)
    for j, line_text in enumerate(text):
        write(x, 2593+j*60, line_text, 36, light, width=892)


for recording in (False, True):
    page = Image.new('RGB', (W, H), '#0b1020')
    d = ImageDraw.Draw(page)
    mark = Image.open(base / 'desktop/art/logo.png').convert('RGBA')
    mark.thumbnail((393, 102), Image.Resampling.LANCZOS)
    page.paste(mark, (margin, 60), mark)
    write(1950, 106, '玩家手册     /     02    录制' if recording else '玩家手册     /     01    游玩', 37, gold, True, anchor='rm')
    d.line((margin, 210, W-margin, 210), line, width=2)
    write(margin, 321, '录下整场浏阳盛典' if recording else '走到河畔，点亮夜空', 85, cream, True)
    write(margin, 432, '先按 G 选节目，再按 F8 选「逐帧导出」。时长选「不限」，点左下角的「导出 · 浏阳盛典」。' if recording else
          '双击「花火人间.exe」进入游戏。移动鼠标转身，沿着步道走动，朝水面上方单击左键燃放。', 41, light, width=1856)
    shot(args.gala / 'export-panel.png' if recording else args.game / 'desktop.png', margin, 514, 1856)
    left = [('F8', '打开录制面板，选择 2K 或 4K'), ('F9', '开始录制，再按一次保存 MP4'), ('F10', '暂停或继续录像，游戏照常运行')] if recording else [
        ('WASD', '行走，按住 Shift 奔跑'), ('空格', '跳跃，落地后可再次起跳'), ('鼠标右键', '按住拉近，滚轮调节远近')]
    right = [('G', '选节目，逐帧导出时不外放'), ('F12', '另存一张无界面的 PNG 原图'), ('F8', '回看本次游戏的上一段录像')] if recording else [
        ('B  /  K', '选烟花，调整花式和主副色'), ('T  /  V', '选场景和时间，切换人称'), ('Esc  /  F', '释放鼠标，恢复鼠标转向')]
    for i, (a, b) in enumerate(zip(left, right)):
        key(margin, 1662+i*118, *a)
        key(1056, 1662+i*118, *b)
    shot(args.studio / 'pure.png' if recording else args.game / 'flame-hud.png', margin, 1964, 896)
    shot(args.studio / 'recorded.png' if recording else args.game / 'liuyang-options.png', 1056, 1964, 896)
    if recording:
        caption(margin, '01', '纯画面', ['仅保留游戏场景、人物和烟花。', '选择「无声」可保存没有音轨的视频。'])
        caption(1056, '02', '带游戏界面', ['保留操作栏和场景信息，隐藏录制提示与菜单。', '两种模式都不会录入麦克风和桌面。'])
        footer = '最小化或退出游戏会结束录制。视频和原图保存在系统「图片」里的「花火人间」文件夹。'
    else:
        caption(margin, '01', '按 N 亲手点燃', ['低头单击放置，再按住左键约一秒点火。', '卡住时，按 O 在设置里点「脱离卡死」。'])
        caption(1056, '02', '按 J 变换花式', ['搜索「浏阳」试试银花原景、双树映月、', '虹色星瀑和万树齐花。按 R 回正镜头。'])
        footer = '画面含强光和闪烁。按 O 关闭爆闪、降低辉光与音量。按 F1 查看更多操作。'
    d.line((margin, 2734, W-margin, 2734), line, width=2)
    write(margin, 2802, footer, 33, faint, width=1856)
    page.save(out / ('02 录制指南.jpg' if recording else '01 快速上手.jpg'), quality=94, subsampling=0)
print(out)
