#pragma once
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
// The open order, or one selected expansion plus the previous purchases.
// Neither the shopping cart nor the running home is modified.
std::string materials(const Game& game,const Life& home,int offer=-1,int optimizerPanel=-1,int locale=0);
}
}
