"""Validate 2K/4K MP4s written by the interactive game, including live mode."""
from pathlib import Path
import argparse
import json
import re
import subprocess as sp
from PIL import Image, ImageStat, ImageChops
import imageio_ffmpeg
from inspect_media import inspect


def clips(root, count):
    files = sorted((root / '花火人间').glob('*.mp4'))
    assert len(files) == count and not any('writing-' in x.name for x in files)
    return files


def decode(path, audio=True):
    args = [imageio_ffmpeg.get_ffmpeg_exe(), '-nostdin', '-hide_banner', '-nostats',
            '-xerror', '-i', str(path), '-vf', 'showinfo=checksum=1']
    if audio:
        args += ['-af', 'volumedetect']
    proc = sp.run(args + ['-f', 'null', '-'], stdout=sp.DEVNULL, stderr=sp.PIPE)
    log = proc.stderr.decode('utf8', 'replace')
    assert proc.returncode == 0 and 'non monotonically' not in log.lower(), log[-500:]
    times = list(map(float, re.findall(r'\bn:\s*\d+\s+pts:\s*\d+\s+pts_time:\s*([.\d]+)', log)))
    checksums = re.findall(r'\bchecksum:([0-9A-F]{8})', log)
    assert times and times[0] == 0 and len(times) == len(checksums)
    assert len(set(checksums)) == len(times)
    assert all(y > x for x, y in zip(times, times[1:]))
    return times, log


def live(root):
    records = [x for x in (root / 'result.txt').read_text('utf8').splitlines() if x.startswith('LIVE ')]
    assert len(records) == 2
    for file, row in zip(clips(root, 2), records):
        values = row.split()
        stats = dict(zip(values[2::2], map(float, values[3::2])))
        width = int(values[1])
        video = f'{width}x{width * 9 // 16}'
        times, log = decode(file)
        assert video in log and 'Video: h264' in log and 'Audio: aac' in log
        assert '48000 Hz, stereo' in log and len(times) == stats['submitted']
        # At low frame rates timestamps are intentionally variable. Ensure both
        # streams follow the recording clock, excluding F10 pause time.
        sound = int(re.findall(r'n_samples:\s*(\d+)', log)[-1]) / 96000
        stats.update(audio_s=sound, last_frame_s=times[-1], max_gap_s=max(b-a for a,b in zip(times, times[1:])))
        assert abs(stats['movie_s'] - sound) < .052
        assert abs(stats['movie_s'] - times[-1]) < .35
        assert abs(stats['wall_s'] - stats['paused_s'] - stats['movie_s']) < .35
        assert stats['paused_s'] >= 1
        assert float(re.findall(r'mean_volume:\s*([-+.\d]+) dB', log)[-1]) > -68
        output = json.dumps(dict(file=file.name, resolution=video, **stats), ensure_ascii=False, indent=2)
        print(output)
        file.with_suffix('.audit.json').write_text(output, encoding='utf8')


def studio(root, ultra):
    hud, silent, minimized, show = clips(root, 4)
    for file, frames in [(hud, 300), (minimized, 27), (show, 73)]:
        inspect(file, frames, 2560, 1440, 1)
    inspect(clips(ultra, 1)[0], 65, 3840, 2160, 1)
    times, log = decode(silent, False)
    assert 'Audio:' not in log and '2560x1440' in log and len(times) == 75
    assert all(abs(t - i / 30) < .002 for i, t in enumerate(times))
    silent.with_suffix('.audit.json').write_text(json.dumps({'audio': False, 'unique_frames': len(times)}))
    # Compare decoded frame 42 with the source captured by the native audit.
    data = sp.check_output([imageio_ffmpeg.get_ffmpeg_exe(), '-nostdin', '-v', 'error',
                            '-i', str(hud), '-vf', 'select=eq(n\\,41)', '-frames:v', '1',
                            '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-'])
    frame = Image.frombytes('RGB', (2560, 1440), data)
    frame.save(root / 'decoded.png')
    reference = Image.open(root / 'recorded.png').convert('RGB')
    pure = Image.open(root / 'pure.png').convert('RGB')
    delta = ImageStat.Stat(ImageChops.difference(frame, reference)).mean
    controls = (0, 1260, 2560, 1440)
    badge = (1100, 42, 1460, 124)
    assert ImageChops.difference(reference, pure).crop(badge).getbbox() is None
    original = ImageStat.Stat(ImageChops.difference(frame, pure).crop(controls)).mean
    print('Decoded RGB mean absolute error', delta, 'control difference', original)
    assert max(delta) < 6 and min(original) > 12
    print('PASS 2K and 4K with HUD, clean video, silent, minimize and show end')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--live', type=Path)
    parser.add_argument('--studio', type=Path, nargs=2)
    parser.add_argument('--resilience', type=Path)
    args = parser.parse_args()
    if args.live:
        live(args.live)
    if args.studio:
        studio(*args.studio)
    if args.resilience:
        for f, n in zip(clips(args.resilience, 2), [45, 35]):
            inspect(f, n, 2560, 1440, 1)
    assert args.live or args.studio or args.resilience
