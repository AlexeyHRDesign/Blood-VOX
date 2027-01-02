$ErrorActionPreference='Stop'
Push-Location $PSScriptRoot
try {
 $weights=@{
   'TinyASR-RU-IT-v2.tzf'='4EDFACBFDCDC84450510B517172EF2244B6E1562EB85AFBCB9E7C2BA3F05C8A8'
   'en-ru-uk.tzf'='78AB8BFDF294829DCC804EC9403283BB9CE4E69483EA59812C49EA5934B7EE69'
   'silero_vad.onnx'='F6F4407B41E05E277E7F5CFD9B9AE957B1DFE763C6076A934734C0B448E09B31'
 }
 foreach ($entry in $weights.GetEnumerator()){
   if((Get-FileHash -LiteralPath (Join-Path 'dist/models' $entry.Key)).Hash -ne $entry.Value){throw "Unexpected model $($entry.Key)"}
 }
 $version=([regex]::Match((Get-Content app/package.blood -Raw),'version:\s*"([0-9.]+)"')).Groups[1].Value
 if(!$version){throw 'Missing VOX package version'}
 $zip="VOX-Blood-D3D12-$version-Windows-x64.zip"
 if(Test-Path $zip){throw 'Use a new release filename or archive the old package first.'}
 $files=@(
   'VoxBlood.exe'
   'models/TinyASR-RU-IT-v2.tzf','models/en-ru-uk.tzf','models/silero_vad.onnx'
   'licenses/TinyASR-LICENSE.txt','licenses/Blood-LICENSE.txt','licenses/Silero-VAD-LICENSE.txt','licenses/Tabler-LICENSE.txt'
 )
 foreach($f in $files){
   if(!(Test-Path -LiteralPath "dist/$f" -PathType Leaf)){throw "Missing dist/$f. Run build.ps1 first."}
 }
 $archive=[IO.Compression.ZipFile]::Open((Join-Path $PWD $zip),'Create')
 try {
   foreach($f in $files){
     [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive,(Join-Path "$PWD\dist" $f),"VOX Blood D3D12/$f") | Out-Null
   }
 } finally {$archive.Dispose()}
 $archive=[IO.Compression.ZipFile]::OpenRead((Join-Path $PWD $zip))
 try{
   foreach($f in $files){
     $entry=$archive.GetEntry("VOX Blood D3D12/$f"); $stream=$entry.Open()
     try{if((Get-FileHash -InputStream $stream).Hash -ne (Get-FileHash -LiteralPath "dist/$f").Hash){throw "Mismatch $f"}}finally{$stream.Dispose()}
   }
 }finally{$archive.Dispose()}
 Get-Item $zip | Format-List FullName,Length
 Get-FileHash dist/VoxBlood.exe,$zip | Format-List Path,Hash
}finally{Pop-Location}
