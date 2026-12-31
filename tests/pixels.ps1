# Compare the application area only. The wallpaper does not count toward the score.
# -Exact retains the strict pixel comparison for builds using identical renderers.
param([switch]$Exact,[switch]$Software)
$ErrorActionPreference='Stop'
Push-Location "$PSScriptRoot\.."
try {
 Add-Type -AssemblyName System.Drawing
 $target=if($Software){"comparison-software"}else{"comparison"}
 $log=if($Software){"build/pixel-diff-software.txt"}else{"build/pixel-diff.txt"}
 $images=@(Get-ChildItem "$target/*-blood.png")
 if($images.Count -ne 17){throw 'Run tests/compare.ps1 first'}
 $failed=$false
 $scores=foreach($f in $images){
   $a=[Drawing.Bitmap]::new($f.FullName)
   $b=[Drawing.Bitmap]::new($f.FullName.Replace('-blood.png','-original.png'))
   try {
     if($a.Width -ne 1800 -or $a.Height -ne 1260 -or $b.Size -ne $a.Size){throw "Size mismatch $f"}
     if((Get-Content "$($f.FullName).txt" -Raw) -notmatch 'Blood UI Direct3D 12 warp=[01] removed=0 errors=0'){throw "Backend check failed $f"}
     $area=if($Exact){[Drawing.Rectangle]::new(0,0,1800,1260)}else{[Drawing.Rectangle]::new(323,150,1155,750)}
     $ba=foreach($img in $a,$b){
       $d=$img.LockBits($area,[Drawing.Imaging.ImageLockMode]::ReadOnly,[Drawing.Imaging.PixelFormat]::Format32bppArgb)
       try{
         $buf=[byte[]]::new($area.Width*4*$area.Height)
         for($y=0;$y -lt $area.Height;$y++){[Runtime.InteropServices.Marshal]::Copy([IntPtr]::Add($d.Scan0,($y*$d.Stride)),$buf,$y*$area.Width*4,$area.Width*4)}
         ,$buf
       }finally{$img.UnlockBits($d)}
     }
     $bits=[System.Collections.BitArray]::new($ba[0])
     $null=$bits.Xor([System.Collections.BitArray]::new($ba[1]))
     $diff=[int[]]::new($bits.Length/32)
     $bits.CopyTo($diff,0)
     $n=($diff -ne 0).Count
     # Check the heading for light glyphs. A background drawn above the text broke this once.
     $bright=0
     for($y=185;$y -lt 225;$y+=2){
       for($x=650;$x -lt 1050;$x+=2){
         if($a.GetPixel($x,$y).G -gt 155){$bright++}
       }
     }
     if($bright -lt 35 -or ($Exact -and $n -ne 0)){$failed=$true}
     "$($f.Name) changed=$n/$($diff.Length) title_samples=$bright"
   }finally{$a.Dispose();$b.Dispose()}
 }
 $scores | Tee-Object $log
 if($failed){throw 'Visual check failed'}
}finally{Pop-Location}
