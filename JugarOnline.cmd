@echo off
setlocal
cd /d "%~dp0"
if not defined UE59 set "UE59=%USERPROFILE%\Epic Games\UE_5.9"
if not exist "%UE59%\Engine\Binaries\Win64\UnrealEditor.exe" if exist "%ProgramFiles%\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" set "UE59=%ProgramFiles%\Epic Games\UE_5.9"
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
echo Verificando JeanErickEditor en Unreal 5.9...
call "%UE59%\Engine\Build\BatchFiles\Build.bat" JeanErickEditor Win64 Development "-Project=%CD%\JeanErick.uproject" -WaitMutex -NoHotReloadFromIDE
if errorlevel 1 (
  echo No se pudo compilar. Cierra el juego y el editor y revisa el registro anterior.
  pause
  exit /b 1
)
cd /d "%~dp0"
node "Tools\RedVeta.mjs"
if errorlevel 1 pause
