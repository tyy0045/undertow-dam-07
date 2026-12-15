@echo off
setlocal
pushd "%~dp0"
if exist "Intermediate\LocalSDK\HostWin64" set "UE_SDKS_ROOT=%CD%\Intermediate\LocalSDK"
if not defined UE59 set "UE59=C:\Program Files\Epic Games\UE_5.9"
call "%UE59%\Engine\Build\BatchFiles\Build.bat" tenetEditor Win64 Development -Project="%CD%\tenet.uproject" -WaitMutex -NoHotReloadFromIDE -NoUBA -MaxParallelActions=8
set "result=%errorlevel%"
popd
exit /b %result%
