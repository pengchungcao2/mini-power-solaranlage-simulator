#pragma once

// Visual dimensions in cm. The two tails occupy space on the panel,
// upstream of the first metered point. Never extend the paid DC run.
namespace solar::connector
{
// Stäubli Original MC4-Evo 2 11014101, dimensional drawings, p. 3.
// The KBT *socket* has the projecting insulating nose and spring arms.
// The KST *plug* has the wider shroud with an internally protected pin.
constexpr double socket=6.71,plug=7.14,diameter=1.88,contact=.4;
constexpr double nose=1.43;
constexpr double shoulder(bool projecting) { return projecting?socket-nose:plug; }
constexpr double mated=shoulder(true)+shoulder(false);
constexpr double rearAxis=-.42,flexAxis=1.28;
constexpr double rigidStart=41.7,flexStart=26.8;
constexpr double optimizerSpan=8.5;

// CEE 7/4: round contacts on 19 mm centres. The insert rotates as one
// piece with its protective contacts; local X runs into the outlet.
constexpr double pinPitch=1.9,pinDiameter=.48,pinLength=1.9;
constexpr double carrier=.72,pinTip=carrier+pinLength,opening=.81;
constexpr double bore=.57,plugRadius=1.77,lipRadius=2.07;
}
