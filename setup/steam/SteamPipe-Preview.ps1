# Generate a preview-only SteamPipe manifest for the verified, isolated Windows build.
[CmdletBinding()]
param(
 [Parameter(Mandatory)][uint32]$AppID,
 [Parameter(Mandatory)][uint32]$DepotID
)
$ErrorActionPreference='Stop'
if(!$AppID -or !$DepotID -or $AppID -eq $DepotID){throw "Check the assigned AppID and Windows DepotID."}
$content=Join-Path $PSScriptRoot 'Windows'
$files=@(Get-ChildItem -LiteralPath $content -Force -Recurse -File)
$hashes=Import-Csv -LiteralPath (Join-Path $PSScriptRoot 'Windows.csv')
if(!$files.Count -or $files.Count -ne $hashes.Count){throw 'Only the verified clean Windows folder can be used.'}
$actual=@{}
foreach($file in $files){
 $subPath=$file.FullName.Substring($content.Length+1)
 if($subPath -match '(?i)(^|\\)(SaveGames|Logs|Crashes|Tours|Berichte|DerivedDataCache|Screenshots|Intermediate)(\\|$)|\.(sav|log|pdb|bak|dmp|key|pem|html|zip)$|steam_appid\.txt$'){throw "Unexpected file $subPath"}
 $actual[$subPath]=(Get-FileHash -LiteralPath $file.FullName).Hash
}
foreach($entry in $hashes){
 if($actual[$entry.Path] -ne $entry.SHA256){throw "Content changed $($entry.Path)"}
 $actual.Remove($entry.Path)
}
if($actual.Count){throw 'Unexpected files'}
$cache=Join-Path $PSScriptRoot 'BuildCache'
New-Item $cache -ItemType Directory -Force | Out-Null
$out=Join-Path $PSScriptRoot "Preview-$AppID-$DepotID.vdf"
if(Test-Path -LiteralPath $out){throw 'Preview already exists.'}
$manifest=@"
"AppBuild"
{
 "AppID" "$AppID"
 "Desc" "Solarwerk 1.011 Windows"
 "Preview" "1"
 "ContentRoot" ".\Windows"
 "BuildOutput" ".\BuildCache"
 "Depots"
 {
  "$DepotID"
  {
   "FileMapping"
   {
    "LocalPath" "*"
    "DepotPath" "."
    "recursive" "1"
   }
  }
 }
}
"@
[IO.File]::WriteAllText($out,$manifest,[Text.UTF8Encoding]::new($false))
Write-Output "Verified $($files.Count) files. Preview only $out"
