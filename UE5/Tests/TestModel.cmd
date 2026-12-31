@echo off
setlocal
cd /d "%~dp0"
set "TEMP=%~dp0"
set "TMP=%~dp0"
set "VCTOOLS=%~1"
if "%VCTOOLS%"=="" set "VCTOOLS=14.44"
set "VARS=%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if exist "%VARS%" call "%VARS%" -vcvars_ver=%VCTOOLS%
where cl >nul 2>nul || exit /b 2
cl /nologo /EHsc /std:c++20 /utf-8 /permissive- /W4 /WX /O2 ModelTests.cpp /Fe:SolarModelTests.exe
if not %errorlevel%==0 exit /b 1
SolarModelTests.exe
if not %errorlevel%==0 exit /b 1
cl /nologo /EHsc /std:c++20 /utf-8 /permissive- /W4 /WX /O2 WorkshopTests.cpp /Fe:SolarWorkshopTests.exe
if not %errorlevel%==0 exit /b 1
SolarWorkshopTests.exe
if not %errorlevel%==0 exit /b 1
cl /nologo /EHsc /std:c++20 /utf-8 /permissive- /W4 /WX /O2 OrderTests.cpp /Fe:SolarOrderTests.exe
if not %errorlevel%==0 exit /b 1
SolarOrderTests.exe
if not %errorlevel%==0 exit /b 1
cl /nologo /EHsc /std:c++20 /utf-8 /permissive- /W4 /WX /O2 LabPassTests.cpp /Fe:SolarLabPassTests.exe
if not %errorlevel%==0 exit /b 1
SolarLabPassTests.exe
if not %errorlevel%==0 exit /b 1
cl /nologo /EHsc /std:c++20 /utf-8 /permissive- /W4 /WX /O2 LifeTests.cpp /Fe:SolarLifeTests.exe
if not %errorlevel%==0 exit /b 1
SolarLifeTests.exe
if not %errorlevel%==0 exit /b 1
cl /nologo /EHsc /std:c++20 /utf-8 /permissive- /W4 /WX /O2 EVTests.cpp /Fe:SolarEVTests.exe
if not %errorlevel%==0 exit /b 1
SolarEVTests.exe
if not %errorlevel%==0 exit /b 1
cl /nologo /EHsc /std:c++20 /utf-8 /permissive- /W4 /WX /O2 UpgradeTests.cpp /Fe:SolarUpgradeTests.exe
if not %errorlevel%==0 exit /b 1
SolarUpgradeTests.exe
if not %errorlevel%==0 exit /b 1
cl /nologo /EHsc /std:c++20 /utf-8 /permissive- /W4 /WX /O2 AuxiliaryOrderTests.cpp ..\Source\Solarwerk\SolarArchive.cpp /Fe:SolarAuxiliaryOrderTests.exe
if errorlevel 1 exit /b 1
SolarAuxiliaryOrderTests.exe
if errorlevel 1 exit /b 1
cl /nologo /EHsc /std:c++20 /utf-8 /permissive- /W4 /WX /O2 ArchiveTests.cpp ..\Source\Solarwerk\SolarArchive.cpp /Fe:SolarArchiveTests.exe
if not %errorlevel%==0 exit /b 1
SolarArchiveTests.exe
if not %errorlevel%==0 exit /b 1
cl /nologo /EHsc /std:c++20 /utf-8 /permissive- /W4 /WX /O2 StorageSwapTests.cpp SolarArchive.obj /Fe:SolarStorageSwapTests.exe
if not %errorlevel%==0 exit /b 1
SolarStorageSwapTests.exe
if not %errorlevel%==0 exit /b 1
cl /nologo /EHsc /std:c++20 /utf-8 /permissive- /W4 /WX /O2 GaragePanelTests.cpp /Fe:SolarGaragePanelTests.exe
if not %errorlevel%==0 exit /b 1
SolarGaragePanelTests.exe
if not %errorlevel%==0 exit /b 1
cl /nologo /EHsc /std:c++20 /utf-8 /permissive- /W4 /WX /O2 UpgradePanelTests.cpp /Fe:SolarUpgradePanelTests.exe
if not %errorlevel%==0 exit /b 1
SolarUpgradePanelTests.exe
if not %errorlevel%==0 exit /b 1
for %%S in (ComparisonListTests AuxiliaryEnergyTests MaxDockEnergyTests UsageTests UsageCsvTests WidthTests RecommendationTests CadenceTests JacketTests HouseDimensionsTests HouseEditorTests HouseLifeTests DesignTests PlanningTests SkipInstallTests GridChargingTests TrackerStudyTests RoomScaleTests PhoneTests PhonePanelTests StringCheckTests ACLeadTests PVPlanTests PVYearTests StorageCycleTests NightDrawTests LunarTests LabDaylightTests LibrarySpecsTests HardwareFinishTests CladdingFinishTests StorageYear) do (
    cl /nologo /EHsc /std:c++20 /utf-8 /permissive- /W4 /WX /O2 %%S.cpp /Fe:Solar%%S.exe
    if errorlevel 1 exit /b 1
    Solar%%S.exe
    if errorlevel 1 exit /b 1
)
cl /nologo /EHsc /std:c++20 /utf-8 /permissive- /W4 /WX /O2 RoomTests.cpp /Fe:SolarRoomTests.exe
if not %errorlevel%==0 exit /b 1
SolarRoomTests.exe
if not %errorlevel%==0 exit /b 1
cl /nologo /EHsc /std:c++20 /utf-8 /permissive- /W4 /WX /O2 MotionTests.cpp /Fe:SolarMotionTests.exe
if not %errorlevel%==0 exit /b 1
SolarMotionTests.exe
exit /b %errorlevel%
