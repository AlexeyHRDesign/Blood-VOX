param([string]$NotepadPlusPlus=(Get-ItemPropertyValue 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\App Paths\notepad++.exe' '(default)'),[switch]$Scintilla,[switch]$Live,[switch]$BuildOnly,[string]$Reuse,[string]$Browser)
# Foreground integration test. Only the throwaway build can target the host's
# freshly created window from --test-host. Production test mode stays internal.
$ErrorActionPreference='Stop'
Push-Location "$PSScriptRoot\.."
try {
 if(Get-CimInstance Win32_Process -Filter "Name='VoxBlood.exe'" | Where-Object CommandLine -Match '--test-host'){throw 'Another test is running'}
 . .\tests\env.ps1
 $env:BLOOD_TOOLCHAIN_AUTO='0'
 if(!$Reuse){
    $dir=Join-Path $PWD ('build\editors-'+[guid]::NewGuid().ToString('N'))
    New-Item -ItemType Directory -Path "$dir\dist\models","$dir\build","$dir\npp" | Out-Null
    Copy-Item -LiteralPath build/profile-1024/app,build/profile-1024/pkg,build/profile-1024/workspace.blood -Destination $dir -Recurse
    foreach($f in Get-ChildItem app -Filter '*.blood' -Exclude package.blood){
        if((Get-FileHash "$dir/app/$($f.Name)").Hash -ne (Get-FileHash $f.FullName).Hash){throw 'Run build.ps1 -StageOnly first'}
    }
    $path="$dir/app/delivery.blood"
    $s=[IO.File]::ReadAllText($path)
    foreach($pair in @(
       @('if !a.testing && (source==1 || source==2) {','if source==1 || source==2 {'),
       @('let mode=app_mode(a,a.top)','if !a.fixture || a.top!=Win.GetPropA(a.h,b"test_target\0") {return}
    let mode=app_mode(a,a.top)')
    )){
        if(!$s.Contains($pair[0])){throw "Check test shim $($pair[0])"}
        $s=$s.Replace($pair[0],$pair[1])
    }
    if($Scintilla -or $Live){
       Copy-Item tests/scintilla-fixture.blood "$dir/app/fixture.blood"
       $state="$dir/app/state.blood"
       [IO.File]::WriteAllText($state,[IO.File]::ReadAllText($state).Replace('struct App {','struct App { test_wave:Vec<u8> = [],'))
       $target="$dir/app/target.blood"
       [IO.File]::WriteAllText($target,[IO.File]::ReadAllText($target).Replace('Win.GetForegroundWindow()','fixture_top()'))
       $s=$s.Replace('Win.GetForegroundWindow()','fixture_top()').Replace('a.since=Win.GetTickCount64()','a.sound.next=0;a.since=Win.GetTickCount64()')
       $access="$dir/app/access.blood"
       [IO.File]::WriteAllText($access,[IO.File]::ReadAllText($access).Replace('let caret=selection(tp)','let caret=if Win.GetPropA(a.h,b"no_range\0")!=0 {0u64}else{selection(tp)}'))
       $s=$s.Replace('drain(mut a,c,true)','fixture_drain(mut a,c)')
       $s=$s.Replace('let file=if a.testing','let file=if Win.GetPropA(a.h,b"sci_feed\0")==1 {""}else if a.testing')
       $s=$s.Replace('a.status=status','a.status=status
 if result!="" {let _=std.sys.write_text("${a.root}reference.txt",result) ?? ()}')
    }
    # The test desktop cannot deliver foreground changes. Restrict the watcher
    # to the pinned fixture and use a timer there to emulate those changes.
    $watch="$dir/app/idle.blood"
    $w=[IO.File]::ReadAllText($watch).Replace('let ready= !a.testing','let ready=a.fixture').Replace('if mode!=0 && a.idle.callback!=0','if !a.testing && mode!=0 && a.idle.callback!=0')
    $w=$w.Replace('let top=Win.GetForegroundWindow()','let top=if Win.GetForegroundWindow()==Win.GetPropA(a.h,b"test_target\0") {Win.GetForegroundWindow()}else{0u64}')
    if($Scintilla -or $Live){$w=$w.Replace('Win.GetForegroundWindow()','fixture_top()')}
    [IO.File]::WriteAllText($watch,$w)
    [IO.File]::WriteAllText($path,$s)
    Copy-Item -LiteralPath 'dist\models\TinyASR-RU-IT-v2.tzf','dist\models\en-ru-uk.tzf','dist\models\silero_vad.onnx' -Destination "$dir\dist\models"
    Copy-Item -LiteralPath build/ru.wav -Destination "$dir\build"
    Copy-Item -LiteralPath build/assets -Destination "$dir\dist" -Recurse
    Copy-Item -LiteralPath $NotepadPlusPlus -Destination "$dir\npp\notepad++.exe"
    foreach($file in 'langs.model.xml','stylers.model.xml','contextMenu.xml','shortcuts.xml'){
       $src=Join-Path (Split-Path $NotepadPlusPlus) $file
       if(Test-Path $src){Copy-Item -LiteralPath $src -Destination "$dir\npp"}
    }
    New-Item -ItemType File -Path "$dir\npp\doLocalConf.xml" | Out-Null
    Push-Location "$dir\app"
    try {
      blood.exe build --offline --opt 1 -o ../dist/VoxBlood.exe
      if($LASTEXITCODE){throw 'Build editor fixture'}
    } finally {Pop-Location}
    Copy-Item -LiteralPath "$dir\dist\VoxBlood.exe" -Destination "$dir\dist\Brand.exe"
    $p=Start-Process -FilePath "$dir\dist\Brand.exe" -WindowStyle Hidden -ArgumentList '--stamp' -Wait -PassThru
    if($p.ExitCode -or !(Test-Path "$dir\dist\stamp.ok")){throw 'Stamp fixture'}
 }else{
    if($Reuse -notmatch '^editors-[0-9a-f]{32}$'){throw 'Invalid fixture path'}
    $dir=Join-Path $PWD "build\$Reuse"
 }
 Write-Output $dir
 if($BuildOnly){return}
 cl.exe /nologo /O2 /std:c++20 /utf-8 /EHsc /MD tests/editors.cpp "/Fo$dir\editors.obj" "/Fe$dir\editors.exe" /link user32.lib
 if($LASTEXITCODE){throw 'Build harness'}
 if($Scintilla){
   if(!(Test-Path "$dir/app/fixture.blood")){throw 'Build the Scintilla fixture first'}
   & "$dir\editors.exe" $dir --scintilla | Tee-Object -FilePath "$dir\scintilla.log"
 }elseif($Live -and !$Browser){
   & "$dir\editors.exe" $dir --native | Tee-Object -FilePath "$dir\native.log"
 }elseif($Browser){
   Copy-Item -LiteralPath tests/editor-fields.html -Destination $dir -Force
   $label=[IO.Path]::GetFileNameWithoutExtension($Browser)
   $options=@()
   if($Live){$options+=@('--live');$label+='-live'}
   & "$dir\editors.exe" $dir $Browser @options | Tee-Object -FilePath "$dir\$label.log"
 }else{
   & "$dir\editors.exe" $dir | Tee-Object -FilePath "$dir\results.log"
 }
 if($LASTEXITCODE){throw "Editor test failed in $dir"}
}finally{Pop-Location}
