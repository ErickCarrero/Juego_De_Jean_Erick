# Lleva a la rama del equipo SOLO el diseno del modo creativo (Content/Diseno/Mapa.txt). Lo llama el juego (CreativoJE) cuando
# Jean pulsa "Publicar" y lo confirma. No toca la carpeta de trabajo ni otro archivo: arma el commit aparte y nunca fuerza.
# -Antes: lo ultimo publicado que conocia el juego. -Ahora: lo que se quiere publicar. Una linea por cambio, la clave es la primera columna.
# Si en la rama ya no esta el "Antes", alguien mas cambio esa pieza: se respeta y se avisa.
# -Resultado: "OK n" o "ERROR motivo", y despues "CONFLICTO clave".
param([Parameter(Mandatory)][string]$Repo,[Parameter(Mandatory)][string]$Antes,[Parameter(Mandatory)][string]$Ahora,[Parameter(Mandatory)][string]$Resultado,[string]$Rama='main',[string]$Remoto='origin')
$ErrorActionPreference='Continue'
$Archivo='Content/Diseno/Mapa.txt'
$Utf8=New-Object Text.UTF8Encoding($false)
[Console]::OutputEncoding=$Utf8
$Temp=Join-Path ([IO.Path]::GetTempPath()) ('diseno_'+[Guid]::NewGuid().ToString('N'))
function Terminar([string[]]$Lineas){
	if(Test-Path $Temp){ Remove-Item $Temp -Recurse -Force }
	[IO.File]::WriteAllLines($Resultado+'.tmp',$Lineas,$Utf8)
	Move-Item -Force ($Resultado+'.tmp') $Resultado
	exit 0
}
function Tabla([string[]]$Lineas){
	$T=New-Object 'Collections.Generic.Dictionary[string,string]'
	foreach($L in $Lineas){
		$X=([string]$L).TrimEnd("`r").TrimStart([char]0xFEFF)
		if($X.StartsWith('#')){ continue }
		$P=$X.Split("`t")
		if($P.Count -eq 13 -and $P[0] -match '^[\w-]+$'){ $T[$P[0]]=$X }
	}
	return ,$T
}
function De($T,[string]$K){ if($T.ContainsKey($K)){ return $T[$K] }; return '' }
if(-not (Get-Command git -ErrorAction SilentlyContinue)){ Terminar 'ERROR git' }
# Sin ventanas de contrasena encima del juego: se usa la sesion ya guardada o se avisa.
$env:GIT_TERMINAL_PROMPT='0'; $env:GCM_INTERACTIVE='never'
$G=@('-C',$Repo,'-c','http.lowSpeedLimit=500','-c','http.lowSpeedTime=20')
$null=git @G rev-parse --git-dir 2>$null
if($LASTEXITCODE){ Terminar 'ERROR repo' }
$Vieja=Tabla ([IO.File]::ReadAllLines($Antes)); $Nueva=Tabla ([IO.File]::ReadAllLines($Ahora))
$Claves=@(@($Vieja.Keys)+@($Nueva.Keys) | Sort-Object -Unique | Where-Object { (De $Vieja $_) -cne (De $Nueva $_) })
if(-not $Claves.Count){ Terminar 'OK 0' }
New-Item -ItemType Directory $Temp | Out-Null
$env:GIT_INDEX_FILE=Join-Path $Temp 'indice'
for($Vez=0;$Vez -lt 3;$Vez++){
	$null=git @G fetch --quiet --no-tags $Remoto "+refs/heads/${Rama}:refs/diseno/base" 2>$null
	if($LASTEXITCODE){ Terminar 'ERROR red' }
	$Base=(git @G rev-parse refs/diseno/base 2>$null)
	$Hay=Tabla @(git @G show "${Base}:$Archivo" 2>$null)
	$Hechos=0; $Choques=@()
	foreach($K in $Claves){
		$R=De $Hay $K; $N=De $Nueva $K
		if($R -ceq $N){ continue }
		if($R -cne (De $Vieja $K)){ $Choques+="CONFLICTO $K"; continue }
		if($N){ $Hay[$K]=$N }else{ $null=$Hay.Remove($K) }
		$Hechos++
	}
	if(-not $Hechos){ Terminar (@('OK 0')+$Choques) }
	$Salida=[string[]]@($Hay.Values); [Array]::Sort($Salida,[StringComparer]::Ordinal)
	$Nuevo=Join-Path $Temp 'mapa.txt'; $Nota=Join-Path $Temp 'nota.txt'
	[IO.File]::WriteAllText($Nuevo,"# Diseno del modo creativo. Una linea por cambio; lo escribe el juego (Docs/Creativo.md).`n"+($Salida -join "`n")+$(if($Salida.Count){"`n"}),$Utf8)
	[IO.File]::WriteAllText($Nota,"Diseno del escenario publicado desde el modo creativo: $Hechos cambios`n",$Utf8)
	$Blob=(git @G hash-object -w --no-filters $Nuevo 2>$null); if($LASTEXITCODE){ Terminar 'ERROR git' }
	$null=git @G read-tree $Base 2>$null; if($LASTEXITCODE){ Terminar 'ERROR git' }
	$null=git @G update-index --add --cacheinfo "100644,$Blob,$Archivo" 2>$null; if($LASTEXITCODE){ Terminar 'ERROR git' }
	$Arbol=(git @G write-tree 2>$null); if($LASTEXITCODE){ Terminar 'ERROR git' }
	$Commit=(git @G commit-tree $Arbol -p $Base -F $Nota 2>$null); if($LASTEXITCODE){ Terminar 'ERROR git' }
	$Dice=(git @G push --quiet $Remoto "${Commit}:refs/heads/$Rama" 2>&1 | Out-String)
	if(-not $LASTEXITCODE){ Terminar (@("OK $Hechos")+$Choques) }
	# Otra persona subio algo entre medio: se vuelve a mirar y se repite.
	if($Dice -notmatch 'fetch first|non-fast-forward|cannot lock ref'){ Terminar 'ERROR permiso' }
}
Terminar 'ERROR red'
