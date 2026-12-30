#pragma once
#include <cstdint>
#include <string>

namespace solar
{
struct Game;
struct Life;
namespace report
{
// Complete binary PDF for one commissioned household. An incomplete
// installation has no final ledger and returns an empty result.
// `locale` is the game language, a column of solartext::codes. German is 0.
std::string pdf(const Game& game,const Life& home,int locale=0);
// The UI captures its current sRGB roles on the game thread. No live HUD
// state, user name, site address or saved-game title goes into the PNG.
struct CardStyle
{
    std::uint32_t Ink,Panel,Snow,Soft,Gold,Mint,Sub,BrandInk,BrandPower;
    std::wstring logo;
};
struct Files { std::string pdf,csv,png; };
Files exportFiles(const Game& game,const Life& home,const CardStyle& style,int locale=0);
// The open order, or one selected expansion plus the previous purchases.
// Neither the shopping cart nor the running home is modified.
std::string materials(const Game& game,const Life& home,int offer=-1,int optimizerPanel=-1,int locale=0);
}
}
