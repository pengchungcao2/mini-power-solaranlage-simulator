param(
    [Parameter(Mandatory=$true)][string]$Folder,
    [string]$FFmpeg="ffmpeg"
)
$ErrorActionPreference="Stop"
$Folder=(Resolve-Path -LiteralPath $Folder).Path
Set-Location -LiteralPath $Folder
$free=Get-Content '00-Freies-Spiel.result.txt' -Raw
if($free -notmatch 'PASS mode=Free frames=(\d+) saved=(\d+)' -or [int]$Matches[1] -ne [int]$Matches[2]){throw 'Missing Free frames'}
$offset=[int]$Matches[1]
$last=$offset
$movie='Mini-Power-2027-Werkstatt'
$labels=@('Gartenzaun','Balkon','Fassade','Garten','Flachdach','Ziegeldach')
$marks=@(';FFMETADATA1','title=Mini Power Solaranlage Simulator 2027','[CHAPTER]','TIMEBASE=1/24','START=0',"END=$offset",'title=Freies Spiel')
$files=@("file '00-Freies-Spiel.mp4'")
$ends=@($last)
foreach($r in (Import-Csv 'levels.csv' -Encoding UTF8)){
    $i=[int]$r.level
    $first=$offset+[int]$r.begin
    if($first -ne $last -or $i -ne $files.Count -or $i -gt $labels.Count){throw 'Non-contiguous game log'}
    $last=$offset+1+[int]$r.last
    $clip='{0:D2}-{1}' -f $i,$labels[$i-1]
    $files+="file '$clip.mp4'"
    $marks+=@('[CHAPTER]','TIMEBASE=1/24',"START=$first","END=$last","title=$clip")
    $ends+=$last
}
if($ends.Count -ne 7){throw 'Incomplete campaign'}
$utf8=New-Object System.Text.UTF8Encoding($false)
[IO.File]::WriteAllLines("$Folder/full-list.txt",[string[]]$files,$utf8)
[IO.File]::WriteAllLines("$Folder/full-time.txt",[string[]]$marks,$utf8)
$ErrorActionPreference="Continue"
& $FFmpeg -hide_banner -loglevel warning -xerror -y -f concat -safe 0 -i 'full-list.txt' -f ffmetadata -i 'full-time.txt' -map 0:v:0 -map_metadata 1 -map_chapters 1 -c:v copy -movflags +faststart "$movie.mp4" 2> "$movie.encode.log"
if($LASTEXITCODE -ne 0){throw 'Cannot join the recordings'}
& $FFmpeg -hide_banner -xerror -y -threads 5 -i "$movie.mp4" -map 0:v:0 -vsync 0 -f framecrc 'full.crc' 2> "$movie.decode.log"
if($LASTEXITCODE -ne 0){throw 'Full decode failed'}
$ErrorActionPreference='Stop'
$report=Get-Content "$movie.decode.log" -Raw
$header=($report -split '(?m)^Stream mapping:',2)[0]
if($header -notmatch '1920x1080' -or $header -notmatch '24 fps' -or $header -match 'Audio:'){throw 'Video format'}
$chapters=[regex]::Matches($header,'Chapter #0:(\d+): start ([0-9.]+), end ([0-9.]+)')
if($chapters.Count -ne 7){throw 'Expected seven chapters'}
$expected=0
for($n=0;$n -lt 7;$n++){
    $c=$chapters[$n].Groups
    if([int]$c[1].Value -ne $n -or [math]::Round([double]$c[2].Value*24) -ne $expected -or [math]::Round([double]$c[3].Value*24) -ne $ends[$n]){throw "Chapter $n"}
    $expected=$ends[$n]
}
$num=0
foreach($line in [IO.File]::ReadLines("$Folder/full.crc")){
    if($line.StartsWith('#')){continue}
    $f=$line.Split(',')
    if($f.Count -lt 6 -or [int]$f[2] -ne $num -or [int]$f[3] -ne 1){throw "Frame discontinuity at $num"}
    $num++
}
if($num -ne $last){throw 'Wrong total frame count'}
Write-Output "PASS $num consecutive frames, $($chapters.Count) verified chapters, 24 fps, 1080p"
