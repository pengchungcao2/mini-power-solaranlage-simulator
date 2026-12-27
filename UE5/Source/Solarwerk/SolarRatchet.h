#pragma once

// The socket, screw and glove share one clock. Distances are centimetres
// measured OUT from the seated head. Only a wall anchor has a drill pass.
namespace solarwork
{
inline double Ramp(double T,double A,double B)
{
    const double V=(T-A)/(B-A);
    if(V<=0.) return 0.;
    if(V>=1.) return 1.;
    return V*V*(3.-2.*V);
}
struct FStroke
{
    double Roll=0., Pressure=0.;
    double Head=0., Tip=0., Bridge=0., Spin=0.;
    double Bore=0., Cut=0.;
    bool Drilling=false;
};
inline FStroke Ratchet(double Torque,bool Fast,bool Anchor=false,bool Clamp=false)
{
    FStroke S;
    if(Anchor && Torque<.48)
    {
        S.Drilling=true;
        // Start the motor just before contact. Ease off once to clear the
        // flutes, then finish the bore. The hole cannot shrink on the pullback.
        const double First=Ramp(Torque,.078,.191);
        const double Clear=Ramp(Torque,.187,.219)*(1.-Ramp(Torque,.219,.248));
        const double Finish=Ramp(Torque,.248,.347);
        const double Withdraw=Ramp(Torque,.351,.479);
        S.Bore=.54*First+.46*Finish;
        S.Cut=Ramp(Torque,.078,.108)*(1.-Ramp(Torque,.17,.19))+
              Ramp(Torque,.248,.27)*(1.-Ramp(Torque,.33,.352));
        S.Pressure=Ramp(Torque,.019,.082)*(1.-Ramp(Torque,.354,.435))*(1.-.19*Clear);
        // The channel is open here. Its rear face sits 12 mm below the head.
        const double Parked=Fast?6.25:5.815;
        S.Tip=3.6-4.8*Ramp(Torque,0.,.078)-3.4*S.Bore+.68*Clear+(Parked+4.6)*Withdraw;
        S.Spin=360.*(3.2*Ramp(Torque,.025,.274)+2.4*Ramp(Torque,.174,.435));
        S.Roll=-2.4*S.Pressure-2.1*S.Cut+1.24*Clear+.81*Ramp(Torque,.38,.43)*(1.-Withdraw);
        return S;
    }
    if(Anchor) S.Bore=1.;
    const double T=Anchor?(Torque-.48)/.52:Torque;
    const double Approach=Ramp(T,0.,.19);
    const double Release=Ramp(T,.855,1.);
    S.Bridge=Clamp?1.95*(1.-Ramp(T,.025,.29)):0.;
    // Let the pre-started screw and washer come down with the loose clamp.
    // The pawl backs up on the middle stroke without reversing the screw.
    const double Advance=Ramp(T,.30,.48);
    const double Reset=Ramp(T,.49,.63);
    const double Seat=Ramp(T,.64,.85);
    double Driven;
    if(Fast)
    {
        Driven=.91*Ramp(T,.30,.72)+.09*Ramp(T,.68,.85);
        S.Spin=1440.*Driven;
        // Rotation around the bit leaves the socket on axis throughout.
        const double Start=Ramp(T,.258,.348)*(1.-Ramp(T,.355,.49));
        const double Load=Ramp(T,.43,.75)*(1.-Ramp(T,.833,.941));
        const double Rebound=Ramp(T,.836,.92)*(1.-Ramp(T,.92,1.));
        S.Roll=-2.5*Start-4.1*Load+1.9*Rebound;
        S.Pressure=Ramp(T,.212,.31)*(1.-Ramp(T,.816,.907));
    }
    else
    {
        S.Spin=39.*Advance+26.*Seat;
        Driven=S.Spin/65.;
        // Ease the handle into the drive. Unload the wrist between strokes.
        S.Roll=-13.+6.*(1.-Approach)+39.*Advance-35.*Reset+26.*Seat-4.8*Release;
        S.Pressure=.67*Ramp(T,.19,.4)*(1.-Ramp(T,.47,.54))+
                   Ramp(T,.62,.77)*(1.-Ramp(T,.85,.98));
    }
    const double Insert=(Anchor?3.5:Clamp?.26:.59)*(1.-Ramp(T,.17,.30));
    S.Head=S.Bridge+Insert+(Fast?.50:.065)*(1.-Driven);
    S.Tip=S.Head+(Anchor?2.25:3.3)*(1.-Approach)+4.9*Release;
    return S;
}
}
