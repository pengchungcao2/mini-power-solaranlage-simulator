#pragma once

#include <string>
#include <string_view>

namespace solartext
{
// Same column order as the published storefront locales. Store the code in
// preferences so a future column insertion cannot change a player's choice.
inline constexpr const char* codes[]={"de","en","da","es","fr","hu","it","nl","pl","pt-PT","ro","uk"};
inline constexpr const char* names[]={"Deutsch","English","Dansk","Español","Français","Magyar",
    "Italiano","Nederlands","Polski","Português (Portugal)","Română","Українська"};
inline constexpr int count=sizeof(codes)/sizeof(codes[0]);
static_assert(sizeof(names)/sizeof(names[0])==count);
inline constexpr bool valid(int locale){ return locale>=0 && locale<count; }
inline constexpr int index(std::string_view code)
{
    for(int i=0;i<count;++i) if(code==codes[i]) return i;
    return 0;
}

// Display only. The caller retains the original German source, including
// prices, key bindings, save data and the exact device selected in the model.
std::string translate(std::string_view text,int locale);
}
