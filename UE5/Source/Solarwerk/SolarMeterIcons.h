#pragma once
#include <initializer_list>
#include "SolarMeterChoice.h"

// Handover drawings in a 110 x 114 field, aligned to the inspected
// covers. Only closed equipment is shown. CT kit siblings share a face.
namespace solar::meterchoice
{
template<class Brush>
bool handoverIcon(Id id,bool on,const Brush& shape)
{
    constexpr int ink=0x192126,black=0x0c1115,coal=0x364048,grey=0x879295;
    constexpr int white=0xe5e9e9,paper=0xfafafa,green=0x368158,blue=0x169fdb;
    const int light=on?0x63edc7:0x637078;
    auto rect=[&](int x,int y,int w,int h,int c,int r=0){shape(x,y,w,h,r,c);};
    auto disc=[&](int x,int y,int r,int c){rect(x-r,y-r,2*r,2*r,c,r);};
    auto jack=[&](int x){
        rect(x-7,1,14,18,grey,1);
        for(int i=0;i<6;++i)rect(x-5+i*2,3,1,7,0xe7c37a);
    };
    auto screws=[&](int x,int y,int n,int pitch){
        for(int i=0;i<n;++i){
            disc(x+pitch*i,y,3,ink);
            rect(x+pitch*i-2,y,4,1,grey);
        }
    };
    if(id==Id::Shelly){
        rect(38,1,34,112,white,17);
        rect(40,23,30,68,paper,15);
        rect(50,32,10,3,light,1);
        rect(50,79,10,3,on?0xae5348:grey,1);
    }else if(id==Id::ShellyPro || id==Id::Shelly400 || id==Id::Shelly63 || id==Id::Shelly50 || id==Id::EcoShelly){
        const bool em=id==Id::Shelly50;
        rect(43,0,24,114,white,2);
        rect(44,2,22,11,green);
        screws(50,7,2,10);
        rect(45,16,20,11,em?grey:green);
        if(!em)screws(50,21,2,10);
        rect(43,30,24,54,paper,2);
        for(int i=0;i<(em?5:4);++i){
            const int y=35+5*i+(!em && i==3?5:0);
            rect(47,y-1,9,2,coal);
            disc(61,y,2,light);
        }
        rect(47,61,16,2,ink);
        disc(55,73,4,grey);
        disc(55,73,3,white);
        rect(44,88,22,10,ink);
        rect(54,88,2,10,white);
        rect(44,101,22,11,em?0x286f9b:ink);
        if(em)screws(50,106,2,10);
        else rect(54,101,2,11,white);
    }else if(id==Id::TrackerP1){
        rect(8,13,94,92,ink,8);
        rect(36,8,38,98,coal,5);
        for(int col=0;col<3;++col)for(int j=0;j<4;++j){
            const int x=col==0?22:col==1?55:88,y=(col==1?22:26)+j*22;
            for(int i=0;i<5;++i){
                const int w=(5-i)*(col==1?3:2);
                rect(x-w,y-10+2*i,2*w,2,0x55606b);
                rect(x-w,y+8-2*i,2*w,2,0x404950);
            }
        }
    }else if(id==Id::Tracker || id==Id::TrackerIR){
        const bool first=id==Id::Tracker;
        if(first){
            rect(22,8,66,98,0x244e99,29);
            rect(22,37,66,69,0x244e99);
            rect(on?22:55,8,33,35,0x244e99);
            if(on)rect(29,49,52,13,0xe29d3c);
        }else rect(14,16,82,82,ink,6);
        if(on){
            rect(41,first?38:45,28,4,grey);
            rect(37,first?54:69,36,4,white);
            rect(44,first?102:94,22,4,black,2);
        }
        else{
            const int y=first?42:57;
            disc(55,y,first?31:37,first?0x365da6:coal);
            for(int k:{-1,1})disc(55+k*7,y,4,black);
        }
    }else if(id==Id::EcoP1 || id==Id::Wizard){
        const bool eco=id==Id::EcoP1;
        jack(55);
        rect(51,19,8,48,eco?ink:white);
        disc(55,85,29,eco?ink:white);
        if(eco){
            rect(44,49,22,14,ink,3);
            rect(48,53,14,3,white);
            disc(55,85,20,black);
            disc(55,85,18,coal);
            disc(55,85,4,ink);
            rect(54,69,2,6,light,1);
        }else{
            disc(55,85,16,light);
            disc(55,85,14,paper);
            rect(48,97,14,6,white);
        }
    }else if(id==Id::ZenD0 || id==Id::ZenP1){
        rect(13,0,41,105,white,11);
        rect(14,1,39,103,black,10);
        disc(33,73,2,light);
        for(int k:{-1,1}){
            disc(33+3*k,81,3,white);
            disc(33+3*k,81,2,black);
        }
        rect(22,86,22,3,white);
        rect(31,104,4,7,white);
        rect(31,109,51,4,white,2);
        rect(78,17,4,95,white);
        if(id==Id::ZenP1)jack(80);
        else{
            disc(80,26,15,white);
            for(int k:{-1,1})disc(80+4*k,26,3,ink);
        }
    }else if(id==Id::Tibber){
        rect(34,0,42,114,coal,21);
        disc(55,21,18,ink);
        disc(55,21,15,coal);
        rect(46,19,18,3,ink);
        disc(55,38,2,light);
    }else if(id==Id::Yds || id==Id::Dtsu71 || id==Id::Dhsu){
        const bool ribs=id==Id::Dtsu71,yada=id==Id::Yds;
        const int stripe=ribs?0x225293:blue;
        rect(14,0,82,114,white,2);
        if(ribs)for(int i=0;i<11;++i)rect(17+i*7,3,5,108,0xc5cace,1);
        else{
            screws(29,11,4,17);
            rect(31,87,48,11,yada?green:grey);
            screws(34,92,8,6);
            if(yada)for(int i=0;i<4;++i)
                rect(34+i*11,102,10,7,i==0?0xdebb55:i==1?green:i==2?0xbd5054:grey);
        }
        rect(13,30,84,54,paper,2);
        rect(16,33,78,4,stripe);
        rect(31,43,56,18,on?0x94b1a3:0x405245,1);
        disc(37,71,2,light);
        for(int i=0;i<3;++i){
            if(yada)rect(45+i*15,67,11,8,stripe,1);
            else{
                disc(50+i*15,71,5,stripe);
                if(ribs)disc(50+i*15,71,3,paper);
            }
        }
    }else if(id==Id::HoyCT || id==Id::HitKit){
        const bool g3=id==Id::HitKit;
        rect(44,g3?18:0,22,g3?96:114,white,1);
        if(g3)rect(47,0,14,19,green);
        else disc(52,21,4,grey);
        rect(44,g3?42:29,22,g3?48:56,paper);
        rect(46,g3?45:32,18,g3?3:6,0x32528b);
        for(int i=0;i<3;++i)rect(57,(g3?56:50)+i*(g3?9:5),5,3,light);
        if(!g3)disc(52,74,4,grey);
    }else if(id==Id::ZenCT){
        rect(32,0,46,114,white,3);
        screws(40,10,4,10);
        rect(34,29,42,56,ink,3);
        rect(37,40,18,4,white);
        disc(66,43,5,white);
        for(int i=0;i<3;++i){
            disc(43+i*12,65,2,light);
            rect(40+i*12,103,6,5,coal);
        }
    }else if(id==Id::EcoDual){
        rect(41,1,28,112,coal,2);
        rect(43,30,24,54,black,3);
        rect(46,33,18,3,white);
        disc(52,21,3,0xb89961);
        for(int i=0;i<3;++i)disc(49,45+i*8,2,light);
        rect(50,70,10,6,grey,1);
    }else if(id==Id::Solix || id==Id::Eco){
        const bool first=id==Id::Solix;
        rect(34,0,42,114,coal,2);
        rect(first?39:61,1,9,23,black,4);
        screws(first?56:41,9,2,9);
        rect(35,29,40,56,black,3);
        if(first){
            rect(45,36,20,3,white);
            rect(47,41,16,2,grey);
            for(int i=0;i<3;++i)rect(42+i*6,67,3,3,light,1);
            disc(66,68,4,grey);
            for(int i=0;i<5;++i)for(int j=0;j<4;++j)rect(36+i*7+j*2,96-j*2,3,2,grey);
            screws(41,106,4,9);
        }else{
            rect(40,42,3,22,white);
            for(int i=0;i<3;++i)disc(64,42+i*8,2,light);
            rect(62,67,4,6,grey,1);
            screws(41,105,4,9);
        }
    }else return false; // The two legacy and two dedicated faces are handled by the caller.
    return true;
}
}
