param([switch]$Software)
$ErrorActionPreference='Stop'
Push-Location "$PSScriptRoot\.."
try {
 . .\tests\env.ps1
 cl.exe /nologo /utf-8 /std:c++20 /EHsc /MD tests/isolated.cpp /Fobuild/isolated.obj /Febuild/isolated.exe /link user32.lib gdi32.lib advapi32.lib
 if($LASTEXITCODE){throw 'Build external Windows test harness'}
 $options=@(); $log="build/smoke.log"
 if($Software){$options=@("--software");$log="build/smoke-software.log"}
 .\build\isolated.exe @options | Tee-Object $log
 if($LASTEXITCODE){throw 'Desktop test failed'}
}finally {Pop-Location}
