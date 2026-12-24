"""Windows local regression for closing the normal message loop while recording.

Build a separate test executable: allow the loop to advance with a hidden
window and suppress speaker output. The release files are never replaced.
"""
from pathlib import Path
from ctypes import POINTER, WINFUNCTYPE, WinDLL, byref, create_unicode_buffer
from ctypes.wintypes import BOOL, DWORD, HWND, LPARAM, UINT, WPARAM
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import time
import uuid

from audit_captures import clips, decode


def build_isolated(folder):
    source = Path(__file__).resolve().parents[1]
    copy = folder / 'desktop'
    shutil.copytree(source, copy)
    entry = copy / 'main.cpp'
    code = entry.read_bytes()
    for before, after in [
        (b'if(app->minimized||nShow==SW_HIDE)', b'if(app->minimized)'),
        (b'if(!verify&&!speaker.open())', b'if(!verify&&!customRoot&&!speaker.open())'),
    ]:
        assert code.count(before) == 1, 'Review the hidden-window test for the current source'
        code = code.replace(before, after)
    entry.write_bytes(code)
    subprocess.run([sys.executable, '-B', '-X', 'utf8', str(copy / 'build.py')], cwd=folder, check=True)
    return folder / '.work/native/obj/Huahuo.exe'


def message(pid, kind, value=0):
    user = WinDLL('user32', use_last_error=True)
    callback = WINFUNCTYPE(BOOL, HWND, LPARAM)
    user.EnumWindows.argtypes = [callback, LPARAM]
    user.GetWindowThreadProcessId.argtypes = [HWND, POINTER(DWORD)]
    user.PostMessageW.argtypes = [HWND, UINT, WPARAM, LPARAM]
    sent = False

    @callback
    def each(window, _):
        nonlocal sent
        owner = DWORD()
        user.GetWindowThreadProcessId(HWND(window), byref(owner))
        if owner.value == pid and not user.IsWindowVisible(HWND(window)):
            name = create_unicode_buffer(128)
            user.GetClassNameW(HWND(window), name, len(name))
            if name.value == 'HuahuoPeopleDesktop2':
                sent = bool(user.PostMessageW(window, kind, value, 0))
                return False
        return True

    user.EnumWindows(each, 0)
    assert sent, 'Could not identify the hidden, process-owned game window'


def test(exe, root):
    prefs = Path(os.environ['LOCALAPPDATA']) / 'Huahuo3D/偏好.ini'

    def digest():
        return hashlib.sha256(prefs.read_bytes()).hexdigest() if prefs.exists() else None

    before = digest()
    info = subprocess.STARTUPINFO()
    info.dwFlags |= subprocess.STARTF_USESHOWWINDOW
    info.wShowWindow = subprocess.SW_HIDE
    child = subprocess.Popen([str(exe)], startupinfo=info, cwd=root,
                             env=os.environ | {'TEMP': str(root), 'TMP': str(root)})
    location = root / ('Huahuo-hidden-' + str(child.pid))
    log = location / 'Huahuo3D/运行记录.log'

    def wait_for(text, count=1):
        limit = time.monotonic() + 25
        while child.poll() is None and time.monotonic() < limit:
            if log.exists() and log.read_text(encoding='utf8', errors='replace').count(text) >= count:
                return
            time.sleep(.05)
        raise RuntimeError(f'No {text!r} in {log}')

    def key(vk):
        assert child.poll() is None
        down = 0x104 if vk == 0x79 else 0x100
        message(child.pid, down, vk)
        message(child.pid, down + 1, vk)

    try:
        wait_for('首帧已呈现')
        key(0x77)   # F8
        time.sleep(.25)
        key(0x78)   # F9
        wait_for('开始录制')
        time.sleep(.95)
        key(0x78)
        wait_for('录像已写入')
        key(0x78)
        wait_for('开始录制', 2)
        time.sleep(1.45)
        key(0x79)   # F10, WM_SYSKEY
        time.sleep(1.3)
        key(0x79)
        key(ord('V'))
        key(0x7B)   # F12, during recording
        wait_for('照片已写入')
        time.sleep(1.15)
    finally:
        if child.poll() is None:
            message(child.pid, 0x10)  # WM_CLOSE, only on our own hidden window
        child.wait(timeout=30)
    assert child.returncode == 0 and before == digest()
    events = log.read_text(encoding='utf8')
    assert events.rstrip().endswith('退出完成') and '异常' not in events, events
    stored = [int(n) for n in re.findall(r'录像已写入\s+(\d+) 帧', events)]
    assert len(stored) == 2, events
    photos = list((location / '花火人间').glob('*.png'))
    assert len(photos) == 1 and '.writing-' not in photos[0].name
    report = []
    for i, path in enumerate(clips(location, 2)):
        times, media = decode(path)
        assert len(times) == stored[i] > 1 and '2560x1440' in media and 'Audio: aac' in media
        duration = int(re.findall(r'n_samples:\s*(\d+)', media)[-1]) / 96000
        assert abs(duration - times[-1]) < .35
        assert (.6 < duration < 1.55) if i == 0 else (2.2 < duration < 3.6)
        report.append(dict(file=path.name, frames=len(times), audio_seconds=duration, last_frame=times[-1]))
    (root / 'exit-results.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf8')
    print(events, report)
    print('PASS short recording, pause, resume, photo, close during recording, preferences intact')


if __name__ == '__main__':
    root = Path(__file__).resolve().parents[2] / '.work/native' / ('exit-' + uuid.uuid4().hex[:10])
    root.mkdir(parents=True)
    print('Isolated recording test', root, flush=True)
    test(build_isolated(root), root)
