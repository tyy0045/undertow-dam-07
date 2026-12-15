@echo off
setlocal
pushd "%~dp0"
if exist "Dist\Release\Windows\tenet.exe" (
    start "" "%CD%\Dist\Release\Windows\tenet.exe" -windowed -ResX=1440 -ResY=810
    popd
    exit /b
)
if exist "Dist\Windows\tenet.exe" (
    start "" "%CD%\Dist\Windows\tenet.exe" -windowed -ResX=1440 -ResY=810
) else (
    if not defined UE59 set "UE59=C:\Program Files\Epic Games\UE_5.9"
    if not exist "Binaries\Win64\UnrealEditor-tenet.dll" call BuildGame.bat
    call :editor
)
popd
exit /b
:editor
start "" "%UE59%\Engine\Binaries\Win64\UnrealEditor.exe" "%CD%\tenet.uproject" -game -windowed -ResX=1440 -ResY=810 -nosplash
exit /b
