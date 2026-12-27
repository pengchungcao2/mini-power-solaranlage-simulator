@echo off
setlocal EnableExtensions DisableDelayedExpansion
pushd "%~dp0" || exit /b 1
set "web=Mini-Power-Solaranlage-Simulator-2027-Web.html"
set "bin=Solarwerk\Binaries\Win64"
set "pak=Solarwerk\Content\Paks"
for %%F in ("Solarwerk.exe" "%bin%\Solarwerk.exe" "%bin%\tbbmalloc.dll" "%pak%\global.ucas" "%pak%\global.utoc" "%pak%\Solarwerk-Windows.utoc" "%pak%\Solarwerk-Windows.ucas" "%pak%\Solarwerk-Windows.pak") do (
  if not exist ".\%%~F" (
    echo Datei fehlt: %%~F
    echo Bitte die gesamte ZIP-Datei in einen eigenen Ordner entpacken.
    if /I "%~1"=="--check" goto cancel
    goto fallback
  )
)
set "win64=%SystemRoot%\System32"
if exist "%SystemRoot%\Sysnative\cmd.exe" set "win64=%SystemRoot%\Sysnative"
for %%D in (MSVCP140.dll VCRUNTIME140.dll VCRUNTIME140_1.dll) do (
  if not exist ".\%bin%\%%D" if not exist "%win64%\%%D" (
    echo %%D wurde im Spielordner und in Windows nicht gefunden.
    echo Microsoft Visual C++ v14 Redistributable fuer x64:
    echo https://learn.microsoft.com/de-de/cpp/windows/latest-supported-vc-redist
    if /I "%~1"=="--check" goto cancel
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
if /I "%~1"=="--check" (
  echo Startdateien und Laufzeitbibliotheken vorhanden.
  goto done
)
start "" ".\Solarwerk.exe" -SolarEco -norhithread -windowed -ResX=1280 -ResY=720
if not errorlevel 1 goto done
echo Der Spielstart ist fehlgeschlagen. Weitere Hinweise in SPIELSTART.txt.
:fallback
if not exist ".\%web%" (
  pause
  goto cancel
)
"%SystemRoot%\System32\choice.exe" /C JN /M "Lokale Webversion oeffnen?"
if errorlevel 2 goto cancel
if not errorlevel 1 goto cancel
:web
if not exist ".\%web%" (
  echo Die Webversion fehlt. Bitte zuerst die ZIP-Datei vollstaendig entpacken.
  pause
  goto cancel
)
start "" ".\%web%"
if errorlevel 1 goto cancel
:done
popd
exit /b 0
:cancel
popd
exit /b 1
