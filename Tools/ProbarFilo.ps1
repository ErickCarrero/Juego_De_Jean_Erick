# Ejecutar tras compilar JeanErickEditor. El juego de prueba se cierra solo.
param(
    [string]$Editor = 'C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe',
    [int[]]$Limites = @(30,60,120),
    [switch]$Completa
)
$ErrorActionPreference = 'Stop'
$Raiz = Split-Path $PSScriptRoot -Parent
$Proyecto = Join-Path $Raiz 'JeanErick.uproject'
$Salida = Join-Path $Raiz ('Saved\QA_Filo_' + (Get-Date -Format 'yyyyMMdd_HHmmss'))
New-Item -ItemType Directory -Path $Salida | Out-Null

function Invoke-PruebaFilo {
    param([string]$Nombre, [string]$Opciones, [int]$FPS, [string[]]$Esperado)
    $Log = Join-Path $Salida "$Nombre-$FPS.log"
    $Argumentos = "`"$Proyecto`" -game -unattended -nosound -windowed -ResX=960 -ResY=540 $Opciones -ExecCmds=`"t.MaxFPS $FPS`" -abslog=`"$Log`""
    $Juego = Start-Process -FilePath $Editor -ArgumentList $Argumentos -PassThru -WindowStyle Hidden
    if (!$Juego.WaitForExit(180000)) { throw "Tiempo agotado en $Nombre. Revisar proceso $($Juego.Id) y $Log" }
    $Texto = Get-Content -Raw -LiteralPath $Log
    if ($Juego.ExitCode -ne 0 -or $Texto -match 'Fatal error|Ensure condition failed|HUBO NaN|Assertion failed|dependency cycle|RESPUESTA \w+=0|POSTURA .*valida=0') {
        throw "Falló $Nombre. Revisar $Log"
    }
    foreach ($Patron in $Esperado) {
        if ($Texto -notmatch $Patron) { throw "Falta $Patron en $Log" }
    }
    Write-Output "OK $Nombre con límite de $FPS FPS. $Log"
}

$Casos = 'direccion_y_prioridad','esquiva_perfecta','caducidad','fin_recarga','inversion','aterrizaje','otro_piso','mismo_piso'
foreach ($FPS in $Limites) {
    if ($FPS -lt 1) { throw 'El límite de cuadros debe ser positivo.' }
    if ($Completa) {
        Invoke-PruebaFilo 'Fluidez' "-SinMenu -PruebaCombate -PruebaFluidez -usefixedtimestep -fps=$FPS" $FPS @(
            'FLUIDEZ soltar=1','FLUIDEZ muro=1','FLUIDEZ paso=(59[0-9]|60[0-9])\.',
            'FLUIDEZ [45] velocidad=[6-9][0-9]{2}.*aire=1'
        )
    }
    Invoke-PruebaFilo 'Respuesta' '-PruebaCombate -PruebaRespuesta' $FPS ($Casos | ForEach-Object { "RESPUESTA $_=1" })
}
if ($Completa) {
    Invoke-PruebaFilo 'Postura' '-PruebaVistas -PruebaPostura' 60 @('POSTURA alerta .*torso=1.00 .*guardia=0 envainada=0','POSTURA movil .*cadera=0.00 .*envainada=0','POSTURA renovada .*envainada=0','POSTURA final .*torso=0.00 .*envainada=1','POSTURA sprint .*valida=1')
    $Direcciones = 'Fwd','Right','Left','Bwd','Fwd_Right','Bwd_Left','Fwd_Left','Bwd_Right'
    $Clips = @($Direcciones | ForEach-Object { "clip=MM_Correr_$_ " })
    Invoke-PruebaFilo 'Busqueda' '-PruebaVistas -PruebaBusqueda' 60 ($Clips + @('clip=MM_Cauto_Fwd ','clip=MM_Sprint_Fwd ','clip=MM_Pivote_','clip=MM_Curva','BUSQUEDA_FIN'))
    Invoke-PruebaFilo 'Movimiento' '-PruebaFilo' 60 @('PRUEBA_PIES Mover','PRUEBA_PIES Sprint','FILO_MM .*clip=MM_Caminar_','PRUEBA_FIN')
    Invoke-PruebaFilo 'Combate' '-PruebaCombate' 60 @('BUILD_RESUMEN .*golpes=[1-9]','COMBATE_PRUEBA_FIN')
    Invoke-PruebaFilo 'Carga' '-PruebaCargaF' 60 @('aire_aterrizo .*aire=0 atacando=0','aire_en_armas .*envainada=0','aire_final .*envainada=1')
    Invoke-PruebaFilo 'Picada' '-PruebaPicada' 60 @('PICADA_ATERRIZA','esquiva apretada .*esquivando=1','PICADA_PRUEBA_FIN')
    Invoke-PruebaFilo 'Viaje' '-FotosViaje' 60 @('POZO ruta muestras=481 fallos=0','GRUTA ruta muestras=741 fallos=0','FOTOS_VIAJE_FIN mundo=0')
}
