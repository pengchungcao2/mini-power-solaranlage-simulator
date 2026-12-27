# Local QA only. No signing, upload or production path is used.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$QaRoot,
    [Parameter(Mandatory)][ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Name,
    [switch]$Smoke
)
$ErrorActionPreference='Stop'
$root=(Get-Item -LiteralPath $QaRoot).FullName
$candidate=(Get-Item -LiteralPath (Join-Path $root "Work/$Name")).FullName
if((Get-Item -LiteralPath $candidate).Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'Use a local QA working directory.'}
$stage=Join-Path $candidate 'Windows'
$logs=Join-Path $candidate 'Logs'
$source=Join-Path $root 'Windows'
$launch='Solarwerk/Binaries/Win64/Solarwerk-Win64-Shipping.exe'
$target=Join-Path $candidate 'Objects/Solarwerk-Win64-Shipping.exe'
$checks=Join-Path $PSScriptRoot 'Check-ShippingPaths.py'
$build=Get-Content -LiteralPath "$logs/Build.json" -Raw | ConvertFrom-Json
$manifest=Import-Csv -LiteralPath "$root/Logs/Windows.csv"
if(Test-Path -LiteralPath $stage){throw 'Use an unused QA output name.'}
if(($manifest.Path -notcontains $launch) -or ((Get-FileHash -LiteralPath $target).Hash -ne $build.candidate_sha256)){throw 'Candidate does not match the new build.'}
$remaining=@{}
foreach($entry in $manifest){
    $rel=$entry.Path.Replace('\','/')
    if($rel -match '(^|/)(Saved|SaveGames|Logs|Crashes|Tests?|Intermediate|Debug|Tours|Users|\.{1,2})(/|$)|\.(pdb|sav|swa|xml|dmp|log|html|py|ps1|zip|obj|bak|key|pem)$|:' -or [IO.Path]::IsPathRooted($rel)){throw 'Unexpected file in manifest.'}
    if($remaining.ContainsKey($rel)){throw 'Duplicate manifest entry.'}
    $remaining[$rel]=$entry
}
$files=Get-ChildItem -LiteralPath $source -Force -File -Recurse
if($files.Count -ne $manifest.Count){throw 'Unexpected base package contents.'}
foreach($file in $files){
    $rel=$file.FullName.Substring($source.Length+1).Replace('\','/')
    if(!$remaining.ContainsKey($rel)){throw "Unexpected file $rel"}
    $entry=$remaining[$rel]
    $remaining.Remove($rel)
    if((Get-FileHash -LiteralPath $file.FullName).Hash -ne $entry.SHA256){throw "Changed input $rel"}
    $from=$file.FullName
    if($rel -eq $launch){
        if($entry.SHA256 -ne $build.source_sha256){throw 'Wrong source build.'}
        $from=$target
        $entry.Bytes=$build.bytes
        $entry.SHA256=$build.candidate_sha256
    }
    $dest=Join-Path $stage $rel
    [IO.Directory]::CreateDirectory((Split-Path -Parent $dest)) | Out-Null
    Copy-Item -LiteralPath $from -Destination $dest
    if((Get-FileHash -LiteralPath $dest).Hash -ne $entry.SHA256){throw "Unverified staged file $rel"}
}
if($remaining.Count){throw 'Incomplete candidate.'}
$manifest|Export-Csv -LiteralPath "$logs/Windows.csv" -Encoding utf8
python $checks $stage | Tee-Object -FilePath "$logs/PathCheck.json"
if($LASTEXITCODE -ne 0){throw 'Embedded path check failed.'}
if($Smoke){
    $qaSmoke=Join-Path $root 'Smoke.ps1'
    if(!(Test-Path -LiteralPath $qaSmoke -PathType Leaf)){throw 'QA smoke runner missing.'}
    Copy-Item -LiteralPath $qaSmoke -Destination "$candidate/Smoke.ps1"
    & "$candidate/Smoke.ps1" -Mode Settings
}
