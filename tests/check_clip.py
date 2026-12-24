"""Decode browser captures and check the frame timeline, including short takes."""
import re
import subprocess
import imageio_ffmpeg


def inspect_clip(path):
    result = subprocess.run([
        imageio_ffmpeg.get_ffmpeg_exe(), '-nostdin', '-hide_banner', '-nostats',
        '-xerror', '-i', str(path), '-vf', 'showinfo=checksum=1', '-f', 'null', '-'
    ], stderr=subprocess.PIPE, stdout=subprocess.DEVNULL, timeout=40)
    log = result.stderr.decode('utf-8', 'replace')
    assert result.returncode == 0, log[-1000:]
    frames = re.findall(r'\bn:\s*\d+\s+pts:\s*-?\d+\s+pts_time:\s*([+\-.e\d]+).*?\bs:(\d+x\d+).*?\bchecksum:([0-9A-F]{8})', log)
    assert frames, log[-1000:]
    times = [float(t) for t, _, _ in frames]
    assert all(x < y for x, y in zip(times, times[1:])), times
    assert all(size == frames[0][1] for _, size, _ in frames), 'Output dimensions changed'
    return {
        'frames': len(frames), 'span': times[-1] - times[0],
        'unique': len({checksum for _, _, checksum in frames}),
        'size': frames[0][1], 'audio': 'Audio:' in log,
    }
