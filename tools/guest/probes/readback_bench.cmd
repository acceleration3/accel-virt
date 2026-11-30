@echo off
rem Read-back bench: pairs of WGC monitor captures of a D3D11 window, one reading back and checking every captured
rem frame and one reading back none, each with its presents and captures per second. Summarise the file on the host
rem with tools/readback_bench.py.
rem   readback_bench.cmd LABEL PAIRS [SECONDS]
setlocal
if "%~2"=="" (echo usage: readback_bench.cmd LABEL PAIRS [SECONDS] & exit /b 2)
set SECONDS=%~3
if "%SECONDS%"=="" set SECONDS=5
set PROBE=%~dp0wgc_probe.exe
set OUT=%~dp0readback-bench-%~1.txt
del "%OUT%" 2>nul
for /l %%r in (1,1,%~2) do call :pair %%r
>>"%OUT%" echo ==== end
echo %OUT%
exit /b 0
:pair
>>"%OUT%" echo ==== every %1
"%PROBE%" monitor-d3d --seconds %SECONDS% --per-second --check-frames all | findstr /b /c:"second" /c:"pixels" >>"%OUT%"
>>"%OUT%" echo ==== none %1
"%PROBE%" monitor-d3d --seconds %SECONDS% --per-second --check-frames 0 | findstr /b /c:"second" /c:"pixels" >>"%OUT%"
exit /b 0
