param([Parameter(Mandatory)][string]$Directory)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$version=(Get-Content -LiteralPath "$root/VERSION" -Raw).Trim()
if ($version -notmatch '^[1-9]\d*\.\d{3}$'){throw 'Invalid version'}
$stem="Mini-Power-$version"
$html=Join-Path $Directory "$stem-Web.html"
$zip=Join-Path $Directory "$stem-Windows-Web.zip"
if(-not ([IO.File]::ReadAllText($html).Replace("\xB7","·").Contains("Mini Power · $version</div>"))){throw 'Wrong web version'}
Add-Type -AssemblyName System.IO.Compression.FileSystem
$archive=[IO.Compression.ZipFile]::OpenRead($zip)
try {
 $files=$archive.Entries.FullName
 $unique=[System.Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
 foreach($name in $files){
  if(!$unique.Add($name) -or $name -notmatch '^Windows/' -or $name -match '[\\:]|(^|/)\.\.(/|$)|(^|/)(Logs|Crashes|SaveGames|Berichte|Tours|Screenshots|Intermediate|DerivedDataCache)(/|$)|\.(sav|key|bak|dmp|pdb|pem|pdf|zip)$|(^|/)\.env|steam_appid\.txt'){throw "Unexpected file $name"}
  if($name -match '/Saved/' -and $name -notmatch '^Windows/Solarwerk/Saved/Config/Windows/(Engine|GameUserSettings)\.ini$'){throw "Unexpected saved data $name"}
 }
 foreach($name in @('Windows/Solarwerk.exe','Windows/Solarwerk/Binaries/Win64/Solarwerk.exe','Windows/SPIELSTART.txt','Windows/Mini-Power-Solaranlage-Simulator-2027-Web.html')){
  if(!$archive.GetEntry($name)){throw "Missing $name"}
 }
 function Get-BackupEntryHash([string]$Name){
  $stream=$archive.GetEntry("Windows/$Name").Open()
  try {return (Get-FileHash -InputStream $stream -Algorithm SHA256).Hash} finally {$stream.Dispose()}
 }
 if((Get-BackupEntryHash 'Mini-Power-Solaranlage-Simulator-2027-Web.html') -ne (Get-FileHash -LiteralPath $html).Hash){throw 'Web release differs from ZIP'}
 if((Get-BackupEntryHash 'Start-Sparsam.cmd') -ne (Get-FileHash -LiteralPath "$root/setup/Start-Sparsam.cmd").Hash){throw 'Safe start script differs from ZIP'}
 if((Get-BackupEntryHash 'SPIELSTART.txt') -ne (Get-FileHash -LiteralPath "$root/setup/SPIELSTART.txt").Hash){throw 'Version guide differs from ZIP'}
 $stream=$archive.GetEntry('Windows/Solarwerk/Binaries/Win64/Solarwerk.exe').Open()
 try {
  $needle=[Text.Encoding]::Unicode.GetBytes("Simulator 2027   ·   $version   ·   F2")
  $pattern=[Convert]::ToHexString($needle)
  $chunk=[byte[]]::new(524288)
  $seen=$false
  $tail=''
  while(($length=$stream.Read($chunk,0,$chunk.Length)) -gt 0){
   $piece=$tail+[Convert]::ToHexString($chunk,0,$length)
   if($piece.Contains($pattern)){$seen=$true;break}
   $tail=$piece.Substring([Math]::Max(0,$piece.Length-$pattern.Length))
  }
  if(!$seen){throw 'Verify the Windows settings version in the packaged executable'}
 }finally{$stream.Dispose()}
 Write-Output "Version $version verified in web, guide and Windows. $($files.Count) paths checked."
} finally {$archive.Dispose()}
