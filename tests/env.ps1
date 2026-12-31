$env:LOCALAPPDATA=(Resolve-Path build).Path
$env:BLOOD_CC=(Resolve-Path tools/llvm/bin/clang.exe).Path
$env:PATH="$PWD\tools\bin;$PWD\tools\llvm\bin;"+$env:PATH
$vs=& "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -property installationPath
Import-Module "$vs\Common7\Tools\Microsoft.VisualStudio.DevShell.dll"
Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64' | Out-Null
