# Lleva a la rama del equipo SOLO los numeros de enemigos guardados en el panel (F7). Lo llama el juego (AjustesEnemigoJE).
# No toca la carpeta de trabajo, la rama actual ni otro archivo: arma el commit aparte, encima de lo ultimo de la rama, y nunca fuerza.
# -Cambios: una linea por numero, "Enemigo<TAB>Clave<TAB>Antes<TAB>Ahora" ("-" = sin ajuste, vale el del codigo).
# Si en la rama ya no esta el "Antes", alguien mas lo cambio: se respeta y se avisa.
# -Resultado: "OK n" o "ERROR motivo", y despues "CONFLICTO Enemigo Clave valor".
param([Parameter(Mandatory)][string]$Repo,[Parameter(Mandatory)][string]$Cambios,[Parameter(Mandatory)][string]$Resultado,[string]$Rama='main',[string]$Remoto='origin')
$ErrorActionPreference='Continue'
$Archivo='Config/DefaultEnemigos.ini'
$Inv=[Globalization.CultureInfo]::InvariantCulture
$Utf8=New-Object Text.UTF8Encoding($false)
$Temp=Join-Path ([IO.Path]::GetTempPath()) ('ajustes_'+[Guid]::NewGuid().ToString('N'))
function Terminar([string[]]$Lineas){
	if(Test-Path $Temp){ Remove-Item $Temp -Recurse -Force }
	[IO.File]::WriteAllLines($Resultado+'.tmp',$Lineas,$Utf8)
	Move-Item -Force ($Resultado+'.tmp') $Resultado
	exit 0
}
function Numero([string]$T){ $N=0.0; if([double]::TryParse($T,[Globalization.NumberStyles]::Float,$Inv,[ref]$N) -and -not [double]::IsNaN($N) -and -not [double]::IsInfinity($N)){ return $N }; return $null }
function Igual([string]$A,[string]$B){
	if($A -eq '-' -or $B -eq '-'){ return $A -eq $B }
	return [Math]::Abs((Numero $A)-(Numero $B)) -lt .0006
}
if(-not (Get-Command git -ErrorAction SilentlyContinue)){ Terminar 'ERROR git' }
# Sin ventanas de contrasena encima del juego: se usa la sesion ya guardada o se avisa.
$env:GIT_TERMINAL_PROMPT='0'; $env:GCM_INTERACTIVE='never'
$G=@('-C',$Repo,'-c','http.lowSpeedLimit=500','-c','http.lowSpeedTime=20')
$null=git @G rev-parse --git-dir 2>$null
if($LASTEXITCODE){ Terminar 'ERROR repo' }
$Pedidos=@()
foreach($L in [IO.File]::ReadAllLines($Cambios)){
	$P=$L.Trim().Split("`t")
	if($P.Count -ne 4 -or $P[0] -notmatch '^\w+$' -or $P[1] -notmatch '^[\w.]+$'){ continue }
	if(($P[2] -ne '-' -and $null -eq (Numero $P[2])) -or ($P[3] -ne '-' -and $null -eq (Numero $P[3]))){ continue }
	$Pedidos+=,$P
}
if(-not $Pedidos.Count){ Terminar 'OK 0' }
New-Item -ItemType Directory $Temp | Out-Null
$env:GIT_INDEX_FILE=Join-Path $Temp 'indice'
for($Vez=0;$Vez -lt 3;$Vez++){
	$null=git @G fetch --quiet --no-tags $Remoto "+refs/heads/${Rama}:refs/ajustes/base" 2>$null
	if($LASTEXITCODE){ Terminar 'ERROR red' }
	$Base=(git @G rev-parse refs/ajustes/base 2>$null)
	# Lo que hay ahora en la rama.
	$Tabla=@{}; $Cabeza=@(); $S=$null
	foreach($L in @(git @G show "${Base}:$Archivo" 2>$null)){
		$T=$L.Trim([char]0xFEFF,' ',"`t","`r")
		if($T -match '^\[(.+)\]$'){ $S=$Matches[1]; if(-not $Tabla[$S]){ $Tabla[$S]=@{} } }
		elseif($T.StartsWith(';')){ if(-not $S){ $Cabeza+=$T } }
		elseif($S -and $T -match '^([^=]+)=(.+)$'){ $Tabla[$S][$Matches[1].Trim()]=$Matches[2].Trim() }
	}
	$Hechos=@(); $Choques=@()
	foreach($P in $Pedidos){
		$Hay=if($Tabla[$P[0]] -and $Tabla[$P[0]].ContainsKey($P[1])){ $Tabla[$P[0]][$P[1]] }else{ '-' }
		if(Igual $Hay $P[3]){ continue }
		if(-not (Igual $Hay $P[2])){ $Choques+="CONFLICTO $($P[0]) $($P[1]) $Hay"; continue }
		if($P[3] -eq '-'){ $Tabla[$P[0]].Remove($P[1]) }
		else{ if(-not $Tabla[$P[0]]){ $Tabla[$P[0]]=@{} }; $Tabla[$P[0]][$P[1]]=$P[3] }
		$Hechos+="$($P[0]) $($P[1]): $($P[2]) -> $($P[3])"
	}
	if(-not $Hechos.Count){ Terminar (@('OK 0')+$Choques) }
	$Salida=@($Cabeza)
	foreach($S in ($Tabla.Keys | Sort-Object)){
		if(-not $Tabla[$S].Count){ continue }
		$Salida+='',"[$S]"
		foreach($K in ($Tabla[$S].Keys | Sort-Object)){ $Salida+="$K=$($Tabla[$S][$K])" }
	}
	$Nuevo=Join-Path $Temp 'nuevo.ini'; $Nota=Join-Path $Temp 'nota.txt'
	[IO.File]::WriteAllText($Nuevo,($Salida -join "`n")+"`n",$Utf8)
	[IO.File]::WriteAllText($Nota,"Numeros de enemigos guardados en el panel (PROVISIONAL)`n`n"+($Hechos -join "`n")+"`n",$Utf8)
	$Blob=(git @G hash-object -w --no-filters $Nuevo 2>$null); if($LASTEXITCODE){ Terminar 'ERROR git' }
	$null=git @G read-tree $Base 2>$null; if($LASTEXITCODE){ Terminar 'ERROR git' }
	$null=git @G update-index --add --cacheinfo "100644,$Blob,$Archivo" 2>$null; if($LASTEXITCODE){ Terminar 'ERROR git' }
	$Arbol=(git @G write-tree 2>$null); if($LASTEXITCODE){ Terminar 'ERROR git' }
	$Commit=(git @G commit-tree $Arbol -p $Base -F $Nota 2>$null); if($LASTEXITCODE){ Terminar 'ERROR git' }
	$Dice=(git @G push --quiet $Remoto "${Commit}:refs/heads/$Rama" 2>&1 | Out-String)
	if(-not $LASTEXITCODE){ Terminar (@("OK $($Hechos.Count)")+$Choques) }
	# Otra persona subio algo entre medio: se vuelve a mirar y se repite.
	if($Dice -notmatch 'fetch first|non-fast-forward|cannot lock ref'){ Terminar 'ERROR permiso' }
}
Terminar 'ERROR red'
