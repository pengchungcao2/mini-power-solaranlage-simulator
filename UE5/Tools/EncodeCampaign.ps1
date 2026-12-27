param(
    [Parameter(Mandatory=$true)][string]$Source,
    [Parameter(Mandatory=$true)][string]$Output,
    [string]$FFmpeg="ffmpeg",
    [switch]$Follow
)
# Consume verified UE frames in the order written, including the unlock screens and final settlement.
$ErrorActionPreference="Stop"
$Source=(Resolve-Path -LiteralPath $Source).Path
$Output=[IO.Directory]::CreateDirectory($Output).FullName
$labels=@('Gartenzaun','Balkon','Fassade','Garten','Flachdach','Ziegeldach')
$movie="Mini-Power-2027-Karriere"
$meta=";FFMETADATA1"+[Environment]::NewLine
$meta+="title=Mini Power Solaranlage Simulator 2027 - Karriere"+[Environment]::NewLine
$queue=""
$next=0
$deadline=[DateTime]::Now.AddHours(1)
$utf8=New-Object System.Text.UTF8Encoding($false)
function Wait-Capture {
    if(!$Follow -or [DateTime]::Now -gt $deadline){throw "Capture incomplete in $Source"}
    if((Test-Path -LiteralPath "$Source/result.txt") -and (Get-Content -Raw -LiteralPath "$Source/result.txt") -match 'FAIL'){throw "UE capture failed"}
    Start-Sleep -Seconds 4
}
function Test-Playback([string]$Name,[int]$Count){
    $ErrorActionPreference="Continue"
    & $FFmpeg -hide_banner -xerror -threads 4 -i "$Output/$Name.mp4" -map 0:v:0 -vsync 0 -f null - 2> "$Output/$Name.decode.log"
    if($LASTEXITCODE -ne 0){throw "Decoder reported an error in $Name"}
    $report=Get-Content "$Output/$Name.decode.log" -Raw
    if(!($report -match ('frame=\s*'+$Count+'\s')) -or !($report -match '24 fps')){ throw "$Name failed frame-count or rate check" }
    # FFmpeg also prints chapters for its null output. Inspect just the source metadata.
    if($Name -eq $movie){
        $header=($report -split '(?m)^Stream mapping:',2)[0]
        $chapters=[regex]::Matches($header,'Chapter #0:(\d+): start ([0-9.]+), end ([0-9.]+)')
        $boundaries=@(Import-Csv -LiteralPath "$Output/levels.csv")
        if($chapters.Count -ne 6 -or $boundaries.Count -ne 6){throw 'Expected six chapters'}
        for($idx=0;$idx -lt 6;$idx++){
            $c=$chapters[$idx].Groups
            $row=$boundaries[$idx]
            if([int]$c[1].Value -ne $idx -or [math]::Round(24*[double]$c[2].Value) -ne [int]$row.begin -or
                [math]::Round(24*[double]$c[3].Value) -ne (1+[int]$row.last)){throw "Chapter timestamp mismatch at $idx"}
        }
    }
    Write-Output "$Name PASS $Count frames"
}
for($i=0;$i -lt 6;$i++){
    while($true){
        $rows=@()
        if(Test-Path -LiteralPath "$Source/levels.csv"){$rows=@(Import-Csv -LiteralPath "$Source/levels.csv")}
        if($i -lt $rows.Count -and $rows[$i].unlocked){
            $r=$rows[$i]
            $first=[int]$r.begin
            $last=[int]$r.last
            if((Test-Path -LiteralPath ("$Source/frame-{0:D6}.jpg" -f ($last+1))) -or (Test-Path -LiteralPath "$Source/result.txt")){break}
        }
        Wait-Capture
    }
    if([int]$r.level -ne $i+1 -or $first -ne $next -or $last -le $first -or [int]$r.unlocked -ne $i+1){throw "Invalid boundary or unlock at $i"}
    $count=$last-$first+1
    $next=$last+1
    for($n=$first;$n -le $last;$n++){
        $frame=[IO.FileInfo]::new(("$Source/frame-{0:D6}.jpg" -f $n))
        if(!$frame.Exists -or $frame.Length -lt 10000){throw "Invalid UE frame $n"}
    }
    $name=('{0:D2}-{1}' -f ($i+1),$labels[$i])
    $queue+="file '$name.mp4'"+[Environment]::NewLine
    $meta+=(@('[CHAPTER]','TIMEBASE=1/24',"START=$first","END=$next","title=$name","") -join [Environment]::NewLine)
    $ErrorActionPreference="Continue"
    & $FFmpeg -y -loglevel error -framerate 24 -start_number $first -i "$Source/frame-%06d.jpg" -frames:v $count -threads 4 -vf 'scale=in_range=full:out_range=tv:out_color_matrix=bt709' -c:v libx264 -preset fast -crf 16 -colorspace bt709 -color_trc bt709 -color_primaries bt709 -pix_fmt yuv420p -video_track_timescale 24000 -movflags +faststart -an "$Output/$name.mp4" 2> "$Output/$name.encode.log"
    if($LASTEXITCODE -ne 0){throw "Video encode failed at $name"}
    $ErrorActionPreference="Stop"
    Test-Playback $name $count
}
while(!(Test-Path -LiteralPath "$Source/result.txt")){Wait-Capture}
$summary=Get-Content "$Source/result.txt" -Raw
if($summary -notmatch "PASS mode=Campaign frames=$next saved=$next "){throw $summary}
if([IO.Directory]::GetFiles($Source,"frame-*.jpg").Count -ne $next){throw 'Unexpected number of source frames'}
$lines=[IO.File]::ReadAllLines("$Source/input.csv")
if($lines.Count -ne $next+1){throw 'Incomplete input log'}
for($n=0;$n -lt $next;$n++){
    if(!$lines[$n+1].StartsWith("$n,")){throw "Mismatched input log at $n"}
}
foreach($item in 'result.txt','levels.csv','input.csv'){Copy-Item -LiteralPath "$Source/$item" -Destination "$Output/$item"}
[IO.File]::WriteAllText("$Output/queue.txt",$queue,$utf8)
[IO.File]::WriteAllText("$Output/chapters.txt",$meta,$utf8)
$ErrorActionPreference="Continue"
& $FFmpeg -y -loglevel error -f concat -safe 0 -i "$Output/queue.txt" -f ffmetadata -i "$Output/chapters.txt" -map 0:v:0 -map_metadata 1 -map_chapters 1 -c:v copy -movflags +faststart "$Output/$movie.mp4" 2> "$Output/$movie.encode.log"
if($LASTEXITCODE -ne 0){throw 'Joining chapters failed'}
Test-Playback $movie $next
$summary
