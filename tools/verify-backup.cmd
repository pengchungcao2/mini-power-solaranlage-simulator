@echo off
setlocal
chcp 65001 >nul
pushd "%~dp0.." || exit /b 1
set "GAMEVERSION="
set /p GAMEVERSION=<VERSION
if not defined GAMEVERSION goto failed
set "FOLDER=%USERPROFILE%\SolarwerkRuntime\Kraftwerk\Dreifach\Backups\%GAMEVERSION%"
if not "%~1"=="" set "FOLDER=%~1"
node tools\sync-release.mjs "%FOLDER%" --verify
if errorlevel 1 goto failed
echo.
echo [OK] Mini Power %GAMEVERSION% 备份与 GitHub 核对通过。
popd
if /I not "%~2"=="--quiet" pause
exit /b 0
:failed
echo.
echo [!] 核对未通过。没有执行上传，游戏和存档不受影响。
popd
if /I not "%~2"=="--quiet" pause
exit /b 1
