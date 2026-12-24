"""A self-contained x64 Windows build. Requires MSVC + Windows 10/11 SDK (fxc, rc)."""
import sys, os, subprocess as sp, glob, json, shutil, hashlib
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
src=Path(__file__).resolve().parent
base=src.parent
build=base/'.work'/'native'/'obj'
build.mkdir(exist_ok=True,parents=True)
def msvc():
    where=Path(os.environ['ProgramFiles(x86)'])/'Microsoft Visual Studio'/'Installer'/'vswhere.exe'
    path=sp.check_output([str(where),'-latest','-products','*','-requires','Microsoft.VisualStudio.Component.VC.Tools.x86.x64','-property','installationPath','-utf8']).decode('utf-8-sig').strip()
    if not path:raise RuntimeError("未找到 Visual Studio C++ x64 工具")
    script=Path(path)/'VC'/'Auxiliary'/'Build'/'vcvars64.bat'
    data=sp.check_output(f'call "{script}" >nul && set',shell=True)
    env=dict(os.environ)
    for line in data.decode('mbcs','replace').splitlines():
        if '=' in line and not line.startswith('='):
            k,v=line.split('=',1)
            env[k.upper()]=v
    os.environ.update(env)
def run(*args):
    sp.run(list(map(str,args)),check=True,cwd=build)
def changed(file,data):
    if not file.exists() or file.read_bytes()!=data:file.write_bytes(data)
def shaders():
    def compile_one(pair):
        idx,(file,entry)=pair
        out=build/(entry+'.cso')
        source=src/'shaders'/(file+'.hlsl')
        profile='vs_5_0' if entry.startswith('vs') else 'ps_5_0'
        dependencies=[source, src/'shaders'/'common.hlsli']
        if file=='scene':dependencies.append(src/'shaders'/'park.hlsli')
        if not out.exists() or max(x.stat().st_mtime for x in dependencies)>out.stat().st_mtime:
            run('fxc.exe','/nologo','/T',profile,'/E',entry,'/O3','/Ges','/Qstrip_reflect','/Qstrip_debug','/Fo',out,source)
        return (idx+500,entry,out)
    entries={'scene':'vsFull psSky psWater vsObject psObject vsShadow psShadow vsSprite psSpark psFog','post':'psDown psUp psFinish psPresent psContact psContactMix psNV12'}
    flat=[(k,e) for k,v in entries.items() for e in v.split()]
    with ThreadPoolExecutor(5) as pool: return list(pool.map(compile_one,enumerate(flat)))
def resources():
    blobs=shaders()
    names=['bund.jpg','lake.jpg','alpine.jpg','bund_a.png','lake_a.png','alpine_a.png','day.jpg','dusk.jpg','clouds.jpg','galaxy.jpg','noise.jpg','sea.jpg','moon.jpg','logo.png','places.jpg','tray.jpg']
    names=['spruce.png','wrapping.jpg']+names+[f'{k}{i}.jpg' for k in ['surf','bump'] for i in range(12)]+['garden.png','hetou.jpg']
    blobs.extend((200+i,'im_'+Path(n).stem,src/'art'/n) for i,n in enumerate(names))
    header=''.join(f'constexpr int id_{key}={idx};\n' for idx,key,_ in blobs)
    changed(build/'resource_ids.h',header.encode())
    rc='#pragma code_page(65001)\n#include "windows.h"\n101 ICON "'+(src/'art/huahuo.ico').as_posix()+'"\n'
    rc+=''.join(f'{num} RCDATA "{path.as_posix()}"\n' for num,_,path in blobs)
    rc+=(src/'version.rc').read_text(encoding='utf8')
    changed(build/'resources.rc',rc.encode('utf-8-sig'))
    target=build/'game.res'
    if not target.exists() or target.stat().st_mtime<max(p.stat().st_mtime for p in [build/'resources.rc',src/'art/huahuo.ico']+[b[2] for b in blobs]):
        run('rc.exe','/nologo','/fo','game.res','resources.rc')
def main():
    msvc()
    resources()
    gui='/SUBSYSTEM:WINDOWS'
    files=['main','world','effects','graphics','ui','media','player','verify']
    opts=['/nologo','/std:c++20','/Zc:__cplusplus','/utf-8','/MP5','/EHsc','/O2','/MT','/W3','/wd4244','/wd4267','/wd4305','/DNDEBUG','/DUNICODE','/D_UNICODE','/DNOMINMAX','/DWIN32_LEAN_AND_MEAN','/I'+str(build),'/I'+str(src)]
    headers=[*src.glob('*.h'),*src.glob('*.inl'),build/'resource_ids.h',Path(__file__)]
    stamp=max(x.stat().st_mtime for x in headers)
    todo=[src/(k+'.cpp') for k in files if not (build/(k+'.obj')).exists() or (build/(k+'.obj')).stat().st_mtime<max(stamp,(src/(k+'.cpp')).stat().st_mtime)]
    if todo:run('cl.exe',*opts,'/c',*todo)
    libs='kernel32 user32 gdi32 shell32 shlwapi advapi32 ole32 uuid dxgi d3d11 windowscodecs d2d1 dwrite winmm imm32 mfplat mfreadwrite mfuuid propsys dwmapi delayimp'.split()
    target=build/'Huahuo.exe'
    run('link.exe','/NOLOGO',gui,'/DELAYLOAD:mfplat.dll','/DELAYLOAD:mfreadwrite.dll','/MACHINE:X64','/DYNAMICBASE','/NXCOMPAT','/OPT:REF','/OPT:ICF','/INCREMENTAL:NO','/MANIFEST:EMBED','/MANIFESTINPUT:'+str(src/'game.manifest'),'/OUT:'+str(target),'game.res',*[k+'.obj' for k in files],*[k+'.lib' for k in libs])
    if '--publish' in sys.argv:
        dest=base/'花火人间.exe'
        shutil.copyfile(target,dest)
        print('published',dest)
    print('x64',target,target.stat().st_size,'SHA256',hashlib.sha256(target.read_bytes()).hexdigest())
if __name__=='__main__':main()

