#include "SolarEffects.h"

DEFINE_LOG_CATEGORY_STATIC(LogSolarAudio, Log, All);

solar::sounds::Frame ASolarPawn::SoundFrame() const
{
    solar::sounds::Frame F(Session);
    F.settings=SettingsOpen; F.paused=Paused; F.front=int(Front); F.app=AppView;
    F.dialog=StartTime.open || PlanHelp;
    F.master=Settings.mainVolume; F.effects=Settings.effectVolume;
    F.volumeDrag=SettingsDrag==0 || SettingsDrag==1;
    F.quality=Settings.quality; F.scale=Settings.scale;
    F.radio=RadioPlaying; F.list=RadioList; F.track=RadioSong;
    F.drag=Dragging || Nudging || Session.houseEdit.dragging || Session.houseEdit.shell.active();
    F.blocked=PanelMove.blocked;
    F.tools=Profile.tools; F.coins=Profile.coins;
    F.wallet=Front==Page::Wallet; F.notice=NoticeTime;
    F.placement=PlacementEffect;
    F.life=Life.active; F.running=Life.running; F.speed=Life.rate;
    return F;
}

void ASolarPawn::PlacementFeedback(bool Success)
{
    PlacementEffect=Success?solar::sounds::Cue::Seat:solar::sounds::Cue::Reject;
}

void ASolarPawn::StopFeedback()
{
    if(IsValid(EffectPlayer))
    {
        EffectPlayer->Stop();
        EffectPlayer->DestroyComponent();
    }
    EffectPlayer=nullptr;
    EffectWave=nullptr;
    LastEffect=solar::sounds::Cue::Quiet;
    LastFeedback=-1.;
}

void ASolarPawn::DispatchFeedback(const solar::sounds::Frame& Before)
{
    using namespace solar::sounds;
    // Archive and lab overlays bypass UpdateRadio. Keep their buffers fed too.
    if(!SettingsOpen && (StartTime.open || AppView==8 || AppView==9)) RadioQueue();
    const auto After=SoundFrame();
    PlacementEffect=Cue::Quiet;
    const double Now=FPlatformTime::Seconds();
    if(EffectPlayer && Now-LastFeedback>1.) StopFeedback();
    const float Gain=gain(Settings.mainVolume,Settings.effectVolume);
    if(Gain<=0.f) return;
    const Cue Event=transition(Before,After);
    if(Event==Cue::Quiet || !GetWorld() || !GetWorld()->AllowAudioPlayback()) return;
    // Only one effects stream. A rapid burst never layers clicks or queues old actions.
    const bool Busy=EffectWave && EffectWave->GetAvailableAudioByteCount()>0;
    if(!solar::sounds::allow(LastEffect,Event,Now-LastFeedback,Busy)) return;
    if(Busy) StopFeedback();
    if(!EffectPlayer)
    {
        EffectWave=NewObject<USoundWaveProcedural>(this);
        EffectWave->SetSampleRate(rate);
        EffectWave->NumChannels=1;
        EffectWave->Duration=INDEFINITELY_LOOPING_DURATION;
        EffectWave->bLooping=false;
        EffectPlayer=UGameplayStatics::CreateSound2D(this,EffectWave,Gain,1.f,0.f,nullptr,false,false);
        if(!EffectPlayer) { EffectWave=nullptr; return; }
    }
    // Lazy on the game thread. The cache holds less than 200 KiB for all cues.
    static std::vector<std::int16_t> Cache[int(Cue::Count)];
    auto& Samples=Cache[int(Event)];
    if(Samples.empty()) Samples=synth(Event);
    EffectWave->QueueAudio(reinterpret_cast<const uint8*>(Samples.data()),int32(Samples.size()*sizeof(std::int16_t)));
    if(EffectPlayer->GetPlayState()==EAudioComponentPlayState::Stopped) EffectPlayer->Play();
    LastFeedback=Now;
    LastEffect=Event;
    UE_LOG(LogSolarAudio,Verbose,TEXT("effect=%s gain=%.4f stage=%d step=%d"),
        ANSI_TO_TCHAR(effects[int(Event)].name),Gain,int(Session.stage),int(Session.step));
}
