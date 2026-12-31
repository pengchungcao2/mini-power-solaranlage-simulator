#pragma once

// The second screen continues the main F10 sheet. Its five focus positions
// use the existing, transient SettingsRow, never the saved preferences.
namespace solarsettings
{
inline constexpr int firstCalculationRow=destinationRow+1;
inline constexpr int calculationCount=5;
inline constexpr Rect scrollButton{944,96,72,50},calculationCaption{278,724,113,34};
constexpr Rect calculationQuick(int i) { return {model(0).x+152.f*i,model(0).y,146,model(0).h}; }
constexpr Rect calculationSwitch(int i) { return {891,173.f+99.f*i,263,36}; }
constexpr bool calculationPage(int row) { return row>=firstCalculationRow; }
}
