"""Decode both streams and check continuity, unique frames, dimensions and audible sound.
Testing tool only. The game has no dependency on Python or FFmpeg.
"""
import argparse, json, pathlib, re, subprocess as sp
import imageio_ffmpeg

def inspect(path, expected, width, height, unique):
    args=[imageio_ffmpeg.get_ffmpeg_exe(),'-nostdin','-hide_banner','-nostats','-xerror','-i',str(path),
          '-vf','showinfo=checksum=1','-af','volumedetect','-f','null','-']
    proc=sp.run(args,stdout=sp.DEVNULL,stderr=sp.PIPE)
    s=proc.stderr.decode('utf8','replace')
    times=[float(t) for t in re.findall(r'\bn:\s*\d+\s+pts:\s*\d+\s+pts_time:\s*([.\d]+)',s)]
    crc=re.findall(r'\bchecksum:([0-9A-F]{8})',s)
    v=next((x for x in s.splitlines() if 'Video:' in x and 'Stream #' in x),'')
    a=next((x for x in s.splitlines() if 'Audio:' in x and 'Stream #' in x),'')
    def pick(pattern):
        fields=re.findall(pattern,s)
        if not fields:raise ValueError((pattern,s[-500:]))
        return float(fields[-1])
    audio_frames=int(pick(r'n_samples:\s*(\d+)'))//2
    peak=pick(r'max_volume:\s*([-+.\d]+) dB')
    rms=pick(r'mean_volume:\s*([-+.\d]+) dB')
    dv=max([abs(b-a-1/30) for a,b in zip(times,times[1:])],default=0)
    checks={
        'complete_decode':proc.returncode==0 and 'non monotonically' not in s.lower(),
        'H264_30':('h264' in v and f'{width}x{height}' in v and '30 fps' in v),
        'AAC_48_stereo':all(q in a for q in ('aac','48000 Hz','stereo')),
        'frame_count':len(times)==expected,
        'monotonic':bool(times) and min(times)==0 and dv<.002,
        'audio_duration':abs(expected/30-audio_frames/48000)<.052,
        'audio_level':-68<rms<-2 and peak>rms,
        'animated':len(crc)==len(times) and len(set(crc))>=unique*expected
    }
    result={'file':path.name,'size_bytes':path.stat().st_size,'frames':len(times),
         'unique_frames':len(set(crc)),'seconds':round(len(times)/30,5),
         'mean_dB':rms,'peak_dB':peak,'audio_seconds':round(audio_frames/48000,5),
         'frame_error_ms':round(dv*1000,4),'checks':checks}
    print(json.dumps(result,ensure_ascii=False))
    path.with_suffix('.audit.json').write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf8')
    assert all(checks.values()),'Check decoded media'

if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('file',type=pathlib.Path)
    parser.add_argument('frames',type=int)
    parser.add_argument('--width',type=int,default=2560)
    parser.add_argument('--height',type=int,default=1440)
    parser.add_argument('--unique',type=float,default=1)
    ns=parser.parse_args()
    inspect(ns.file,ns.frames,ns.width,ns.height,ns.unique)

