param([switch]$Fetch,[switch]$StageOnly)
$ErrorActionPreference='Stop'
Push-Location $PSScriptRoot
try {
 $vs=& "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -property installationPath
 Import-Module "$vs\Common7\Tools\Microsoft.VisualStudio.DevShell.dll"
 Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64' | Out-Null
 $env:BLOOD_TOOLCHAIN_AUTO='0'
 New-Item -ItemType Directory -Force build | Out-Null
 $env:LOCALAPPDATA=(Resolve-Path build).Path
 $env:BLOOD_CC=(Resolve-Path tools/llvm/bin/clang.exe).Path
 $env:PATH="$PWD\tools\bin;$PWD\tools\llvm\bin;"+$env:PATH
 $ErrorActionPreference='Stop'
 if(!(Test-Path app/lib/tinyasr.lib)){throw 'Missing TinyASR C API library in app/lib'}
 New-Item -ItemType Directory -Force -Path dist/licenses | Out-Null
 Copy-Item -LiteralPath tools/LICENSE -Destination dist/licenses/Blood-LICENSE.txt -Force
 Copy-Item -LiteralPath resources/licenses/TinyASR-LICENSE.txt -Destination dist/licenses/TinyASR-LICENSE.txt -Force
 Copy-Item resources/licenses/Silero-VAD-LICENSE.txt,resources/licenses/Tabler-LICENSE.txt dist/licenses -Force
 node tests/assets.cjs
 if($LASTEXITCODE){throw 'Assets'}
 $version=(Get-Content build/assets/version.txt -Raw).Trim()
 if($version -notmatch '^\d+\.\d+\.\d+$'){throw 'Invalid Windows version metadata'}
 $number=$version.Replace('.',',')+',0'
 rc.exe /nologo "/dVOX_VERSION_NUMBER=$number" ('/dVOX_VERSION_TEXT="'+$version+'"') /fo build/assets/version.res resources/VoxVersion.rc
 if($LASTEXITCODE){throw 'Version metadata'}
 Set-Location app
 blood.exe --version
 if($Fetch){blood.exe pkg fetch; if($LASTEXITCODE){throw 'Cannot fetch locked UI dependencies'}}
 blood.exe check --offline
 if($LASTEXITCODE){throw 'Check'}
 blood.exe test --engine vm --offline
 if($LASTEXITCODE){throw 'VM tests'}
 Set-Location ..
 & .\profile.ps1 -Atlas 1024
 & .\engine.ps1
 Set-Location build/profile-1024/app
 blood.exe build --offline --opt 1 -o ../../VoxBlood.exe
 if($LASTEXITCODE){throw 'Blood compilation'}
 Set-Location ../../..
 $stage="build\candidate-"+[guid]::NewGuid().ToString('N')
 New-Item -ItemType Directory -Path $stage | Out-Null
 Copy-Item build/VoxBlood.exe,build/assets -Destination $stage -Recurse
 Copy-Item build/VoxBlood.exe "$stage\Brand.exe"
 $p=Start-Process -FilePath "$stage\Brand.exe" -WindowStyle Hidden -ArgumentList '--stamp' -Wait -PassThru
 if($p.ExitCode -or !(Test-Path "$stage\stamp.ok")){throw 'Embedded resources'}
 Rename-Item -LiteralPath "$stage/assets" -NewName 'stamp-inputs'
 $p=Start-Process -FilePath "$stage\VoxBlood.exe" -WindowStyle Hidden -ArgumentList '--verify' -Wait -PassThru
 if($p.ExitCode -or !(Test-Path "$stage/validation.txt")){throw 'Catalog validation'}
 $report=Get-Content "$stage/validation.txt" -Raw
 Copy-Item "$stage/validation.txt" build/validation.txt -Force
 if(!$report.StartsWith('OK ')){throw "Catalog mismatch $report"}
 Write-Output $report
 if((Get-Item "$stage/VoxBlood.exe").VersionInfo.FileDescription -ne 'BloodVox'){throw 'Missing process display name'}
 if($StageOnly){ Write-Output (Resolve-Path "$stage\VoxBlood.exe").Path }
 else{ Copy-Item "$stage\VoxBlood.exe" dist -Force }
}finally{Pop-Location}
