<#
.SYNOPSIS
In an x64 Developer PowerShell for VS, run
    & ./UE5/Tests/CheckProductOverlaps.ps1
.DESCRIPTION
Geometry regression for installed and moving equipment. The native recorder
replays the game's actual pending Part/Beam calls and treats cubes as
oriented boxes, cylinders as smooth elliptical cylinders and spheres as
ellipsoids. It tests the devices, trial housings, AC stores, expansion
modules and kit batteries against the support rack and installed cable
segments. The roof includes its membrane and the front slope's pan geometry.
For facade and indoor furniture it uses conservative envelopes, labelled
"envelope" on any hits. These would need manual mesh confirmation.

The CSV lower_mm and upper_mm give the translation needed to separate
the deepest convex primitive pair, not the thickness of a material. World
coordinates are in centimetres. The primitive numbers are zero-based in
recorder order for that exact fixture. The all_part_pairs column lists
every device/context primitive pair exceeding 5 mm. Intentional overlaps
at plugs or mountings are retained for review. The smooth shapes do not
reproduce the polygon faceting of a particular engine LOD.

The coverage file includes every attempted placement. "no-placement"
means no position was returned by the regular Build::placeUnit test.
The installed matrix covers one completed layout per available mount and
fixture, not all drag positions, user floor plans or weather. The separate
service matrix samples unpacking, isolation and placement of compatible
packs and docked heads. The AC check follows the grid pin into each
inlet. These exclude hands, transport and electrical commissioning.
Overlap-faces reports coincident, differently painted box surfaces in the
mount frame. This tests geometric risk, not the output of a GPU.
The park is outside the two residential roof cases. The AC retrofit uses
the HMS-800 as its common PV source. BP1600 has no compatible home unit
in stackLimit and is not forced into an unsupported combination.
The camera presets consume overlap-close.csv from the UE project root.
#>
param([string]$Out=(Join-Path $PSScriptRoot '../../research/art/captures/produkte'),
      [string]$Scratch=(Join-Path $env:TEMP 'Solarwerk-ProductCheck'))
$ErrorActionPreference='Stop'
$Out=[IO.Path]::GetFullPath($Out)
$Scratch=[IO.Path]::GetFullPath($Scratch)
$Source=(Resolve-Path "$PSScriptRoot/../Source/Solarwerk").Path
foreach($dir in @($Out,$Scratch)){[void][IO.Directory]::CreateDirectory($dir)}
function ReadPainterSource([string]$name){
    return [IO.File]::ReadAllText("$Source/$name").Replace("`r","")
}
function ExtractPainterBlock([string]$original,[string]$first,[string]$after){
    $start=$original.IndexOf($first,[StringComparison]::Ordinal)
    if($start -lt 0){throw "Missing painter $first"}
    $stop=$original.IndexOf($after,$start+$first.Length,[StringComparison]::Ordinal)
    if($stop -lt 0){throw "Missing end of painter $first"}
    return $original.Substring($start,$stop-$start)
}
# Instrument private copies only. Stop on changed anchors, never silently
# run a reduced set of model calls after a source refactor.
function AddPartScope([string]$txt,[string]$at,[string]$prefix){
    $index=$txt.IndexOf($at,[StringComparison]::Ordinal)
    if($index -lt 0){throw "Missing part scope $at"}
    return $txt.Insert($index,$prefix)
}
$art=ReadPainterSource 'SolarArt.cpp'
$device=ReadPainterSource 'SolarDevices.inl'
$max=ReadPainterSource 'SolarMaxArt.inl'
$ac=ExtractPainterBlock (ReadPainterSource 'SolarACStorage.inl') '// The AC branch' '// Show indoor work'
$upgrade=ReadPainterSource 'SolarUpgradeScene.inl'
$upgrade=AddPartScope $upgrade 'const bool AE=Dock==0;' 'Scope hub(*this,"power-dock");'
$upgrade=AddPartScope $upgrade 'const int Dock=B.dock;' 'Scope dockSupport(*this,"dock-support");'
$lead=ReadPainterSource 'SolarACScene.inl'
$device=AddPartScope $device 'const int Id=Sample?' 'Scope body(*this,"unit"+std::to_string(MountedStation));'
$device=AddPartScope $device 'auto Point=[&](double X,double Y,double Z){return P(DockedMax?' 'role="rack";'
$device=AddPartScope $device 'SolarMaxUnit(Bottom,Rot,false,' 'role="unit"+std::to_string(MountedStation);'
$device=AddPartScope $device 'const double RailTop=Plinth-' 'role="rack";'
$device=AddPartScope $device 'UpgradeModule(At(B.pack==solar::venusDPack?' '{Scope pack(*this,"pack"+std::to_string(I+1));'
$device=AddPartScope $device 'Shift=Lift;' '}'
$device=AddPartScope $device 'if(const auto* TrialModel=B.labModel()' 'role=TrialCabinet?std::string("trial-ac-")+B.labModel()->key:"unit"+std::to_string(MountedStation);'
$lead=AddPartScope $lead 'const auto Grid=solar::labGridPort(Model);' 'Scope acWire(*this,"cable-ac-trial");'
$device=AddPartScope $device 'for(double J:{-24.,24.})' 'Scope bankRack(*this,"rack-luna");'
# The foot is part of the LUNA wall mount. Test it separately against
# the inverter mount and the entire wiring run, including the BAT duct.
$device=AddPartScope $device 'Block(3.5,Bank+J,-1.2,37.,2.6,2.4,Zinc);' '{Scope foot(*this,"rack-luna-arm");'
$device=AddPartScope $device 'for(double Z:{LidZ*.5,LidZ-4.5})' '}'
$device=AddPartScope $device 'const double StartY=SunPort(' 'Scope batteryLead(*this,"cable-bat");'
$device=AddPartScope $device 'const double Z=21.+J*36.;' 'Scope bankPiece(*this,"LUNA"+std::to_string(J+1));'
$device=AddPartScope $device 'Case(-1.5,Bank,LidZ,' 'Scope controller(*this,"LUNA-C1");'
$device=AddPartScope $device 'const double Z=17.1+J*24.1;' 'Scope bankPiece(*this,"HIT-pack"+std::to_string(J+1));'
$device=AddPartScope $device 'const double PadX=' 'Scope stand(*this,"rack");'
# The two mounting arms are welded to the crossbar. The strain relief
# at the microinverter's mounting foot joins its internal and exterior cord.
# Neither is part of the enclosure.
$device=$device.Replace('if(!Sample)Block(8.02,S*7.31,44.,17.08,1.56,2.1,Iron);',
    'if(!Sample){Scope arm(*this,"rack");Block(8.02,S*7.31,44.,17.08,1.56,2.1,Iron);}')
$device=$device.Replace('if(!Sample)Block((16.59+Back)*.5,S*8.15,Z0,16.61-Back,1.71,2.72,Iron);',
    'if(!Sample){Scope arm(*this,"rack");Block((16.59+Back)*.5,S*8.15,Z0,16.61-Back,1.71,2.72,Iron);}')
$device=$device.Replace('if(!Sample)Block((16.59+Back)*.5,S*5.7,Z0,16.61-Back,1.71,2.72,Iron);',
    'if(!Sample){Scope arm(*this,"rack");Block((16.59+Back)*.5,S*5.7,Z0,16.61-Back,1.71,2.72,Iron);}')
$device=$device.Replace('Block(14.,16.,4.18,6.7,3.34,3.21,Carbon);',
    '{Scope gland(*this,"cable-ac");Block(14.,16.,4.18,6.7,3.34,3.21,Carbon);}')
if([regex]::Matches($device,'Scope arm').Count -ne 3 -or [regex]::Matches($device,'Scope gland').Count -ne 2){
    throw 'Missing microinverter bracket or strain relief'
}
$device=[regex]::Replace($device,'(auto Cord=\[&\]\([^\n]*\)\s*\{)','$1 Scope lead(*this,"cable-internal");')
if(!$device.Contains('Scope lead')){throw 'Missing internal cord painter'}
$max=AddPartScope $max 'SolarMaxPack(Bottom+Q.RotateVector' '{Scope extra(*this,"pack"+std::to_string(I+1));'
$max=AddPartScope $max 'const auto Head=Bottom+' '}'
$device=$device.Replace('#include "SolarMaxArt.inl"',$max)
$ac=AddPartScope $ac 'ACStoreUnit(B.acStore,' 'role="ac-unit";'
# One or more STREAM towers can share a Gateway. Count each physical
# module in drawing order, including all additional AB3000X layers.
$ac=AddPartScope $ac 'UpgradeModule(Base+Q.RotateVector({ACModuleX(Id)' '{Scope extra(*this,"pack"+std::to_string(++acPackSerial));'
$ac=AddPartScope $ac 'Base+=Q.GetAxisZ()*ACStackRise(Id,Packs);' '}'
$ac=AddPartScope $ac 'if(Layer>0){' 'Scope extra(*this,Layer>0 && role=="ac-unit"?"pack"+std::to_string(++acPackSerial):role);'
$ac=AddPartScope $ac 'ACStoreStand(B.acStore,' 'role="rack-ac";'
$ac=AddPartScope $ac 'if(Plug<0.)return;' 'role="cable-ac";'
$ac=AddPartScope $ac 'if(B.solarbankMaxACStore()) ACStoreSupport(' 'role="rack-ac";'
# Replay the service floor from the renderer. The trade-in path and the
# separate AC replacement scene are outside the pack/dock fixtures.
$service=@(
  (ExtractPainterBlock $upgrade 'const auto BoxAt=Ground+Up' 'if(Swap)'),
  (ExtractPainterBlock $upgrade 'if(Stage==Phase::Place || (Stage==Phase::Isolate' 'if(Stage==Phase::Remove)'),
  (ExtractPainterBlock $upgrade 'const auto Switch=Base+' '// From unpacking onwards')
) -join "`n"
$service=AddPartScope $service 'UpgradeIncoming(O,NewPos' 'actor="incoming";'
$service=AddPartScope $service 'if(O.newDock())UpgradeDock(' 'actor="dock";'
$service=AddPartScope $service 'Platform(Seat);' 'actor="platform";'
$service=AddPartScope $service 'UpgradeStackPieces(B,S,Seat' 'actor="installed";'
$service=AddPartScope $service 'Sample(B.stationUnit(S),Head' 'actor="head";'
$service=AddPartScope $service 'UpgradeTrunk(Base-Up' 'actor="stand";'
$service=AddPartScope $service 'if(Stage==Phase::Place ||' 'actor="fixed";'
$service=AddPartScope $service 'const double Forks=UpgradeEase(Place' 'actor="mobile";'
$service=AddPartScope $service 'const auto Switch=Base+' 'actor="isolator";'
[IO.File]::WriteAllText("$Scratch/ProductService.inl",$service)
$header= @(
  ((ExtractPainterBlock $art 'void ClayPan(' 'if(Key<0)return;').Replace('int32 ','int ')+'}'),
  (ExtractPainterBlock $upgrade 'static double UpgradeEase(' 'static FVector UpgradeGround('),
  (ExtractPainterBlock $upgrade 'void UpgradeLead(' '// The same port geometry'),
  (ExtractPainterBlock $upgrade 'static FVector UpgradePort(' 'void UpgradeSkid('),
  (ExtractPainterBlock $upgrade 'void UpgradeSkid(' 'bool CourierGlove('),
  (ExtractPainterBlock $upgrade 'static constexpr double UpgradeBayY=' 'static FVector ServicePort('),
  (ExtractPainterBlock $upgrade 'static double UpgradeHalfWidth(' '// Match the replacement van'),
  (ExtractPainterBlock $art 'static int PVJacket(' 'void Panel(const solar::Build&'),
  (ExtractPainterBlock $art 'void JacketBeam(' '#include "SolarDevices.inl"'),
  $device,$ac,$lead.Substring($lead.IndexOf('void ACEquipmentLead('))
)
[IO.File]::WriteAllText("$Scratch/ProductGeometry.inl",($header -join "`n"))
$colors=ExtractPainterBlock $art 'constexpr int Alloy=' 'UMaterialInterface* Material('
[IO.File]::WriteAllText("$Scratch/PaintColors.inl",$colors)
Push-Location $Scratch
try {
    & cl.exe /nologo /EHsc /std:c++20 /utf-8 /permissive- /bigobj /O2 /W3 "/I$Source" "/I$Scratch" "$PSScriptRoot/ProductOverlaps.cxx" /Fe:ProductOverlaps.exe
    if($LASTEXITCODE){throw 'Compile failed. Run in an x64 Developer PowerShell for Visual Studio.'}
    & ./ProductOverlaps.exe
    if($LASTEXITCODE){throw "Scene checks failed. See reports under $Scratch"}
    Copy-Item ueberschneidung.csv,overlap-close.csv,overlap-coverage.csv,luna-clearance.csv,trial-ac-clearance.csv,overlap-kinds.csv,overlap-faces.csv,service-clearance.csv -Destination $Out -Force
} finally { Pop-Location }
