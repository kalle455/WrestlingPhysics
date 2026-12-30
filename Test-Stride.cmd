@echo off
setlocal EnableExtensions DisableDelayedExpansion
title WrestlingPhysics - Gehtest 18
pushd "%~dp0" || exit /b 1
set "PROJECT=%CD%\WrestlingPhysics.uproject"
if not exist "%PROJECT%" goto :missingProject
if not exist "Source\WrestlingPhysicsEditor.Target.cs" goto :missingProject
set "UE=%~1"
if defined UE goto :check
set "UE=%ProgramFiles%\Epic Games\UE_5.5"
if exist "%UE%\Engine\Binaries\Win64\UnrealEditor.exe" goto :check
for /f "tokens=2,*" %%A in ('reg query "HKLM\SOFTWARE\EpicGames\Unreal Engine\5.5" /v InstalledDirectory 2^>nul') do if "%%A"=="REG_SZ" set "UE=%%B"
:check
set "EDITOR=%UE%\Engine\Binaries\Win64\UnrealEditor.exe"
set "BUILD=%UE%\Engine\Build\BatchFiles\Build.bat"
if not exist "%EDITOR%" goto :missingEngine
if not exist "%BUILD%" goto :missingEngine
if not exist "Saved\Logs" mkdir "Saved\Logs"
if not exist "Saved\Logs" goto :missingProject
set "BUILDLOG=%CD%\Saved\Logs\StrideBuild-%RANDOM%-%RANDOM%.txt"
echo [1/2] Kompiliere WrestlingPhysicsEditor fuer Windows. Das kann einige Minuten dauern.
echo Protokoll "%BUILDLOG%"
call "%BUILD%" WrestlingPhysicsEditor Win64 Development -Project="%PROJECT%" -WaitMutex >"%BUILDLOG%" 2>&1
if errorlevel 1 goto :buildError
echo [2/2] Starte experimentelle Einzelbahn. W geht vorwaerts. Loslassen bremst.
echo R schaltet Ragdoll um. Ruecktaste setzt zurueck. Alt+F4 beendet den Test.
"%EDITOR%" "%PROJECT%" /Engine/Maps/Entry?game=/Script/WrestlingPhysics.WPSandboxGameMode -game -WPStride -log -windowed -ResX=1280 -ResY=720
if errorlevel 1 goto :launchError
popd
exit /b 0

:missingProject
echo Bitte das gesamte ZIP in einen beschreibbaren Ordner entpacken und dort erneut starten.
goto :failed
:missingEngine
echo Unreal Engine 5.5 fehlt am erwarteten Ort. Ziehe den Ordner UE_5.5 auf Test-Stride.cmd.
goto :failed
:buildError
type "%BUILDLOG%"
echo Build fehlgeschlagen. Pruefe Visual Studio 2022, Spieleentwicklung mit C++ und Windows SDK.
echo Protokoll "%BUILDLOG%"
goto :failed
:launchError
echo Start fehlgeschlagen. Pruefe Saved\Logs\WrestlingPhysics.log und die Testanleitung in Docs.
:failed
pause
popd
exit /b 1
