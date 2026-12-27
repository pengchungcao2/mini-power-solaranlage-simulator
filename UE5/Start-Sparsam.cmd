@echo off
setlocal EnableExtensions DisableDelayedExpansion
pushd "%~dp0" || exit /b 1
set "web=Mini-Power-Solaranlage-Simulator-2027-Web.html"
set "bin=Solarwerk\Binaries\Win64"
set "pak=Solarwerk\Content\Paks"
set "window=-ResX=1280 -ResY=720"
set "gpu="
set "check="
set "webOnly="
set "errorlevel="
:options
if "%~1"=="" goto preflight
if /I "%~1"=="--help" goto help
if /I "%~1"=="--check" (set "check=1") else if /I "%~1"=="--web" (set "webOnly=1") else if /I "%~1"=="--small" (
  set "window=-ResX=960 -ResY=540 -WinX=16 -WinY=16"
) else if /I "%~1"=="--gpu0" (
  if defined gpu goto invalid
  set "gpu=-graphicsadapter=0"
) else if /I "%~1"=="--gpu1" (
  if defined gpu goto invalid
  set "gpu=-graphicsadapter=1"
) else goto invalid
shift
goto options

:preflight
if defined webOnly goto web
for %%F in ("Solarwerk.exe" "%bin%\Solarwerk.exe" "%bin%\tbbmalloc.dll" "%pak%\global.ucas" "%pak%\global.utoc" "%pak%\Solarwerk-Windows.utoc" "%pak%\Solarwerk-Windows.ucas" "%pak%\Solarwerk-Windows.pak") do (
  call :usable ".\%%~F"
  if errorlevel 1 (
    echo Datei fehlt oder ist leer: %%~F
    echo Bitte die gesamte ZIP-Datei in einen eigenen Ordner entpacken.
    if defined check goto cancel
    goto fallback
  )
)
set "win64=%SystemRoot%\System32"
if exist "%SystemRoot%\Sysnative\cmd.exe" set "win64=%SystemRoot%\Sysnative"
for %%D in (MSVCP140.dll VCRUNTIME140.dll VCRUNTIME140_1.dll) do (
  if exist ".\%bin%\%%D" (
    call :usable ".\%bin%\%%D"
  ) else (
    call :usable "%win64%\%%D"
  )
  if errorlevel 1 (
    echo %%D fehlt oder ist leer. Bitte die Installation pruefen.
    echo Microsoft Visual C++ v14 Redistributable fuer x64:
    echo https://learn.microsoft.com/de-de/cpp/windows/latest-supported-vc-redist
    if defined check goto cancel
    echo Die Webversion braucht keine Installation.
    echo.
    "%SystemRoot%\System32\choice.exe" /C SWA /M "Spiel trotzdem starten [S], Webversion [W] oder abbrechen [A]?"
    if errorlevel 3 goto cancel
    if errorlevel 2 goto web
    if errorlevel 1 goto game
    goto cancel
  )
)
:game
if defined check (
  echo Startdateien und Laufzeitbibliotheken vorhanden.
  echo Sparmodus: %window% %gpu%
  goto done
)
rem Wait for the bootstrapper, including native failures after process creation.
".\Solarwerk.exe" -SolarEco -norhithread -windowed %window% %gpu%
if "%errorlevel%"=="0" goto done
echo Solarwerk wurde mit Fehler %errorlevel% beendet. Siehe SPIELSTART.txt.
echo Kleines Fenster: Start-Sparsam.cmd --small
echo Zweite Grafikkarte, falls vorhanden: Start-Sparsam.cmd --gpu1
:fallback
call :usable ".\%web%"
if errorlevel 1 goto missingWeb
echo Bei Grafikproblemen im Web-Menue unter Grafik den 2D-Plan waehlen.
echo Windows- und Webspielstaende sind getrennt.
"%SystemRoot%\System32\choice.exe" /C JN /M "Lokale Webversion oeffnen?"
if errorlevel 2 goto cancel
if not errorlevel 1 goto cancel
:web
call :usable ".\%web%"
if errorlevel 1 goto missingWeb
if defined check (
  echo Lokale Webversion vorhanden.
  goto done
)
start "" ".\%web%"
if errorlevel 1 goto cancel
goto done

:missingWeb
echo Die Webversion fehlt oder ist leer. Bitte die ZIP-Datei vollstaendig entpacken.
if not defined check pause
goto cancel
:usable
if not exist "%~1" exit /b 1
if exist "%~1\" exit /b 1
if "%~z1"=="" exit /b 1
if "%~z1"=="0" exit /b 1
exit /b 0
:invalid
echo Unbekannte oder widerspruechliche Option. Start-Sparsam.cmd --help
goto cancel
:help
echo Start-Sparsam.cmd [--small] [--gpu0 oder --gpu1] [--check]
echo   Ohne Optionen: Sparmodus im Fenster mit 1280 x 720.
echo   --small   Kleines Fenster mit 960 x 540 oben links.
echo   --gpu0    Erste Grafikkarte laut DirectX, nur fuer diesen Start.
echo   --gpu1    Zweite Grafikkarte, falls vorhanden. Ohne Angabe: automatisch.
echo   --web     Lokale Webversion. Im Menue Grafik den 2D-Plan waehlen.
echo   --check   Nur auf fehlende und leere Startdateien pruefen. Kein Start.
:done
popd
exit /b 0
:cancel
popd
exit /b 1
