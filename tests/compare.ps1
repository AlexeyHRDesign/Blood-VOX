param([string]$Original="$PSScriptRoot\..\..\..\dist\Vox.exe",[switch]$Software)
$ErrorActionPreference='Stop'
Push-Location "$PSScriptRoot\.."
try {
$target=if($Software){"comparison-software"}else{"comparison"}
$dir=New-Item -ItemType Directory -Force $target
$cases='dictation','ru','uk','general','general-ru','general-uk','general-hover','general-press','general-press-ru','general-press-uk','overlay','dictionary','dictionary-ru','dictionary-uk','dictionary-groups','dictionary-groups-ru','dictionary-groups-uk'
foreach($case in $cases){
 foreach($kind in 'original','blood'){
   $exe=if($kind -eq 'original'){$Original}else{(Resolve-Path dist/VoxBlood.exe).Path}
   $img=Join-Path $dir "$case-$kind.png"
   $before=[DateTime]::UtcNow
   $flags=@(); if($kind -eq "blood"){$flags+="--no-mods"; if($Software){$flags+= "--software"}}
   $p=Start-Process -FilePath $exe -WindowStyle Hidden -ArgumentList ($flags+@('--render',$case,('"{0}"' -f $img))) -PassThru -Wait
   if($p.ExitCode -or !(Test-Path $img) -or (Get-Item $img).LastWriteTimeUtc -lt $before -or ($kind -eq 'blood' -and (!(Test-Path "$img.txt") -or (Get-Item "$img.txt").LastWriteTimeUtc -lt $before))){throw "$case $kind failed"}
   if($kind -eq 'blood'){
     $expected=if($Software){1}else{0}
     if(!(Select-String -LiteralPath "$img.txt" -Pattern "warp=$expected")){throw "Wrong renderer $case"}
   }
 }
}
} finally { Pop-Location }
