param([Parameter(Mandatory=$true)][string]$Runtime,[Parameter(Mandatory=$true)][string]$Destination,[string]$Log="ue-capture.log")
$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath $Runtime).Path
$logFile=if([IO.Path]::IsPathRooted($Log)){$Log}else{Join-Path $root $Log}
$trace=[IO.File]::ReadAllLines($logFile)
$end=($trace | Select-String 'SolarCapture complete: (.*)$'|Select-Object -Last 1)
if(!$end){throw 'No finished recording'}
$folder=(Resolve-Path -LiteralPath $end.Matches[0].Groups[1].Value.Trim()).Path
if(!$folder.StartsWith((Join-Path $root 'Saved\Screenshots\'),[StringComparison]::OrdinalIgnoreCase) -or $folder -match 'Fallback'){throw 'Not a game screenshot directory'}
$manifest=Join-Path $folder 'frames.csv'
$frames=Import-Csv $manifest
if(!($trace -match 'SolarCapture saved') -or ($trace -match 'SolarCapture aborted|Fatal error|SolarCapture missing materials|SolarModel fallback')){throw 'Capture incomplete'}
$preview=@('house','roof','balcony','wire','plan','dusk','empty','arrival','lift','yard','unpack','cart','unboxing','solar','success','menu','bungalow','duplex','townhouse','apartment','villa','career','ladder','hoist','clamp','phone','careerEnd','night','portrait','tiller','stride','canopy','valley')
if($frames.Count -ne $preview.Count){throw "Expected $($preview.Count) view records"}
Add-Type -AssemblyName System.Drawing
$checks=foreach($name in $preview){
 $f=@($frames|Where-Object view -eq $name)
 if($f.Count -ne 1 -or $f[0].engine -notlike '5.9*' -or ($f[0].missing_materials -and $f[0].missing_materials -ne '0')){throw "View or materials issue in $name"}
 $source=Join-Path $folder ($name+'.png')
 $bmp=[System.Drawing.Bitmap]::new($source)
 try{
   if($bmp.Width -ne [int]$f[0].width -or $bmp.Height -ne [int]$f[0].height){throw "Wrong size of $name"}
   $colors=[Collections.Generic.HashSet[int]]::new()
   for($y=15;$y -lt $bmp.Height;$y+=23){for($x=13;$x -lt $bmp.Width;$x+=23){[void]$colors.Add($bmp.GetPixel($x,$y).ToArgb())}}
   if($colors.Count -lt 100){throw "Possible blank frame $name"}
   [pscustomobject]@{view=$name;width=$bmp.Width;height=$bmp.Height;sampleColors=$colors.Count;sha256=(Get-FileHash -LiteralPath $source).Hash}
 } finally {$bmp.Dispose()}
}
if(($checks.sha256 | Sort-Object -Unique).Count -ne $preview.Count){throw 'Duplicate view'}
[void][IO.Directory]::CreateDirectory($Destination)
Copy-Item -LiteralPath $manifest -Destination $Destination
foreach($name in $preview){Copy-Item -LiteralPath (Join-Path $folder ($name+'.png')) -Destination $Destination}
$trace|Where-Object {$_ -match 'LogTemp: Display: SolarCapture (waiting|saved|complete|playthrough)' -or $_ -match 'LogCsvProfiler: Display: Metadata set : (engineversion|gpu|rhiname)=|LogD3D12RHI: Display: Creating D3D12|LogRHI: +Name: |LogD3D12RHI: Chosen D3D12 Adapter|LogInit: Engine Version:'}|ForEach-Object {$_.Replace($folder,'<capture>').Replace($folder.Replace('\','/'),'<capture>')} | Set-Content -Encoding utf8 -LiteralPath (Join-Path $Destination 'engine.txt')
$checks | ConvertTo-Json | Set-Content -Encoding utf8 -LiteralPath (Join-Path $Destination 'checks.json')
$checks|Format-Table view,width,height,sampleColors