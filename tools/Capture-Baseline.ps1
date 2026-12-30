param([string]$Editor="$HOME\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe",
      [string]$Destination="")
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/..").Path
$dest=if($Destination){[IO.Path]::GetFullPath($Destination)}else{"$root/research/art/baseline"}
$work="$root/UE5/Saved/BaselineRuns/$([guid]::NewGuid().ToString('N'))"
New-Item -ItemType Directory -Path $work | Out-Null
$shots=[ordered]@{
    '01-menu'='menu'
    '02-equipment'='menu -SolarEquipment'
    '03-ladder'='ladder'
    '04-score'='success'
    '05-morning'='success -SolarMorning'
    '06-comparison'='success -SolarThree'
    '07-expansion'='success -SolarExpand'
    '08-phone'='phone'
    '09-meter'='phone -SolarSetupMeter'
    '10-settings'='menu -SolarSettings'
}
if(Test-Path "$dest/comparison-cameras.csv"){throw 'Existing camera baseline'}
foreach($name in @($shots.Keys)+@('frames')){
    if((Test-Path "$dest/$name.png") -or (Test-Path "$dest/$name.csv")){throw "Existing baseline: $name"}
}
$rows=foreach($name in $shots.Keys){
    $log="$work/$name.log"
    $argsList=@()
    if([IO.Path]::GetFileName($Editor) -like 'UnrealEditor*'){$argsList+=('"{0}/UE5/Solarwerk.uproject"' -f $root)}
    $argsList+=@('-game','-unattended','-corelimit=4','-nosplash','-nosound','-RenderOffscreen','-windowed','-ForceRes','-ResX=1920','-ResY=1080','-SolarStyle=Default',"-SolarCapture=$($shots[$name])",("-abslog=""$log"""),("-UserDir=""$work/user"""))
    $proc=Start-Process -FilePath $Editor -ArgumentList $argsList -WorkingDirectory "$root/UE5" -WindowStyle Hidden -PassThru
    # Some UE offscreen sessions stall in Slate teardown after the PNG
    # and CSV have both been flushed. Bound just this child process.
    $timer=[Diagnostics.Stopwatch]::StartNew()
    $lateExit=$false
    while(!$proc.WaitForExit(500)){
        if($timer.Elapsed.TotalMinutes -gt 5){$proc.Kill(); throw "Timed out: $log"}
        if((Test-Path $log) -and (Select-String -LiteralPath $log -SimpleMatch 'SolarCapture complete:' -Quiet)){
            if(!$proc.WaitForExit(10000)){
                if(!(Select-String -LiteralPath $log -SimpleMatch 'Slate User Destroyed' -Quiet)){continue}
                Write-Warning "$name finished rendering but stalled closing Slate"
                $lateExit=$true
                $proc.Kill()
                $proc.WaitForExit()
            }
            break
        }

    }
    $done=Select-String -LiteralPath $log -Pattern 'SolarCapture complete: (.+)$'
    if((!$lateExit -and $proc.ExitCode -ne 0) -or !$done){throw "Capture failed for $name. See $log"}
    $folder=$done.Matches[0].Groups[1].Value.Trim()
    $row=Import-Csv "$folder/frames.csv"
    $view=$shots[$name].Split(' ')[0]
    if($row.view -ne $view -or $row.width -ne 1920 -or $row.height -ne 1080 -or $row.missing_materials){throw "Unexpected frame $name"}
    foreach($key in 'camera_x_cm','camera_y_cm','camera_z_cm','hfov','sun_elevation_deg','sun_yaw_deg'){
        if($row.$key -notmatch '^-?\d+(\.\d+)?$'){throw "Missing $key in $name"}
    }
    $png=[IO.File]::ReadAllBytes("$folder/$view.png")
    if($png.Length -lt 45 -or [BitConverter]::ToString($png,0,8) -ne '89-50-4E-47-0D-0A-1A-0A' -or
       [BitConverter]::ToString($png,16,8) -ne '00-00-07-80-00-00-04-38' -or
       [BitConverter]::ToString($png,$png.Length-8,8) -ne '49-45-4E-44-AE-42-60-82'){
        throw "Invalid or incomplete 1920x1080 PNG for $name"
    }
    [IO.File]::WriteAllBytes("$work/$name.png",$png)
    if($name -eq '06-comparison'){
        $lenses=Select-String -LiteralPath $log -Pattern 'SolarLabCamera ([0-2],[-0-9.,]+)' | ForEach-Object {$_.Matches[0].Groups[1].Value} | Select-Object -Last 3
        if($lenses.Count -ne 3){throw 'Missing comparison cameras'}
        @('column,camera_x_cm,camera_y_cm,camera_z_cm,pitch,yaw,hfov')+$lenses | Set-Content "$work/comparison-cameras.csv" -Encoding ascii
    }
    $row.view=$name
    $row
}
$rows | Export-Csv "$work/frames.csv" -NoTypeInformation -Encoding UTF8
[IO.Directory]::CreateDirectory($dest) | Out-Null
foreach($name in $shots.Keys){[IO.File]::Copy("$work/$name.png","$dest/$name.png")}
[IO.File]::Copy("$work/frames.csv","$dest/frames.csv")
[IO.File]::Copy("$work/comparison-cameras.csv","$dest/comparison-cameras.csv")
