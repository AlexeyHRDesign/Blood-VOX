# Run after checking the upstream lock. Stage local inputs without writing into the package cache.
param([ValidateSet(1024,2048)][int]$Atlas=1024)
$ErrorActionPreference='Stop'
$dir="build\profile-$Atlas"
$null=New-Item -ItemType Directory -Force "$dir\pkg","$dir\app"
$pin=[regex]::Match((Get-Content app/package.blood -Raw),'toolchain:\s*"([^"]+)"').Groups[1].Value
if($pin -ne '0.0.28'){throw 'Check Windows renderer limits before changing Blood version'}
'Workspace { members: ["app", "pkg/*"], toolchain: "0.0.28" }'|Set-Content "$dir\workspace.blood" -Encoding utf8
$deps=[regex]::Matches((Get-Content app/package.lock -Raw),'(?s)LockedDep\s*\{\s*name:\s*"([^"]+)".*?hash:\s*"blake3:([a-f0-9]{64})"')
if(!$deps.Count){throw 'No locked packages'}
foreach($dep in $deps){
 $name=$dep.Groups[1].Value
 if($name -notmatch '^[a-z_][a-z_.0-9]*$'){throw 'Unexpected name'}
 $hash=$dep.Groups[2].Value
 $src="build\blood\cache\v1\pkgs\$hash"
 if(!(Test-Path "$src\package.blood")){throw "Missing locked $name in local cache"}
 $target="$dir\pkg\$name"
 if(!(Test-Path "$target\package.blood") -or !(Test-Path "$target\$hash.source")){
    robocopy $src $target /E /NFL /NDL /NJH /NJS /R:1 /W:1 /XF *_tests.blood /XD examples |Out-Null
    if($LASTEXITCODE -ge 8){throw "copy $name"}
    $hash|Set-Content "$target\$hash.source"
 }
 if($name -eq 'ui'){
    if(!$hash.StartsWith('7cda25d0f2e61119')){throw 'Review ui_win.h with new UI package'}
    (Get-Content "$src\package.blood" -Raw).Replace('test_deps: [Dep { name: "verify" }]','') | Set-Content "$target\package.blood" -Encoding utf8
    $header=Get-Content "$src\win\ui_win.h" -Raw
    if(!$header.Contains('#define UI_ATLAS_DIM         2048u')){throw 'Unexpected glyph atlas defaults'}
    $header.Replace('#define UI_ATLAS_DIM         2048u',"#define UI_ATLAS_DIM         $($Atlas)u") | Set-Content "$target\win\ui_win.h" -Encoding utf8
 }
}
foreach($old in Get-ChildItem "$dir\app" -Filter '*.blood'){
 if(!(Test-Path -LiteralPath "app\$($old.Name)")){throw "Stale staged module $($old.Name) in $dir"}
}
Copy-Item app\*.blood,app\exports.c,app\splash.c,app\chrome.c,app\lib -Destination "$dir\app" -Force -Recurse
(Get-Content app\package.blood -Raw).Replace(', source: .Blood, allow_ffi: true, allow_callbacks: ["blood_ui_live_relayout_cb"]',', allow_ffi: true').Replace('toolchain: "0.0.28"','')|Set-Content "$dir\app\package.blood" -Encoding utf8
Copy-Item tools\LICENSE "$dir\LICENSE"
