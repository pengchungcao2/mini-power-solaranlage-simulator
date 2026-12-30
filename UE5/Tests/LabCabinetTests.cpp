// Exercise the exact trial drawing commands without loading the engine.
#include "../Source/Solarwerk/SolarLabModels.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <set>

struct Point {
    double x,y,z;
    Point operator+(Point b) const {return {x+b.x,y+b.y,z+b.z};}
    Point operator*(double k) const {return {x*k,y*k,z*k};}
};
// The portable preview is upright. These are the two local rotation
// axes used for the E1600 side panels and Solarbank 2 connector plates.
namespace FVector { enum Axis { ForwardVector,RightVector }; }
struct FQuat {
    FVector::Axis axis;
    double angle;
    FQuat(FVector::Axis a,double radians):axis(a),angle(radians){}
};
struct UprightFrame {
    FQuat operator*(FQuat turn) const {return turn;}
};
struct Preview
{
    int shapes=0,leads=0,segments=0,rotated=0;
    double bottom=1000.,top=-1000.;
    void point(double x,double y,double z){
        assert(std::isfinite(x) && std::isfinite(y) && std::isfinite(z));
        if(z<bottom)bottom=z;
        if(z>top)top=z;
    }
    void draw(const solar::LabModel* TrialModel)
    {
        const double TW=TrialModel->width, TH=TrialModel->height, TD=TrialModel->depth, Plinth=8.;
        const auto IsTrial=[&](const char* key){return !std::strcmp(TrialModel->key,key);};
        const struct {int count;} B{TrialModel->inputs};
        enum { Rubber,Carbon,Seal,Steel,Silver,Graphite,SlateGrey,Iron,Screen,Light,Alloy,White,Pearl };
        const auto At=[&](double x,double y,double z){point(x,y,z);return Point{x,y,z};};
        const auto Socket=[&](int lane){assert(lane>=0 && lane<B.count);return 9.*(lane-1.5);};
        const auto Beam=[&](Point a,Point b,double d,int,bool){
            assert(d>0. && (a.x!=b.x || a.y!=b.y || a.z!=b.z)); ++shapes;
        };
        const auto Cord=[&](Point start,Point c1,Point c2,Point end,double d,int count=8){
            assert(d>0. && count>0);
            Point prev=start;
            for(int k=1;k<=count;++k){
                const double u=double(k)/count,v=1.-u;
                const auto p=start*(v*v*v)+c1*(3.*v*v*u)+c2*(3.*v*u*u)+end*(u*u*u);
                point(p.x,p.y,p.z);
                Beam(prev,p,d,Carbon,true);
                prev=p;
            }
            ++leads;
            segments+=count;
        };
        const UprightFrame Rot{};
        const auto Part=[&](Point center,Point size,int,FQuat turn){
            assert(size.x>0. && size.y>0. && size.z>0. && std::isfinite(turn.angle));
            const double transverse=turn.axis==FVector::ForwardVector?size.y:size.x;
            const double dz=.5*(std::abs(std::cos(turn.angle))*size.z+std::abs(std::sin(turn.angle))*transverse);
            point(center.x,center.y,center.z-dz);
            point(center.x,center.y,center.z+dz);
            ++shapes;
            ++rotated;
        };
        const auto Block=[&](double x,double y,double z,double d,double w,double h,int){
            assert(d>0. && w>0. && h>0.);point(x,y,z-.5*h);point(x,y,z+.5*h);++shapes;
        };
        const auto Case=[&](double x,double y,double z,double d,double w,double h,double r,int t){
            assert(d>2.*r && w>2.*r && h>2.*r);Block(x,y,z,d,w,h,t);
        };
        const auto Cap=[&](double x,double y,double z,double d,double w,double h,double r,int t){
            assert(d>.05 && w>2.*r && h>2.*r);Block(x,y,z,d,w,h,t);
        };
        const auto Disk=[&](double x,double y,double z,double d,double dia,int t){Block(x,y,z,d,dia,dia,t);};
        const auto Pin=[&](double x,double y,double z,double d){Disk(x,y,z,.13,d,Iron);};
        const auto Mark=[&](const char* text,double x,double y,double z,double h,double slope,int){
            assert(*text && h>0. && std::isfinite(slope));point(x,y,z);++shapes;
        };
        const auto PressedSheet=[&](double x,double y,double z,double w,double h,double slope,int tone){
            assert(std::isfinite(slope));Block(x,y,z,.23,w,h,tone);
        };
        #include "../Source/Solarwerk/SolarLabCabinets.inl"
        if(IsTrial("sb1"))assert(rotated==2 && segments==4*(6+8));
        if(IsTrial("sb2ac") || IsTrial("sb2pro") || IsTrial("sb2plus"))assert(rotated==B.count);
        if(IsTrial("hallhyper2000"))assert(segments==9*6+2*B.count*(6+8));
        if(IsTrial("pvhub1200") || IsTrial("pvhub2000"))assert(segments==6*6+(2*B.count+1)*8);
    }
};
int main(){
    std::set<int> distinct;
    int count=0;
    for(const auto& model:solar::labModels){
        Preview preview;
        preview.draw(&model);
        if(!preview.shapes){
            // The dedicated microinverter and pre-existing custom cabinets
            // use their own drawing paths in SolarDevices.inl.
            assert(!model.wh || &model<&solar::labModels[solar::hallFirst]);
            continue;
        }
        assert(preview.bottom==8. && preview.top>=8.+model.height-.01);
        assert(preview.shapes>20 && preview.leads>=model.inputs);
        if(model.coupling==1)assert(preview.leads==0);
        std::printf("%s: %d commands, %d leads, %d segments, %d rotated plates\n",
                    model.key,preview.shapes,preview.leads,preview.segments,preview.rotated);
        distinct.insert(preview.shapes);
        ++count;
    }
    assert(count>=10 && distinct.size()>=8);
    std::printf("PASS: %d battery previews\n",count);
}
