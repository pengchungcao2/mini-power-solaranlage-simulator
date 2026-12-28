#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace solar
{
struct Game;
struct Life;
enum class Face;

// A completed household is independent of the career wallet. The caller
// restores the appropriate UI and world actors only after load succeeds.
namespace archive
{
inline constexpr int slotCount=10, maxTitle=32;
struct Details
{
    std::wstring title;
    unsigned revision=0;
    int panels=0,watts=0,day=0;
    double pv=0.;
};
bool validTitle(std::wstring_view title);
using Bytes=std::vector<std::uint8_t>;
struct Slot
{
    Details info;
    Bytes source,rejectedMain;
    bool backup=false;
};
using Selection=std::shared_ptr<const Slot>;
// Reuse a validated description only if the selected file and its role
// (primary or recovery copy) are unchanged.
Selection inspectSlot(const wchar_t* path,const Selection& previous={});
bool currentSlot(const wchar_t* path,const Selection& selected);
struct Prepared;
using Preview=std::shared_ptr<const Prepared>;
bool inspect(const wchar_t* path,Details& info,Bytes* source=nullptr);
// Prepare from the inspected bytes, without touching files or the live world.
Preview prepare(Bytes source);
bool renameSlot(const wchar_t* path,unsigned revision,std::wstring_view title);
bool canSave(const Game& game,const Life& life);
bool available(const wchar_t* path);
bool save(const wchar_t* path,const Game& game,const Life& life,int award=0,std::wstring_view title={});
bool load(const wchar_t* path,Game& game,Life& life,int& award,bool* adjustedAC=nullptr,
          const Preview& preview={},bool* reused=nullptr,const Selection& selected={});
// Old occupied mounts are resolved on a disposable snapshot. A suggestion
// alone never changes the original file or the currently running household.
struct MountChoice
{
    Face face{};
    double u=0.,v=0.;
    int acOffset=0;
};
std::vector<MountChoice> mountChoices(const Game& game,const Life& life);
bool confirmMount(Game& game,Life& life,const MountChoice& choice);
}
}
