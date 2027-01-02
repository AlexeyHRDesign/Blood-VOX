param([string]$Exe="$PSScriptRoot\..\dist\VoxBlood.exe")
$ErrorActionPreference='Stop'
Push-Location "$PSScriptRoot\.."
try {
 if(Get-CimInstance Win32_Process -Filter "Name='VoxBlood.exe'" | Where-Object CommandLine -Match '--test-host'){throw 'Another test is running'}
 . .\tests\env.ps1
 $dir=Join-Path $PWD ('build\settings-'+[guid]::NewGuid().ToString('N'))
 $test=Join-Path $dir 'dist'
 New-Item -ItemType Directory -Path "$test\models","$dir\build" | Out-Null
 Copy-Item -LiteralPath $Exe -Destination "$test\VoxBlood.exe"
 Copy-Item -LiteralPath 'dist\models\TinyASR-RU-IT-v2.tzf','dist\models\en-ru-uk.tzf','dist\models\silero_vad.onnx' -Destination "$test\models"
 Copy-Item -LiteralPath 'dist\models\en-ru-uk.tzf' -Destination "$test\models\пример.tzf"
 Copy-Item -LiteralPath examples/mods -Destination $test -Recurse
 Copy-Item -LiteralPath build/ru.wav -Destination "$dir\build"
 Set-Content -LiteralPath "$test\models\broken.tzf" -Value 'invalid TZF'
 Set-Content -LiteralPath "$test\fixture.txt" -Value 'isolated test'
 cl.exe /nologo /O2 /std:c++20 /utf-8 /EHsc /MD tests/extensions.cpp /Fobuild/extensions.obj /Febuild/extensions.exe /link user32.lib psapi.lib winmm.lib pdh.lib
 if($LASTEXITCODE){throw 'compile extensions harness'}
 .\build\extensions.exe $test | Tee-Object build/settings-test.log
 if($LASTEXITCODE){throw "Settings test failed in $dir"}
} finally {Pop-Location}
