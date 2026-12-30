#include "../Source/Solarwerk/SolarWidth.h"
#include "../Source/Solarwerk/SolarStepHold.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace solarwidth;
void case14A()
{
    const Row six{7000,6,1159,40};
    const Row four{4300,4,1159,40};
    assert(examples[0]==six && examples[1]==four);
    assert(six.minimum()==7154 && six.spare()==-154 && !six.fits());
    assert(four.minimum()==4756 && four.spare()==-456 && !four.fits());
    assert(metres(six.minimum())=="7,154" && metres(four.minimum())=="4,756");
    assert(metres(-six.spare())=="0,154" && metres(-four.spare())=="0,456");
    for(const auto& preset:examples)
    {
        Row test=preset;
        test.available=test.minimum()-1;
        assert(test.spare()==-1 && !test.fits());
        ++test.available;
        assert(test.fits() && !test.spare());
        ++test.available;
        assert(test.spare()==1 && test.fits());
        assert(test.span==1159 && test.gap==40);
    }
    const Row single{1159,1,1159,100},flush{2318,2,1159,0};
    assert(single.minimum()==1159 && single.fits() && flush.minimum()==2318 && flush.fits());
    std::puts("PASS 14-A: 6 panels need 7.154 m (154 mm short), 4 panels need 4.756 m (456 mm short).");
}

void measurements()
{
    assert(read("4.30",true)==4300 && read("4,30",true)==4300);
    assert(read(".040",true)==40 && read("0",true)==0 && read("7",true)==7000);
    assert(read("6",false)==6 && read("1.0",false)<0);
    for(const char* bad:{"","-",",","2.1,4","1.1591","4.2999","--3","1000","2e4","-1","12 m"})
        assert(read(bad,true)<0);
    for(Row bad:{Row{0,6,1159,40},Row{7000,0,1159,40},Row{7000,6,0,40},Row{7000,6,1159,-1}})
        assert(!bad.valid() && !bad.fits());
    const Row longest{999999,999,999999,999999};
    assert(longest.minimum()==1997*999999 && longest.spare()<0);
    for(int mm=0;mm<=999999;mm+=127) assert(read(metres(mm),true)==mm);
    std::puts("PASS: metres with decimal point or comma, precision, invalid input and range.");
}

// Exercise the same keyboard and pointer path as ASolarPawn::Config.
namespace solarfront
{
struct Rect
{
    float x,y,w,h;
    bool hit(float u,float v) const { return u>=x && u<x+w && v>=y && v<y+h; }
};
}
namespace EKeys
{
enum Key { None,Escape,Tab,Delete,BackSpace,Period,Decimal,Comma,LeftMouseButton,
    Zero,One,Two,Three,Four,Five,Six,Seven,Eight,Nine,NumPadZero,NumPadOne,NumPadTwo,
    NumPadThree,NumPadFour,NumPadFive,NumPadSix,NumPadSeven,NumPadEight,NumPadNine };
}
using FKey=EKeys::Key;
struct TestMouse
{
    bool down;
    float time;
    bool IsInputKeyDown(FKey) const { return down; }
    float GetInputKeyTimeDown(FKey) const { return time; }
};
void input(FKey key,solarfront::Rect hit={},int Vertical=0,int By=0,bool Accept=false,float held=0.f)
{
    auto Press=[&](FKey k){ return k==key; };
    static solar::StepHold ParameterHold;
    ParameterHold.beginFrame();
    const bool Cursor=hit.w>0.f;
    const bool Click=Cursor && held==0.f;
    TestMouse mouse{Click || held>0.f,held};
    auto* PC=&mouse;
    float X=hit.x+hit.w*.5f,Y=hit.y+hit.h*.5f;
    if(active)
    {
#include "../Source/Solarwerk/SolarWidthInput.inl"
        return;
    }
}
void controls()
{
    using UI=Layout<solarfront::Rect>;
    using namespace EKeys;
    open();
    assert(active && form.row()==examples[0]);
    input(None,UI::sample(1));
    assert(form.row()==examples[1]);
    for(auto key:{Four,Comma,NumPadSeven,Five,Six}) input(key);
    assert(form.row().spare()==0 && form.row().fits());
    input(None,UI::step(0,-1));
    assert(!form.row().fits() && form.row().spare()==-1);
    input(None,{},0,1);
    assert(form.row().fits());
    input(Tab);
    input(Two);
    assert(form.row().panels==2);
    input(None,UI::input(3));
    input(Zero);
    assert(form.row().minimum()==2318);
    input(None,UI::input(2));
    input(One); input(Period); input(One); input(Five); input(Nine); input(One);
    assert(!form.row().valid());
    input(BackSpace);
    assert(form.row().span==1159);
    input(Escape);
    assert(!active);
    open();
    assert(form.row().panels==2 && form.row().gap==0);
    input(None,UI::sample(0));
    input(None,UI::back);
    assert(!active && form.row()==examples[0]);
    std::puts("PASS: both example buttons, editing, numpad, 1 mm steps, exact fit, exit and resume.");
}

void heldArrows()
{
    using UI=Layout<solarfront::Rect>;
    using EKeys::None;
    open();
    form.choose(0);
    auto plus=UI::step(0,1);
    input(None,plus);
    input(None,plus,0,0,false,.20f);
    assert(form.row().available==7001);
    input(None,plus,0,0,false,.50f);
    assert(form.row().available==7002);
    input(None,plus,0,0,false,2.f);
    assert(form.row().available==7102);
    input(None,UI::step(0,-1),0,0,false,2.2f);
    input(None,plus,0,0,false,2.4f);
    assert(form.row().available==7102);
    form.field[3]="0,005";
    input(None,UI::step(3,-1));
    input(None,UI::step(3,-1),0,0,false,2.f);
    assert(form.row().gap==0);
    form.field[1]="997";
    input(None,UI::step(1,1));
    input(None,UI::step(1,1),0,0,false,2.f);
    assert(form.row().panels==999);
    input(None,UI::back);
    std::puts("PASS: width hold starts after delay, accelerates, stops on leave and clamps both limits.");
}
}

int main()
{
    case14A();
    measurements();
    controls();
    heldArrows();
}
