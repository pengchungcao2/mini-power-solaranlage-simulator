# Run in x64 Developer PowerShell for VS. Build a capture around the same
# primitives as the editable room, independent of UE and the selected style.
param([string]$Scratch=(Join-Path $env:TEMP 'Solarwerk-RoomCheck'))
$ErrorActionPreference='Stop'
$Scratch=[IO.Directory]::CreateDirectory($Scratch).FullName
$Tests=$PSScriptRoot
$Source=(Resolve-Path "$Tests/../Source/Solarwerk").Path

function Get-RoomSource([string]$Dir,[string]$Filename,[string]$First,[string]$Last) {
 $code=[IO.File]::ReadAllText("$Dir/$Filename")
 $start=$code.IndexOf($First,[StringComparison]::Ordinal)
 if($start -lt 0){throw "Missing $Filename marker $First"}
 $end=$code.IndexOf($Last,$start,[StringComparison]::Ordinal)
 if($end -lt 0){throw "Missing $Filename marker $First or $Last"}
 $code.Substring($start,$end-$start)
}
$pieces=@(
'#include "SolarLayout.h"
#include <cstdio>
#include "SolarInteriorFinish.h"
static_assert(solar::interior::furnitureRoughness(0xf9f6ec)>0.f);
static_assert(solar::interior::furnitureRoughness(0xf8f6ec)>solar::interior::furnitureRoughness(0xf9f6ec));
static_assert(solar::interior::furnitureRoughness(0x101a22)==0.f);
#define UE_ARRAY_COUNT(x) (sizeof(x)/sizeof(*x))',
(Get-RoomSource $Tests 'ProductOverlaps.cxx' 'constexpr double UE_PI=' 'using FRotationMatrix'),
(Get-RoomSource $Source 'SolarArt.cpp' 'constexpr int OutlineObject' 'FVector P('),
@'
struct FRotator {
    double pitch,yaw,roll;
    FQuat Quaternion() const {
        return FQuat(FVector::UpVector,yaw*solar::rad)*FQuat(FVector::RightVector,-pitch*solar::rad)*
               FQuat(FVector::ForwardVector,-roll*solar::rad);
    }
};
struct Capture {
    solar::RoomDevice Device;
    bool Running,Upper;
    int count=0,errors=0;
    struct Face { double value,lo,hi,a,b; int colour,axis,side,index; };
    std::vector<Face> faces{};
    // Support of a box, cylinder or ellipsoid projected onto each room axis.
    void Part(FVector p,FVector span,int ink,FQuat turn=FQuat::Identity,int form=0) {
        auto support=[&](FVector axis) {
            double a=dot(axis,turn.i)*span.X*.5,b=dot(axis,turn.j)*span.Y*.5,c=dot(axis,turn.k)*span.Z*.5;
            if(form==2) return std::sqrt(a*a+b*b+c*c);
            return (form==1?std::sqrt(a*a+b*b):std::abs(a)+std::abs(b))+std::abs(c);
        };
        double dx=support(FVector::ForwardVector),dy=support(FVector::RightVector),dz=support(FVector::UpVector);
        if(std::abs(p.X)+dx>Device.dx()+.001 || std::abs(p.Y)+dy>Device.dy()+.001 || p.Z-dz<-.001 ||
           p.Z+dz>Device.model().height+.001 || span.X<=0. || span.Y<=0. || span.Z<=0.) {
            std::printf("Outside %d %s #%d turn %d at %.3f,%.3f,%.3f size %.3f,%.3f,%.3f\n",
                        Device.kind,solar::roomIds[Device.kind],count,Device.turn,
                        p.X,p.Y,p.Z,span.X,span.Y,span.Z);
            ++errors;
        }
        // Same-facing, differently coloured box surfaces can fight for depth.
        // Test in local space once. Turning the complete object preserves them.
        if(form==0 && Device.turn==0 && std::abs(turn.i.X)>.999999 && std::abs(turn.j.Y)>.999999) {
            double v[3]={p.X,p.Y,p.Z},radius[3]={dx,dy,dz};
            for(int i=0;i<3;i++) for(int s:{1,-1}) {
                int j=(i+1)%3,k=(i+2)%3;
                Face f{v[i]+s*radius[i],v[j]-radius[j],v[j]+radius[j],v[k]-radius[k],v[k]+radius[k],ink,i,s,count};
                for(const auto& o:faces) {
                    if(o.colour==f.colour || o.axis!=f.axis || o.side!=f.side || std::abs(o.value-f.value)>.001) continue;
                    double w=std::min(f.hi,o.hi)-std::max(f.lo,o.lo),h=std::min(f.b,o.b)-std::max(f.a,o.a);
                    if(w<.001 || h<.001) continue;
                    ++errors;
                    std::printf("Coplanar %d %s #%d,#%d axis %d side %d %.3f surface %.1fx%.1f\n",
                                Device.kind,solar::roomIds[Device.kind],o.index,f.index,i,s,f.value,w,h);
                }
                faces.push_back(f);
            }
        }
        ++count;
    }
    void Beam(FVector a,FVector b,double d,int c,bool round=false) {
        Part((a+b)*.5,FVector(d,d,(b-a).Size()),c,FQuat::FromZ(b-a),round?1:0);
    }
    void Ellipsoid(FVector p,FVector span,int c){Part(p,span,c,FQuat::Identity,2);}
    void RoomPart(FVector base,FVector offset,FQuat turn,double x,double y,double z,double d,double w,double h,int c,int shape){
        Part(base+offset+turn.RotateVector({x,y,z}),{d,w,h},c,turn,shape);
    }
    void draw(){
        const auto& Shape=Device.model();
        constexpr bool Fixed=false,Custom=true;
        constexpr int I=0;
        const FVector Base{};
        auto Signal=[&](int){return Running?Mint:Iron;};
'@,
((Get-RoomSource $Source 'SolarInside.inl' 'constexpr int Clay=' 'auto Signal=').Replace('FVector::ZeroVector','FVector{}')),
(Get-RoomSource $Source 'SolarInside.inl' 'auto Handle=' 'auto Pot='),
(Get-RoomSource $Source 'SolarSuite.inl' 'auto DoubleBed=' 'if(!Custom)'),
(Get-RoomSource $Source 'SolarInside.inl' 'const auto& Fridge=' 'if(!Custom && Living)'),
(Get-RoomSource $Source 'SolarInside.inl' 'Turn=FRotator(0.,Device.turn' 'const bool Fixed=Occupied'),
(Get-RoomSource $Source 'SolarInside.inl' 'if(Device.kind>=solar::sinkKind' 'if(I==SelectedItem)'),
@'
    }
};
// Check the actual stair nose against its tread on each storey. Cutting
// into the tread with a full-width trim leaves competing faces at both ends.
int stairContacts(bool Upper){
    const auto Bay=solar::apartment::stair;
    const double Run=(Bay.right-Bay.left)/11.,Y=(Bay.lo+Bay.hi)*.5;
    const bool Stairwell=Upper;
    constexpr int Oak=1,Linen=3;
    int bad=0,steps=0,noses=0;
    double contact=0.;
    auto Block=[&](double,double,double z,double d,double,double h,int) {
        if(d>2.) { contact=z+h*.5; ++steps; }
        else { if(std::abs(z-h*.5-contact)>.0001) ++bad; ++noses; }
    };
'@,
(Get-RoomSource $Source 'SolarApartment.inl' 'for(int I=0;I<11;++I)' 'for(double S:{-1.,1.})'),
@'
    if(steps!=11 || noses!=steps) ++bad;
    if(bad) std::printf("Stair contacts, upper %d: %d violations\n",int(Upper),bad);
    return bad;
}
int main(){
    int bad=stairContacts(false)+stairContacts(true),samples=0,pieces=0;
    for(int k=0;k<solar::roomKinds;++k)
    for(int turn=0;turn<4;++turn)
    for(bool on:{false,true}) for(bool upper:{false,true}) {
        Capture model{solar::RoomDevice(k),on,upper};
        model.Device.x=model.Device.y=0.;
        model.Device.turn=turn;
        model.draw();
        if(!model.count) std::printf("Missing geometry for %s\n",solar::roomIds[k]);
        bad+=model.errors+(model.count==0);
        ++samples;
        pieces+=model.count;
    }
    std::printf("Cases %d, parts %d, violations %d\n",samples,pieces,bad);
    return bad?1:0;
}
'@
)
[IO.File]::WriteAllText("$Scratch/RoomModel.cpp",($pieces -join [Environment]::NewLine))

Push-Location $Scratch
try {
    # Geometry only. Keep the two large daily simulation tables out of this build.
    & cl.exe /nologo /EHsc /std:c++20 /utf-8 /permissive- /W4 /WX /O2 /DUE_BUILD_DEVELOPMENT=1 "/I$Source" RoomModel.cpp
    if($LASTEXITCODE){throw 'Room geometry test failed to compile'}
    & .\RoomModel.exe
    if($LASTEXITCODE){throw 'Room geometry violations'}
} finally {
    Pop-Location
}
