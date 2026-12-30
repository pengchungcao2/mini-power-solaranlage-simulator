#pragma once

// Local application preferences. These are separate from the household saves.
namespace solarsettings
{
struct Preferences
{
    int mainVolume=100, effectVolume=100, radioVolume=30;
    int quality=3, scale=0, language=0;
    // Window size. 0 keeps the size the game was started with.
    int resolution=0;
    // Picture style: 0 Wohnlicht, 1 Miniatur.
    int look=0;
    bool radioEnabled=true;

    bool operator==(const Preferences&) const=default;
    bool startRadio(bool automated,bool noSound) const
    {
        return radioEnabled && !automated && !noSound;
    }
};
}
