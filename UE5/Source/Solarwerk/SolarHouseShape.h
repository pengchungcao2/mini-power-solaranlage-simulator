#pragma once
#include "SolarLayout.h"

// Handles on the outline of the house in the site editor. The player takes
// an edge of the plan, the pitch rail beside it or a knob on the 3D model
// and pulls. The proposal is shown while the button is held and applied
// once on release through the same checks as the arrow fields, so one pull
// is one step in the history. Nothing in this file is stored in a save.
namespace solar
{
struct ShellDrag
{
    enum class Grip { None, Left, Right, Top, Bottom, Pitch, Heading };
    // The value behind the top and bottom edge of the plan in view.
    enum class Along { None, Depth, Height };
    enum class Check { OK, Limit, Zone, Interior, InteriorRange, Outside };
    // Knobs of the 3D view: right gable, left gable, rear wall, eaves, ridge.
    static constexpr int knobs=5;
    struct Knob
    {
        // Position on the 1440 x 810 canvas and the canvas offset of one
        // metre along the axis of the knob.
        float x=0.f,y=0.f,dx=0.f,dy=0.f;
        bool shown=false;
    };

    Grip grip=Grip::None;
    int knob=-1;                  // >=0 while a knob of the 3D view is held
    // Proposal. Equal to the house until the pointer has moved far enough.
    int width=0,depth=0,height=0,pitch=30,heading=0;
    Check check=Check::OK;
    long long probe=-1;           // proposal the check was last made for
    // Plan pull: projection of the face when the handle was taken. The plan
    // always fills its frame, so the outline is drawn at this fixed scale.
    Bounds from{};
    double scale=1.,cosine=1.;
    Along along=Along::None;
    int first=0,count=0;          // steps of the pulled value ...
    static constexpr int reaches=128;
    double reach[reaches]{};      // ... and the half width or run each gives
    // Knob pull: pointer and value at the start, eaves-to-ridge run and rise.
    float startX=0.f,startY=0.f;
    int base=0;
    double run=0.,rise=0.;
    Knob view[knobs]{};

    bool active() const { return grip!=Grip::None; }
    bool solid() const { return knob>=0; }
    void cancel() { grip=Grip::None; knob=-1; check=Check::OK; probe=-1; }
    long long key() const
    {
        return ((((width+64LL)*256+(depth+128))*128+(height+64))*64+pitch)*512+heading;
    }
};
}
