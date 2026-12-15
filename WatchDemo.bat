@echo off
setlocal
pushd "%~dp0"
start "" "%CD%\Dist\Windows\tenet.exe" -windowed -ResX=1440 -ResY=810 -UndertowTest "-UserDir=%CD%\Saved\Demo"
popd
