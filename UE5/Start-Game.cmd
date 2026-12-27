@echo off
setlocal
cd /d "%~dp0"
set "ROOT=%UE_ROOT%"
if not defined ROOT set "ROOT=%USERPROFILE%\Epic Games\UE_5.9"
if not exist "%ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" set "ROOT=%ProgramFiles%\Epic Games\UE_5.9"
if not exist "%ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" goto rebuild
if not exist "%~dp0Binaries\Win64\UnrealEditor-Solarwerk.dll" goto rebuild
if not exist "%~dp0Content\Solarwerk\Surfaces\M_Surface.uasset" goto rebuild
if not exist "%~dp0Content\Solarwerk\Surfaces\M_Work_field.uasset" goto rebuild
if not exist "%~dp0Content\Solarwerk\Models\SM_Work_098.uasset" goto rebuild
if not exist "%~dp0Content\Solarwerk\Models\SM_Work_104.uasset" goto rebuild
if not exist "%~dp0Content\Solarwerk\Models\SM_Scene_Cube.uasset" goto rebuild
if not exist "%~dp0Content\Solarwerk\Surfaces\M_Work_dermis.uasset" goto rebuild
if not exist "%~dp0Content\Solarwerk\Surfaces\T_OperatorMotion.uasset" goto rebuild
for %%m in (Day Night) do if not exist "%~dp0Content\Solarwerk\Surfaces\T_Flow%%m.uasset" goto rebuild
"%ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0Solarwerk.uproject" -game -windowed -ResX=1440 -ResY=810 -nosplash -NoLiveCoding -d3d12
exit /b %errorlevel%
:rebuild
call "%~dp0Play.cmd" "%ROOT%"
exit /b %errorlevel%
