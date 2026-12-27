@echo off
setlocal
pushd "%~dp0" || exit /b 1
if not exist ".\Solarwerk.exe" (
  echo Bitte das vollstaendige Spiel entpacken und im Windows-Ordner starten.
  pause
  exit /b 1
)
start "" ".\Solarwerk.exe" -SolarEco -norhithread -windowed -ResX=1280 -ResY=720
popd
endlocal
