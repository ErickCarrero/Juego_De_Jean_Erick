@echo off
setlocal
cd /d "%~dp0"
if not defined UE59 set "UE59=%USERPROFILE%\Epic Games\UE_5.9"
where node >nul 2>&1
if errorlevel 1 (
  echo Necesitas Node.js 22 o superior.
  pause
  exit /b 1
)
if not exist "%UE59%\Engine\Binaries\Win64\UnrealEditor.exe" (
  echo Define la variable UE59 con la carpeta de Unreal 5.9.
  pause
  exit /b 1
)
if not exist "Binaries\Win64\UnrealEditor-JeanErick.dll" (
  echo Compila JeanErickEditor Win64 Development antes de iniciar.
  pause
  exit /b 1
)
node "Tools\Enlace\Anfitrion.mjs"
if errorlevel 1 pause
