param([string]$Game = '.work/native/obj/Huahuo.exe')
$ErrorActionPreference = 'Stop'
$exe = (Resolve-Path -LiteralPath $Game).Path
$out = '.work/native/warp-' + [Guid]::NewGuid().ToString('N')
$test = Start-Process -WindowStyle Hidden -PassThru -FilePath $exe -ArgumentList '--warp-probe', $out
if (-not $test.WaitForExit(120000)) { throw "WARP test exceeded 120 seconds, PID $($test.Id)" }
if ($test.ExitCode -ne 0) { throw "WARP exit $($test.ExitCode) in $out" }
$report = Get-Content -LiteralPath "$out/result.txt" -Encoding UTF8
$report
if ($report[0] -notmatch 'WARP' -or $report[-1] -notmatch '^CHECKS 2\s+PASSED 2\s+FAILED 0\s+') {
    throw "Unexpected WARP result, see $out"
}
