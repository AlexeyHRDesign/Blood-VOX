param([Parameter(Mandatory)][string]$OldZip,[string]$Zip)
$ErrorActionPreference='Stop'
if(!$Zip){
 $current=[regex]::Match((Get-Content app/package.blood -Raw),'version:\s*"([0-9.]+)"').Groups[1].Value
 $Zip="VOX-Blood-D3D12-$current-Windows-x64.zip"
}
if((Split-Path -Leaf $Zip) -notmatch '^VOX-Blood-D3D12-(\d+\.\d+\.\d+)-Windows-x64\.zip$'){throw 'Unexpected release filename'}
$version=$Matches[1]
if((Get-FileHash $OldZip).Hash -ne '9EBCF146F4E5E71F543AB0473545ECC610852BDB227712F1C6604B61C1B74DD7'){throw 'Expected published 0.3.3 ZIP'}
$test=Join-Path $PWD ("build/legacy-"+[guid]::NewGuid().ToString('N'))
Expand-Archive -LiteralPath $OldZip -DestinationPath $test
$root="$test/VOX Blood D3D12"
$dir="$root/.vox-update"
$stage="$dir/new-123"
New-Item -ItemType Directory -Path $stage,"$root/mods" | Out-Null
Set-Content -LiteralPath "$root/mods/keep.dat" -Value 'keep this'
Copy-Item -LiteralPath $Zip -Destination "$dir/update.zip"
$files=@('models/en-ru-uk.tzf','models/silero_vad.onnx','licenses/Blood-LICENSE.txt','licenses/TinyASR-LICENSE.txt','licenses/Tabler-LICENSE.txt','licenses/Silero-VAD-LICENSE.txt','VoxBlood.exe')
$entries=$files | ForEach-Object {"VOX Blood D3D12/$_"}
& "$env:SystemRoot/System32/tar.exe" -xf "$dir/update.zip" -C $stage --strip-components 1 @entries
if($LASTEXITCODE){throw '0.3.3 extraction failed'}
$model='TinyASR-RU-IT-v2.tzf'
$pending="$dir/$model.pending"
if(Test-Path "$stage/models/$model"){throw 'Unexpected extra model in legacy extraction'}
$info=@{version=$version;digest='sha256:'+('0'*64);size=(Get-Item $Zip).Length;status=185;checked=0}
function Test-StagedRelease {
 $info | ConvertTo-Json -Compress | Set-Content "$dir/result.json" -Encoding utf8
 $proc=Start-Process -FilePath "$stage/VoxBlood.exe" -WorkingDirectory $stage -ArgumentList '--verify' -WindowStyle Hidden -PassThru -Wait
 if($proc.ExitCode){throw 'Verifier failed'}
 Get-Content "$stage/validation.txt" -Raw
}
if((Test-StagedRelease).StartsWith('OK ') -or (Test-Path $pending)){throw 'Accepted bad digest'}
'PASS invalid digest blocked'
$info.digest='sha256:'+(Get-FileHash $Zip).Hash.ToLowerInvariant()
$report=Test-StagedRelease
if(!$report.StartsWith('OK ')){throw $report}
if((Get-FileHash $pending).Hash -ne (Get-FileHash "dist/models/$model").Hash){throw 'Missing verified RU-IT v2'}
if(Test-Path "$root/models/$model"){throw 'Changed the old installation before commit'}
'PASS model staged separately while 0.3.3 is intact'
foreach($file in $files){Copy-Item -LiteralPath "$stage/$file" -Destination "$root/$file" -Force}
Remove-Item -LiteralPath "$dir/update.zip"
$info.status=183
$info | ConvertTo-Json -Compress | Set-Content "$dir/result.json" -Encoding utf8
$root
Set-Content "$root/fixture.txt" 'isolated upgrade test'
. .\tests\env.ps1
cl.exe /nologo /O2 /std:c++20 /utf-8 /EHsc /MD tests/extensions.cpp /Fobuild/upgrade.obj /Febuild/upgrade.exe /link user32.lib psapi.lib winmm.lib pdh.lib
if($LASTEXITCODE){throw 'compile upgrade harness'}
foreach($custom in $true,$false){
 if($custom){
    Copy-Item "$root/models/en-ru-uk.tzf" "$root/models/alternate.tzf"
    @{model="$root/models/alternate.tzf".Replace('\','/')} | ConvertTo-Json | Set-Content "$root/test-extensions.json" -Encoding utf8
 }else{
    Remove-Item -LiteralPath "$root/test-extensions.json"
    Move-Item -LiteralPath "$root/models/$model" -Destination $pending
 }
 & .\build\upgrade.exe $root --upgrade
 if($LASTEXITCODE){throw 'First startup failed'}
 if((Test-Path $pending) -or (Get-FileHash "$root/models/$model").Hash -ne (Get-FileHash "dist/models/$model").Hash){throw 'Model installation failed'}
 if((Get-Content "$root/mods/keep.dat") -ne 'keep this'){throw 'Changed user data'}
}
