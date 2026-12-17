param([string]$Editor = 'C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe',[switch]$CopiaQA)
$Raiz=Split-Path $PSScriptRoot -Parent
if ($CopiaQA) { $Raiz=Join-Path $Raiz 'Saved\IsamuQA' }
$Proyecto=Join-Path $Raiz 'JeanErick.uproject'
if (!(Test-Path $Proyecto)) { throw "No se encontró $Proyecto" }
Start-Process -FilePath $Editor -ArgumentList "`"$Proyecto`" -game -Isamu -SinMenu -windowed -ResX=1280 -ResY=720 -nosplash -ExecCmds=`"BugItGo -1160 11760 4100 0 0 0`""
