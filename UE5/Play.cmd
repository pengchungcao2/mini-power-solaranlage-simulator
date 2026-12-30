@echo off
setlocal
cd /d "%~dp0"
set "ROOT=%~1"
if not defined ROOT set "ROOT=%UE_ROOT%"
if not defined ROOT if exist "%USERPROFILE%\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" set "ROOT=%USERPROFILE%\Epic Games\UE_5.9"
if not defined ROOT set "ROOT=%ProgramFiles%\Epic Games\UE_5.9"
set "PROJECT=%~dp0Solarwerk.uproject"
set "BUILD=%ROOT%\Engine\Build\BatchFiles\Build.bat"
set "EDITOR=%ROOT%\Engine\Binaries\Win64\UnrealEditor.exe"
if not exist "%BUILD%" goto missing
if not exist "%EDITOR%" goto missing
call "%BUILD%" SolarwerkEditor Win64 Development -Project="%PROJECT%" -WaitMutex -MaxParallelActions=2 -NoHotReloadFromIDE
if errorlevel 1 goto failed
for %%m in (Surface Grass Paving Plaster Timber Gravel Horizon Brick Bark Clay Foliage Meadow Pane Mineral Stucco Work_plain Work_cloth Work_rubber Work_skin Work_metal Work_glass Work_lens Work_bark Work_foliage Work_field Work_sprig) do if not exist "%~dp0Content\Solarwerk\Surfaces\M_%%m.uasset" goto prepare
for %%m in (Trident Trident_N Trident_ARM) do if not exist "%~dp0Content\Solarwerk\Surfaces\T_%%m.uasset" goto prepare
goto dashboard
:prepare
if not exist "%~dp0SourceArt\sky.hdr" goto launch
if not exist "%ROOT%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" goto launch
echo Lokale Materialien werden vorbereitet.
"%ROOT%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "%PROJECT%" -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -run=pythonscript -script="%~dp0Tools\PrepareSurfaces.py" -SolarDeferShaders -SolarRefreshBark -nullrhi -NoShaderCompile -unattended -nosound -nosplash -stdout
if errorlevel 1 echo Einige Materialien fehlen. Ersatzmaterialien bleiben aktiv.
:dashboard
for %%m in (Day Night) do if not exist "%~dp0Content\Solarwerk\Surfaces\T_Flow%%m.uasset" goto flow
goto portrait
:flow
if not exist "%~dp0SourceArt\Dashboard\FlowDay.png" goto portrait
"%ROOT%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "%PROJECT%" -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -run=pythonscript -script="%~dp0Tools\MakeDashboard.py" -SolarDeferShaders -nullrhi -NoShaderCompile -unattended -nosound -nosplash -stdout
if errorlevel 1 echo Hintergrund der Energieansicht nicht geladen.
:portrait
for %%m in (dermis strands enamel lacrimal cornea) do if not exist "%~dp0Content\Solarwerk\Surfaces\M_Work_%%m.uasset" goto complexion
for %%m in (Iris Motion Pores Surface) do if not exist "%~dp0Content\Solarwerk\Surfaces\T_Operator%%m.uasset" goto complexion
goto models
:complexion
if not exist "%~dp0SourceArt\Portrait\OperatorMotion.json" goto models
if not exist "%ROOT%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" goto launch
"%ROOT%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "%PROJECT%" -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -run=pythonscript -script="%~dp0Tools\MakeComplexion.py" -SolarDeferShaders -nullrhi -NoShaderCompile -unattended -nosound -nosplash -stdout
if errorlevel 1 echo Gesichtsmaterialien nicht verfuegbar. Ersatzmodelle bleiben aktiv.
:models
for %%m in (Cube Cylinder Sphere) do if not exist "%~dp0Content\Solarwerk\Models\SM_Scene_%%m.uasset" goto import
for /L %%m in (10,1,28) do if not exist "%~dp0Content\Solarwerk\Models\SM_Work_0%%m.uasset" goto import
for /L %%m in (40,1,56) do if not exist "%~dp0Content\Solarwerk\Models\SM_Work_0%%m.uasset" goto import
for /L %%m in (60,1,99) do if not exist "%~dp0Content\Solarwerk\Models\SM_Work_0%%m.uasset" goto import
for /L %%m in (100,1,104) do if not exist "%~dp0Content\Solarwerk\Models\SM_Work_%%m.uasset" goto import
for /L %%m in (106,1,125) do if not exist "%~dp0Content\Solarwerk\Models\SM_Work_%%m.uasset" goto import
for /L %%m in (30,1,39) do if not exist "%~dp0Content\Solarwerk\Models\SM_Work_0%%m.uasset" goto import
for %%m in (058 059) do if not exist "%~dp0Content\Solarwerk\Models\SM_Work_%%m.uasset" goto import
goto launch
:import
if not exist "%~dp0SourceArt\Models\head.json" goto launch
if not exist "%ROOT%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" goto launch
echo Lokale Figuren, Werkzeuge und Landschaften werden importiert.
"%ROOT%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "%PROJECT%" -run=SolarModels -nullrhi -unattended -nosound -nosplash -stdout
if errorlevel 1 echo Einige Modelle fehlen. Ersatzmodelle bleiben aktiv.
:launch
if /i "%~2"=="--capture" goto capture
"%EDITOR%" "%PROJECT%" -game -windowed -ResX=1440 -ResY=810
exit /b %errorlevel%
:capture
set "VIEW=%~3"
if not defined VIEW set "VIEW=all"
"%EDITOR%" "%PROJECT%" -game -windowed -ResX=1920 -ResY=1080 -nosplash -nosound -unattended "-SolarCapture=%VIEW%" -stdout
exit /b %errorlevel%
:missing
echo Unreal Engine 5.9 fehlt im angegebenen Verzeichnis.
echo Gesucht wurde "%EDITOR%"
echo Beispiel   Play.cmd "D:\Epic Games\UE_5.9"
if /i not "%~2"=="--no-pause" if /i not "%~2"=="--capture" pause
exit /b 2
:failed
echo SolarwerkEditor konnte nicht erstellt werden.
if /i not "%~2"=="--no-pause" if /i not "%~2"=="--capture" pause
exit /b 1
