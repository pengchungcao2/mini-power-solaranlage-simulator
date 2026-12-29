#pragma once

// sRGB samples shared by the exterior picker, interior window trim and
// the outdoor material instances. Index zero keeps the original building.
namespace solar::exterior
{
constexpr int choice(int value) { return value>0 && value<6?value:0; }

// Natural, whitewash, sandstone, red, sage, dark grey. Stains have a
// narrower tonal range than paint so the brick and timber grain still read.
constexpr int plaster[]={0xece7da,0xf5f2e9,0xe6cc9f,0xc17b62,0xaab5a1,0x697175};
constexpr int clinker[]={0x985442,0xd4c9b9,0xbd966c,0x853c2f,0x858471,0x524e4b};
constexpr int boards[]={0xb68355,0xdad5c8,0xc8a478,0x904536,0x738472,0x525b5b};
constexpr int cement[]={0xa6aba9,0xe6e5dd,0xd1b795,0xa05d49,0x7d9289,0x4b565f};
constexpr int infill[]={0xeee7d7,0xf4f0e2,0xe6c899,0xcc9076,0xafbdab,0x919591};
constexpr int tiles[]={0x9f4f34,0xb3593d,0x844438,0x353c42,0x475465,0x67493a};
constexpr int frames[]={0x343b3e,0xf3f2eb,0x31383e,0x9d6943,0x305447,0x692f39};
constexpr int oak=0x594032;
constexpr int wall(int material,int facade,int original=0xe6dfd0)
{
    const int m=choice(material),f=choice(facade);
    if(!m && !f) return original;
    return m==2?clinker[f]:m==3?boards[f]:m==4?cement[f]:m==5?infill[f]:plaster[f];
}
constexpr int roof(int index,int original=tiles[0]) { return choice(index)?tiles[index]:original; }
constexpr int frame(int index,int original=frames[0]) { return choice(index)?frames[index]:original; }

// The painter batches primitive meshes by RGB. Keep a small, disjoint
// set of tints for board grain, fired tile batches and the cut brick heads.
constexpr int tint(int rgb,int offset) { return rgb+offset*0x010101; }
enum class Finish { Existing, Plaster, Brick, Timber, Mineral, Clay };
constexpr Finish finish(int rgb)
{
    if(rgb==frames[3] || rgb==oak || rgb==tint(oak,-5) || rgb==tint(oak,6)) return Finish::Timber;
    for(int i=0;i<6;++i)
    {
        if(rgb==plaster[i] || rgb==infill[i]) return Finish::Plaster;
        if(rgb==clinker[i]) return Finish::Brick;
        if(rgb==tint(clinker[i],-7) || rgb==tint(clinker[i],4) || rgb==tint(clinker[i],10))
            return Finish::Clay;
        if(rgb==boards[i] || rgb==tint(boards[i],-6) || rgb==tint(boards[i],5) || rgb==tint(boards[i],-18))
            return Finish::Timber;
        if(rgb==cement[i] || rgb==tint(cement[i],-4) || rgb==tint(cement[i],4))
            return Finish::Mineral;
        if(!i) continue;
        if(rgb==tiles[i] || rgb==tint(tiles[i],-8) || rgb==tint(tiles[i],6) || rgb==tint(tiles[i],-14))
            return Finish::Clay;
        // The slope uses a narrower range than the ridge and verge above.
        if(rgb==tint(tiles[i],-5) || rgb==tint(tiles[i],4) || rgb==tint(tiles[i],-9))
            return Finish::Clay;
        if(rgb==tint(tiles[i],2) || rgb==tint(tiles[i],-3)) return Finish::Mineral;
    }
    return Finish::Existing;
}
}
