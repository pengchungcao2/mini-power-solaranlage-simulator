param([Parameter(Mandatory=$true)][string]$Game,
      [Parameter(Mandatory=$true)][string]$Destination)
# Exercise normal startup in a packaged development build. DEFER sends
# input only to the local player of this offscreen Unreal instance.
$ErrorActionPreference='Stop'
$app=(Resolve-Path -LiteralPath $Game).Path
if([IO.Path]::GetFileName($app) -ne 'Solarwerk.exe'){throw 'Expected Solarwerk.exe'}
$folder=[IO.Path]::GetFullPath($Destination)
if(Test-Path -LiteralPath $folder){throw 'Use an unused output directory'}
New-Item $folder -ItemType Directory | Out-Null
function Test-GuideSession([string]$Profile,[string]$Run,[string[]]$Keys,[int]$Mode,[int]$Seen){
    $user=Join-Path $folder $Profile
    $log=Join-Path $folder "$Run.log"
    if(!(Test-Path -LiteralPath $user)){New-Item $user -ItemType Directory | Out-Null}
    $before=@(Get-ChildItem $user -Recurse -Filter 'ScreenShot*.png').Count
    $commands=@(('DEFER '*4)+'Shot')
    $frame=8
    foreach($key in $Keys){
        $commands+=(('DEFER '*$frame)+"Input.+key $key")
        $commands+=(('DEFER '*($frame+1))+"Input.-key $key")
        $commands+=(('DEFER '*($frame+4))+'Shot')
        $frame+=7
    }
    $options=@('-game','-unattended','-nosound','-nosplash','-corelimit=4','-RenderOffscreen',
        '-windowed','-ForceRes','-ResX=1280','-ResY=720','-Seconds=14',
        ('-abslog="'+$log+'"'),('-UserDir="'+$user+'"'),('-ExecCmds="'+($commands -join ',')+'"'))
    $process=Start-Process -FilePath $app -ArgumentList $options -WorkingDirectory (Split-Path $app) -WindowStyle Hidden -PassThru
    if(!$process.WaitForExit(240000) -or $process.ExitCode -ne 0){throw "Startup failed. See $log"}
    $ini=Get-Content -LiteralPath "$user/Saved/Config/SolarwerkPreferences.ini"
    $shots=@(Get-ChildItem $user -Recurse -Filter 'ScreenShot*.png').Count-$before
    if($shots -ne $Keys.Count+1 -or "GuideMode=$Mode" -notin $ini -or "GuideTips=$Seen" -notin $ini){
        throw "Unexpected guide state or missing frames. See $log"
    }
    Write-Output "PASS $Run  mode=$Mode  seen=$Seen  frames=$shots"
}
# The second run must enter the location screen without the introduction
# or the previously closed tip, so one Escape returns to the home screen.
Test-GuideSession guided first @('Enter','Enter','Enter','Enter','Enter','Right','Escape') 1 1
Test-GuideSession guided returning @('Enter','Escape','F2','G','F1') 2 1
Test-GuideSession expert skip @('F10','F10','Escape','Down','Enter','Enter') 2 0
