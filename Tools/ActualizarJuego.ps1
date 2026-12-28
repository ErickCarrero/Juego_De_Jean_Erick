# Mantiene al día la versión de doble clic ("Suspicious Goods (Play)").
# Lo lanza cada 15 minutos la tarea de Windows "Suspicious Goods - Actualizar". También se puede correr a mano:
#   powershell -NoProfile -ExecutionPolicy Bypass -File ActualizarJuego.ps1 [-Comprobar] [-Ya]
#     -Comprobar  solo dice qué haría      -Ya  no espera los 10 minutos de calma
#   -Preparar   crea la copia de compilación (una vez)     -Instalar  registra la tarea     -Quitar  la borra
# Pausar: crear PAUSA.txt en la carpeta del actualizador. Registro: actualizador.log. Mientras trabaja existe OCUPADO.txt.
# Nunca toca el juego si está abierto, y solo cambia la carpeta cuando la vuelta completa (-PruebaPartida) termina bien.
param([switch]$Comprobar,[switch]$Ya,[switch]$Preparar,[switch]$Instalar,[switch]$Quitar,
	[string]$Raiz="$env:USERPROFILE\SuspiciousGoodsUpdater",[string]$Destino="$env:USERPROFILE\JuegoVeta9-Prueba",
	[string]$Motor="$env:USERPROFILE\Epic Games\UE_5.9\Engine")
$ErrorActionPreference='Stop'
$Repo='https://github.com/ErickCarrero/Juego_De_Jean_Erick.git'
$Copia="$Raiz\juego"; $Nueva="$Raiz\nueva"; $Lista="$Raiz\LISTA.txt"; $Ocupado="$Raiz\OCUPADO.txt"; $Estado="$Raiz\estado.json"
$Tarea='Suspicious Goods - Actualizar'
$Utf8=New-Object Text.UTF8Encoding($false)
New-Item -ItemType Directory -Force $Raiz | Out-Null

function Anotar($t){ $l="$(Get-Date -f 'yyyy-MM-dd HH:mm:ss')  $t"; Write-Host $l; [IO.File]::AppendAllText("$Raiz\actualizador.log","$l`r`n",$Utf8) }
# Corre un programa sin ventana, guarda su salida y devuelve el código. Con tope de minutos.
function Correr($Exe,$Argumentos,$Log,$Minutos=60,$Dir=$Raiz)
{
	$p=Start-Process -FilePath $Exe -ArgumentList $Argumentos -WorkingDirectory $Dir -WindowStyle Hidden -PassThru -RedirectStandardOutput $Log -RedirectStandardError "$Log.err"
	$null=$p.Handle
	if(!$p.WaitForExit($Minutos*60000)){ & taskkill.exe /PID $p.Id /T /F | Out-Null; return -1 }
	$p.WaitForExit()
	return $p.ExitCode
}
function Git($Argumentos,$Dir=$Copia)
{
	$log="$Raiz\git.log"
	$r=Correr 'git.exe' $Argumentos $log 30 $Dir
	if($r -ne 0){ throw "git $Argumentos ($r): $((Get-Content "$log.err" -Tail 2) -join ' ')" }
	return (([IO.File]::ReadAllText($log,$Utf8)).Trim())
}
function EsAncestro($a,$b){ (Correr 'git.exe' "merge-base --is-ancestor $a $b" "$Raiz\git.log" 5 $Copia) -eq 0 }
function JuegoAbierto { [bool](Get-CimInstance Win32_Process -Filter "Name like 'JeanErick%'" | Where-Object { $_.ExecutablePath -like "$Destino\*" }) }
# Otro juego o una presentación a pantalla completa.
function PantallaCompleta
{
	if(!('AvisoJE' -as [type])){ Add-Type 'using System.Runtime.InteropServices; public static class AvisoJE { [DllImport("shell32.dll")] public static extern int SHQueryUserNotificationState(out int e); }' }
	$e=0; [void][AvisoJE]::SHQueryUserNotificationState([ref]$e)
	return $e -in 2,3,4
}
# La tabla de turno de las notas compartidas. Si no se puede leer o no dice LIBRE, se espera.
function TurnoLibre
{
	try { [void](Git 'fetch -q origin claude/project-thread-dv8css'); $n=Git 'show FETCH_HEAD:NOTAS-IA.md' } catch { return $false }
	$fila=($n -split "`n" | Where-Object { $_ -match '^\|\s*\*\*(LIBRE|OCUPADO)' } | Select-Object -First 1)
	return [bool]($fila -match '\*\*LIBRE\*\*')
}
function OtroEmpaquetado { [bool](Get-CimInstance Win32_Process | Where-Object { $_.ProcessId -ne $PID -and $_.CommandLine -match 'BuildCookRun|-run=Cook' }) }
function Instalado { if(Test-Path "$Destino\PlayVersion.txt"){ ([IO.File]::ReadAllText("$Destino\PlayVersion.txt")).Trim() } else { '' } }

# Cambia la carpeta por la nueva. Guarda una sola copia anterior y deshace el cambio si algo falla.
function Cambiar($Commit)
{
	if(JuegoAbierto){ Anotar "Lista $($Commit.Substring(0,7)), pero el juego está abierto. Se cambia cuando se cierre."; return $false }
	$ant="$Destino\Anterior"; $viejo="$Destino\Anterior-borrar"
	if(Test-Path $viejo){ Remove-Item -LiteralPath $viejo -Recurse -Force }
	if(Test-Path $ant){ Rename-Item -LiteralPath $ant 'Anterior-borrar' }
	$movido=$false
	try
	{
		Rename-Item -LiteralPath "$Destino\Windows" 'Anterior'; $movido=$true
		Move-Item -LiteralPath "$Nueva\Windows" "$Destino\Windows"
		[IO.File]::WriteAllText("$Destino\PlayVersion.txt","$Commit`r`n",$Utf8)
	}
	catch
	{
		$causa=$_.Exception.Message
		if($movido)
		{
			if(Test-Path "$Destino\Windows"){ Remove-Item -LiteralPath "$Destino\Windows" -Recurse -Force }
			Rename-Item -LiteralPath $ant 'Windows'
		}
		if(Test-Path $viejo){ Rename-Item -LiteralPath $viejo 'Anterior' }
		throw "No se pudo cambiar la carpeta; queda la versión de antes. $causa"
	}
	if(Test-Path $viejo){ Remove-Item -LiteralPath $viejo -Recurse -Force }
	Remove-Item -LiteralPath $Lista -Force -ErrorAction SilentlyContinue
	Anotar "INSTALADA $($Commit.Substring(0,7))"
	return $true
}

if($Quitar){ Unregister-ScheduledTask -TaskName $Tarea -Confirm:$false; Anotar 'Tarea quitada'; return }
if($Preparar)
{
	if(!(Test-Path "$Copia\.git"))
	{
		[void](Git "clone -q --no-checkout --single-branch --branch main $Repo `"$Copia`"" $Raiz)
		# Sin las fuentes de arte: no hacen falta para empaquetar y ocupan 3 GB.
		[void](Git 'sparse-checkout set --no-cone "/*" "!/Arte/"')
		[void](Git 'config lfs.fetchexclude "Arte/**"')
		[void](Git 'checkout -q --detach origin/main')
	}
	Anotar 'Copia de compilación lista'; return
}
if($Instalar)
{
	Copy-Item -LiteralPath $PSCommandPath "$Raiz\ActualizarJuego.ps1" -Force
	# conhost --headless evita que aparezca una ventana cada 15 minutos.
	$a=New-ScheduledTaskAction -Execute "$env:SystemRoot\System32\conhost.exe" -Argument "--headless powershell.exe -NoProfile -ExecutionPolicy Bypass -File `"$Raiz\ActualizarJuego.ps1`""
	$t=New-ScheduledTaskTrigger -Once -At (Get-Date).AddMinutes(2) -RepetitionInterval (New-TimeSpan -Minutes 15)
	$s=New-ScheduledTaskSettingsSet -MultipleInstances IgnoreNew -ExecutionTimeLimit (New-TimeSpan -Hours 3) -StartWhenAvailable -AllowStartIfOnBatteries:$false
	$quien=New-ScheduledTaskPrincipal -UserId "$env:USERDOMAIN\$env:USERNAME" -LogonType Interactive -RunLevel Limited
	Register-ScheduledTask -TaskName $Tarea -Action $a -Trigger $t -Settings $s -Principal $quien -Force -Description 'Pone al día el juego de doble clic cuando main cambia. Quitar: ActualizarJuego.ps1 -Quitar' | Out-Null
	Anotar 'Tarea registrada'; return
}

if(Test-Path "$Raiz\PAUSA.txt"){ return }
$mutex=New-Object Threading.Mutex($false,'Local\SuspiciousGoodsActualizador')
try { $mio=$mutex.WaitOne(0) } catch [Threading.AbandonedMutexException] { $mio=$true }
if(!$mio){ return }
$meta=''
try
{
	if((Test-Path "$Raiz\actualizador.log") -and (Get-Item "$Raiz\actualizador.log").Length -gt 1MB){ Move-Item "$Raiz\actualizador.log" "$Raiz\actualizador-antes.log" -Force }
	# Todo lo que se lance hereda esta prioridad: el PC sigue cómodo mientras compila.
	[Diagnostics.Process]::GetCurrentProcess().PriorityClass='BelowNormal'
	Remove-Item -LiteralPath $Ocupado -Force -ErrorAction SilentlyContinue
	[void](Git 'fetch -q origin main:refs/remotes/origin/main')
	$meta=Git 'rev-parse refs/remotes/origin/main'
	$hay=Instalado
	$e=if(Test-Path $Estado){ Get-Content $Estado -Raw | ConvertFrom-Json } else { [pscustomobject]@{Visto='';Desde='';Fallos=0} }
	# La calma cuenta desde la hora del commit, no desde que se vio: así no se pierde una vuelta de 15 minutos.
	if($e.Visto -ne $meta){ $e=[pscustomobject]@{Visto=$meta;Desde=(Git "log -1 --format=%cI $meta");Fallos=0}; $e | ConvertTo-Json | Set-Content $Estado -Encoding utf8 }

	# Una versión ya probada que esperaba a que se cerrara el juego.
	if((Test-Path $Lista) -and (Test-Path "$Nueva\Windows"))
	{
		$c=([IO.File]::ReadAllText($Lista)).Trim()
		if($c -ne $hay -and (!$hay -or (EsAncestro $hay $c)))
		{
			if($Comprobar){ Anotar "Lista para cambiar: $c"; return }
			if((TurnoLibre) -and (Cambiar $c)){ $hay=$c } else { return }
		}
	}
	if($hay -eq $meta){ if($Comprobar){ Anotar "Al día en $($meta.Substring(0,7))" }; return }
	if($hay -and !(EsAncestro $hay $meta)){ Anotar "La versión instalada ($hay) no está en main. No se toca."; return }
	if($e.Fallos -ge 2){ if($Comprobar){ Anotar "$($meta.Substring(0,7)) falló dos veces. Se espera otro commit." }; return }

	# Documentos, arte editable y guiones no cambian el juego. Los números del panel F7 entran en main con cada guardado:
	# si solo hay eso, se espera una hora de calma para juntar varios.
	$calma=10
	if($hay)
	{
		$cambios=@((Git "diff --name-only $hay $meta") -split "`n" | Where-Object { $_ -and $_ -notmatch '\.md"?$|^"?(Arte|Docs|Tools)/' })
		if(!$cambios.Count){ if($Comprobar){ Anotar "$($meta.Substring(0,7)) no cambia el juego" }; return }
		if(!($cambios | Where-Object { $_ -ne 'Config/DefaultEnemigos.ini' })){ $calma=60 }
	}
	$motivo=''
	if(!$Ya -and ((Get-Date)-[datetime]$e.Desde).TotalMinutes -lt $calma){ $motivo='main acaba de cambiar' }
	elseif(JuegoAbierto){ $motivo='el juego está abierto' }
	elseif(PantallaCompleta){ $motivo='hay algo a pantalla completa' }
	elseif(OtroEmpaquetado){ $motivo='hay otro empaquetado en marcha' }
	elseif((Get-CimInstance Win32_OperatingSystem).FreePhysicalMemory -lt 5MB){ $motivo='queda poca memoria' }
	elseif((Get-PSDrive C).Free -lt 15GB){ $motivo='quedan menos de 15 GB en el disco' }
	elseif(!(TurnoLibre)){ $motivo='el turno de las notas no está libre' }
	if($motivo){ Anotar "Nueva $($meta.Substring(0,7)): espera, $motivo"; return }
	if($Comprobar){ Anotar "Actualizaría a $($meta.Substring(0,7))"; return }

	[IO.File]::WriteAllText($Ocupado,"Preparando $meta desde $(Get-Date -f 'yyyy-MM-dd HH:mm')`r`n",$Utf8)
	if(!(TurnoLibre) -or (OtroEmpaquetado)){ Anotar 'Alguien tomó el turno a la vez. Se espera.'; return }
	Anotar "Empieza $($meta.Substring(0,7))"
	[void](Git "checkout -q --detach --force $meta")
	$u="$Copia\JeanErick.uproject"
	# El editor también: es quien prepara los recursos al empaquetar.
	foreach($c in 'JeanErickEditor Win64 Development','JeanErick Win64 Shipping','JeanErick Win64 Development')
	{
		$l=$c -replace ' Win64 ','_'
		if(Correr "$Motor\Build\BatchFiles\Build.bat" "$c `"-Project=$u`" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=4" "$Raiz\compilar_$l.log" 90){ throw "Falló la compilación de $c" }
	}
	foreach($d in $Nueva,"$Raiz\prueba"){ if(Test-Path $d){ Remove-Item -LiteralPath $d -Recurse -Force } }
	Remove-Item -LiteralPath $Lista -Force -ErrorAction SilentlyContinue
	$comun="BuildCookRun `"-project=$u`" -noP4 -platform=Win64 -skipbuild -stage -pak -iostore -archive -unattended -utf8output"
	# El servidor de caché de Unreal a veces se reinicia a mitad: un segundo intento.
	foreach($v in 1,2)
	{
		$r=Correr "$Motor\Build\BatchFiles\RunUAT.bat" "$comun -clientconfig=Shipping -cook `"-archivedirectory=$Nueva`"" "$Raiz\empaquetar.log" 60
		if($r -eq 0){ break }
	}
	if($r){ throw 'Falló el empaquetado' }
	if(Correr "$Motor\Build\BatchFiles\RunUAT.bat" "$comun -clientconfig=Development -skipcook `"-archivedirectory=$Raiz\prueba`"" "$Raiz\empaquetar_dev.log" 30){ throw 'Falló el paquete de prueba' }

	$ok=$false
	foreach($v in 1,2)
	{
		$perfil="$Raiz\perfil"
		if(Test-Path $perfil){ Remove-Item -LiteralPath $perfil -Recurse -Force }
		New-Item -ItemType Directory $perfil | Out-Null
		[void](Correr "$Raiz\prueba\Windows\JeanErick\Binaries\Win64\JeanErick.exe" "JeanErick -dx11 -RenderOffscreen -nosound -unattended -windowed -ResX=1280 -ResY=720 -PruebaPartida `"-UserDir=$perfil/`" `"-abslog=$perfil\partida.log`"" "$Raiz\prueba.log" 8)
		if((Test-Path "$perfil\partida.log") -and (Select-String -LiteralPath "$perfil\partida.log" -Pattern 'PARTIDA_FIN ok=1' -Quiet)){ $ok=$true; break }
	}
	if(!$ok){ throw 'La vuelta completa no terminó bien' }
	# La versión final no trae pruebas: se comprueba que abre y sigue viva.
	$p=Start-Process "$Nueva\Windows\JeanErick\Binaries\Win64\JeanErick-Win64-Shipping.exe" "JeanErick -dx11 -RenderOffscreen -nosound -unattended `"-UserDir=$Raiz\perfil-final/`"" -PassThru
	Start-Sleep 40
	if($p.HasExited){ throw 'La versión final se cerró sola al abrir' }
	Stop-Process -Id $p.Id -Force; Start-Sleep 2
	# Nada de la prueba debe quedar dentro del juego que se entrega.
	[IO.File]::WriteAllText($Lista,$meta,$Utf8)
	Anotar "Probada $($meta.Substring(0,7))"
	if((Instalado) -ne $hay){ Anotar 'Alguien instaló otra versión mientras tanto. Se decide en la próxima vuelta.'; return }
	if(!(TurnoLibre)){ Anotar 'El turno se ocupó mientras tanto. Se cambia cuando quede libre.'; return }
	[void](Cambiar $meta)
}
catch
{
	Anotar "FALLO $($_.Exception.Message)"
	# Solo cuentan los fallos de preparar una versión, no quedarse sin internet.
	if((Test-Path $Ocupado) -and $meta){ $e.Fallos=[int]$e.Fallos+1; $e | ConvertTo-Json | Set-Content $Estado -Encoding utf8 }
	if($Host.Name -eq 'ConsoleHost'){ exit 1 }
}
finally
{
	Remove-Item -LiteralPath $Ocupado -Force -ErrorAction SilentlyContinue
	$mutex.ReleaseMutex(); $mutex.Dispose()
}
