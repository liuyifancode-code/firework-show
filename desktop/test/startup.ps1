param([Parameter(Mandatory=$true)][string]$Game)
$ErrorActionPreference='Stop'
$exe=(Resolve-Path -LiteralPath $Game).Path
$settings=Join-Path $env:LOCALAPPDATA 'Huahuo3D\偏好.ini'
function Get-HuahuoPreferenceHash {
    if(Test-Path -LiteralPath $settings){return (Get-FileHash -LiteralPath $settings).Hash}
    return 'absent'
}
$before=Get-HuahuoPreferenceHash
if(-not ('HuahuoNativeWindow' -as [type])){
    Add-Type -TypeDefinition @'
using System;
using System.Text;
using System.Runtime.InteropServices;
public static class HuahuoNativeWindow {
    delegate bool Each(IntPtr window, IntPtr data);
    [DllImport("user32.dll")] static extern bool EnumWindows(Each callback, IntPtr data);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr hwnd,out uint pid);
    [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern int GetClassName(IntPtr hwnd, StringBuilder name, int length);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr hwnd);
    [DllImport("user32.dll")] static extern bool PostMessage(IntPtr hwnd,uint msg,IntPtr wp,IntPtr lp);
    public static bool CloseHidden(uint target){
       bool found=false;
       EnumWindows((w,d)=>{
          uint pid;
          GetWindowThreadProcessId(w,out pid);
          if(pid!=target || IsWindowVisible(w))return true;
          var type=new StringBuilder(128);
          GetClassName(w,type,type.Capacity);
          if(type.ToString()!="HuahuoPeopleDesktop2")return true;
          found=PostMessage(w,16,IntPtr.Zero,IntPtr.Zero);return false;
       },IntPtr.Zero);
       return found;
    }
}
'@
}
$launched=Get-Date
$gameProcess=Start-Process -WindowStyle Hidden -PassThru -FilePath $exe
$targetProcessId=$gameProcess.Id
$log=Join-Path ([IO.Path]::GetTempPath()) "Huahuo-hidden-$targetProcessId\Huahuo3D\运行记录.log"
$presented=$false
try{
    for($attempt=0;$attempt -lt 200 -and -not $gameProcess.HasExited;$attempt++){
        if((Test-Path -LiteralPath $log) -and (Get-Item -LiteralPath $log).LastWriteTime -ge $launched.AddMilliseconds(-500)){
            $lines=Get-Content -LiteralPath $log -Encoding UTF8 -Tail 6
            if($lines -match "进程 $targetProcessId  首帧已呈现"){
                $presented=$true
                break
            }
        }
        Start-Sleep -Milliseconds 100
    }
}finally{
    if(-not $gameProcess.HasExited -and $gameProcess.Path -eq $exe){
        if(-not [HuahuoNativeWindow]::CloseHidden($targetProcessId)){throw "无法确认本次隐藏游戏窗口 $targetProcessId"}
    }
}
if(-not $gameProcess.WaitForExit(15000)){throw "窗口未正常关闭 $targetProcessId"}
if(-not $presented -or $gameProcess.ExitCode -ne 0){throw "启动验证未通过，详见 $log"}
if((Get-HuahuoPreferenceHash) -ne $before){throw '用户偏好发生变化，须复核'}
$lines=Get-Content -LiteralPath $log -Encoding UTF8 -Tail 6
if($lines[-1] -notmatch '退出完成'){throw '未收到退出完成记录'}
$lines
"PASS no arguments, hidden first frame, clean shutdown, user preferences unchanged"
