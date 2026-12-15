@echo off
setlocal
pushd "%~dp0"
if exist "Intermediate\LocalSDK\HostWin64" set "UE_SDKS_ROOT=%CD%\Intermediate\LocalSDK"
if not defined UE59 set "UE59=C:\Program Files\Epic Games\UE_5.9"
set "cook=-cook"
set "flavour=Development"
set "output=%CD%\Dist"
if /I "%~1"=="code" set "cook=-skipcook"
if /I "%~1"=="shipping" (
    set "flavour=Shipping"
    set "output=%CD%\Dist\Release"
)
call "%UE59%\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="%CD%\tenet.uproject" -platform=Win64 -clientconfig=%flavour% -nop4 -unattended -utf8output -build %cook% -map=/Engine/Maps/Entry -stage -pak -iostore -compressed -nodebuginfo -stagingdirectory="%output%" -nocompileeditor -ubtargs="-NoUBA -MaxParallelActions=6"
set "result=%errorlevel%"
popd
exit /b %result%
