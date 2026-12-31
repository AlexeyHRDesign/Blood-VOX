param([string]$Exe="$PSScriptRoot\..\dist\VoxBlood.exe")
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot\..").Path
$work=Join-Path $root ("build\mods-"+[guid]::NewGuid().ToString("N"))
New-Item -ItemType Directory -Path $work | Out-Null
$binary=Join-Path $work "VoxBlood.exe"
Copy-Item -LiteralPath $Exe -Destination $binary
function Get-VoxFrame([string]$name,[switch]$Vanilla,[int]$Terms=220,[int]$Cue=0){
 $image="$work\$name.png"
 $flags=@()
 if($Vanilla){$flags+='--no-mods'}
 $p=Start-Process -FilePath $binary -WindowStyle Hidden -Wait -PassThru -ArgumentList ($flags+@('--render','dictionary-ru',('"{0}"' -f $image)))
 if($p.ExitCode -or !(Test-Path $image) -or (Get-Content "$image.txt" -Raw) -notmatch "removed=0 errors=0 terms=$Terms cue=$Cue"){throw "Render or mod metadata mismatch for $name"}
 (Get-FileHash -LiteralPath $image).Hash
}
$baseline=Get-VoxFrame 'default'
$mods=Join-Path $work 'mods'
foreach($folder in 'themes','icons','languages','dictionaries','sounds'){
 New-Item -ItemType Directory -Path "$mods\$folder" | Out-Null
}
Set-Content -LiteralPath "$mods\themes\theme.json" -Value '{"accent":"#GG0000","panel":"bad"}'
Set-Content -LiteralPath "$mods\icons\mark.rgba" -Value 'incomplete'
Set-Content -LiteralPath "$mods\icons\icons.bin" -Value 'bad'
Set-Content -LiteralPath "$mods\languages\ru.tsv" -Value 'invalid'
Set-Content -LiteralPath "$mods\dictionaries\broken.txt" -Value @('Ignored','Invalid =>')
Set-Content -LiteralPath "$mods\sounds\done.wav" -Value 'bad'
if((Get-VoxFrame 'invalid') -ne $baseline){throw 'Invalid mod fallback'}
Set-Content -LiteralPath "$mods\themes\theme.json" -Value '{"accent":"#55C5FF","panel":"#182338"}'
$theme=Get-VoxFrame 'theme'
if($theme -eq $baseline){throw 'Theme missing'}
Set-Content -LiteralPath "$mods\languages\ru.tsv" -Value "77`tМои слова"
$lang=Get-VoxFrame 'language'
if($theme -eq $lang){throw 'Translation missing'}
$logo=[IO.File]::ReadAllBytes("$root\build\assets\mark.rgba")
for($i=0;$i -lt $logo.Length;$i+=4){$logo[$i]=0;$logo[$i+2]=255}
[IO.File]::WriteAllBytes("$mods\icons\mark.rgba",$logo)
$art=Get-VoxFrame 'logo'
if($art -eq $lang){throw 'Logo missing'}
$masks=[IO.File]::ReadAllBytes("$root\build\assets\icons.bin")
for($i=0;$i -lt $masks.Length;){
 $n=[int]$masks[$i+2]; $i+=3
 for($k=0;$k -lt $n*$n;$k++){$masks[$i+$k]=255-$masks[$i+$k]}
 $i+=$n*$n
}
[IO.File]::WriteAllBytes("$mods\icons\icons.bin",$masks)
$art2=Get-VoxFrame 'icons'
if($art2 -eq $art){throw 'Icon masks missing'}
Set-Content -LiteralPath "$mods\dictionaries\extra.txt" -Value 'VoxCustom => вокс кастом' -Encoding utf8BOM
Set-Content -LiteralPath "$mods\dictionaries\слова.tsv" -Value "cg`tCustomCG`tcustom cg`tкастом си джи`tкастом сі джі"
# Canonical PCM fixture with two silent samples. Tests never play it.
[IO.File]::WriteAllBytes("$mods\sounds\done.wav",[byte[]](82,73,70,70,40,0,0,0,87,65,86,69,102,109,116,32,16,0,0,0,1,0,1,0,64,31,0,0,128,62,0,0,2,0,16,0,100,97,116,97,4,0,0,0,0,0,0,0))
if((Get-VoxFrame 'full' -Terms 222 -Cue 1) -eq $art2){throw 'Mod dictionary missing'}
if((Get-VoxFrame 'safe' -Vanilla) -ne $baseline){throw 'Safe mode changed defaults'}
Write-Output "PASS embedded fallback, theme, language, logo, masks, TXT/TSV, WAV validation, --no-mods. $work"
