param([Parameter(Mandatory=$true)][string]$Origen)
$ErrorActionPreference='Stop'
$base=(Resolve-Path -LiteralPath $Origen).Path
if(Test-Path -LiteralPath "$base/Content"){$base="$base/Content"}
$root=Split-Path $PSScriptRoot
$packs='Basic_VFX','FreeNiagaraPack','NiagaraExamples','SwordTrailVFX','Vefects'
$pending=@()
foreach($pack in $packs){
    $dir=(Resolve-Path -LiteralPath "$base/$pack").Path
    foreach($file in Get-ChildItem -LiteralPath $dir -Recurse -File -Filter *.uasset){
        $target="$root/Content/$pack"+$file.FullName.Substring($dir.Length)
        if(Test-Path -LiteralPath $target){
            if((Get-FileHash -LiteralPath $target).Hash -ne (Get-FileHash -LiteralPath $file.FullName).Hash){throw "Version diferente en $target"}
        }else{$pending+=@{src=$file.FullName;dst=$target}}
    }
}
foreach($item in $pending){
    [IO.Directory]::CreateDirectory((Split-Path $item.dst)) | Out-Null
    [IO.File]::Copy($item.src,$item.dst,$false)
}
foreach($line in Get-Content "$root/Config/DefaultGame.ini"){
    if($line -match '^\w+=/Game/([^\.]+)\.'){
        $asset=$Matches[1]
        if(($asset.Split('/')[0] -in $packs) -and !(Test-Path -LiteralPath "$root/Content/$asset.uasset")){throw "Falta $asset"}
    }
}
Write-Host "Archivos instalados: $($pending.Count)"
