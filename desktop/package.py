"""Assemble the verified, offline Windows build. Packages never include user files."""
from pathlib import Path
import argparse
import hashlib
import shutil
import zipfile

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument('--hash', required=True, help='SHA-256 of the tested EXE')
parser.add_argument('--verify-to', required=True, type=Path, help='Empty directory for extraction')
parser.add_argument('--staging', type=Path, default=root, help='Parent of the new folder and ZIP')
parser.add_argument('--game', type=Path, default=root / '花火人间.exe', help='Verified Windows executable')
args = parser.parse_args()
folder = args.staging / '花火人间-Windows版'
archive = args.staging / '花火人间-Windows原生版.zip'
targets = {
    '花火人间.exe': args.game.resolve(),
    '操作说明.txt': '操作指南/操作说明.txt',
    '01 快速上手.jpg': '操作指南/01 快速上手.jpg',
    '02 录制指南.jpg': '操作指南/02 录制指南.jpg',
    '03 上海迪士尼.jpg': '操作指南/03 上海迪士尼.jpg',
    '04 脚边点燃.jpg': '操作指南/04 脚边点燃.jpg',
    '05 河头老街.jpg': '操作指南/05 河头老街.jpg',
    '资料/脚边点燃与手动抬头.jpg': '操作指南/脚边点燃与手动抬头.jpg',
    '资料/近景点燃与2.3验收.md': 'docs/近景点燃与2.3验收.md',
    '资料/河头老街与2.4验收.md': 'docs/河头老街与2.4验收.md',
    '资料/上海迪士尼.jpg': '操作指南/上海迪士尼.jpg',
    '资料/上海迪士尼-漫游.jpg': '操作指南/上海迪士尼-漫游.jpg',
    '资料/上海迪士尼与2.2验收.md': 'docs/上海迪士尼与2.2验收.md',
    '资料/浏阳河畔.jpg': '操作指南/浏阳河畔.jpg',
    '资料/素材说明.md': 'docs/原生版素材说明.md',
    '资料/ZhiMangXing-OFL.txt': 'assets/licenses/ZhiMangXing-OFL.txt',
    '资料/烟花考据.md': 'docs/烟花考据.md',
    '资料/Windows版验证记录.md': 'docs/Windows版验证记录.md',
    **{f'烟花图鉴/花式{i:02d}.jpg': f'烟花图鉴/花式{i:02d}.jpg' for i in range(1,14)}
}


def sha(file):
    with file.open('rb') as fp:
        return hashlib.file_digest(fp, 'sha256').hexdigest().upper()


if any(p.exists() for p in (folder, archive, args.verify_to)):
    raise FileExistsError('目标已存在，请先独立核对已有版本，避免覆盖')
if sha(args.game) != args.hash.upper():
    raise RuntimeError('交付程序与验收版本不一致')
if not all((root / path).is_file() for path in targets.values()):
    raise FileNotFoundError('发布文件不全')
data = []
folder.mkdir(parents=True)
for name, original in targets.items():
    dst = folder / name
    dst.parent.mkdir(parents=True, exist_ok=True)
    if name == '操作说明.txt':
        dst.write_text((root / original).read_text(encoding='utf8'), encoding='utf-8-sig', newline='\r\n')
    else:
        shutil.copyfile(root / original, dst)
    digest = sha(dst)
    if name == '花火人间.exe' and digest != args.hash.upper():
        raise RuntimeError('复制后的程序与验收版本不一致')
    data.append(digest + '  ' + name)
manifest = 'SHA256.txt'
(folder / manifest).write_text('\n'.join(data)+'\n', encoding='utf8')
expected = list(targets) + [manifest]
with zipfile.ZipFile(archive, 'x', zipfile.ZIP_DEFLATED, compresslevel=7) as z:
    for name in expected:
        z.write(folder / name, folder.name + '/' + name)
with zipfile.ZipFile(archive) as z:
    assert z.testzip() is None
    assert z.namelist() == [folder.name + '/' + name for name in expected]
    z.extractall(args.verify_to)
unpacked = args.verify_to / folder.name
assert len({p for p in unpacked.rglob('*') if p.is_file()}) == len(expected)
for name in expected:
    assert sha(unpacked / name) == sha(folder / name), name
print('PASS gallery, notices, SHA256, ZIP and extracted copy', len(expected))
print('EXE', sha(unpacked / '花火人间.exe'))
print('ZIP', sha(archive), archive.stat().st_size)
