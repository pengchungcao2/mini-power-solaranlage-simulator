#if SOLAR_WITH_FLAC
#include "HAL/FileManager.h"
THIRD_PARTY_INCLUDES_START
// Precompiled-engine builds expose Engine/Source as a shared include root.
#if __has_include("ThirdParty/libFLAC/flac-1.4.3/include/stream_decoder.h")
#include "ThirdParty/libFLAC/flac-1.4.3/include/stream_decoder.h"
#else
#include "flac-1.4.3/include/stream_decoder.h"
#endif
THIRD_PARTY_INCLUDES_END
#include "SolarRadioFLAC.inl"
#endif

void ASolarPawn::ApplyAudioSettings()
{
    const float Effects=solar::sounds::gain(Settings.mainVolume,Settings.effectVolume);
    if(Effects<=0.f) StopFeedback();
    else if(EffectPlayer) EffectPlayer->SetVolumeMultiplier(Effects);

    RadioLevel=FMath::Clamp((Settings.radioVolume+5)/10,0,10);
    const float Radio=solar::sounds::gain(Settings.mainVolume,Settings.radioVolume);
    if(!RadioPlayer)
    {
        // Defer reading a local track while muted. Returning the volume
        // above zero starts it only if the player has not paused the radio.
        if(RadioPlaying && Radio>0.f && !RadioLoading && !RadioFailed) TuneRadio();
        return;
    }
    RadioPlayer->SetVolumeMultiplier(Radio);
    const auto State=RadioPlayer->GetPlayState();
    if(!RadioPlaying || Radio<=0.f)
    {
        if(State!=EAudioComponentPlayState::Stopped) RadioPlayer->SetPaused(true);
        return;
    }
    RadioQueue();
    if(State==EAudioComponentPlayState::Paused) RadioPlayer->SetPaused(false);
    else if(State==EAudioComponentPlayState::Stopped) RadioPlayer->FadeIn(.15f,1.f);
}

void ASolarPawn::SetRadioPlaying(bool Enabled,int32 Song)
{
    const bool Pending=RadioLoading && (Song<0 || Song==RadioSong);
    if(Song>=0) RadioSong=Song;
    Settings.radioEnabled=Enabled;
    RadioPlaying=Enabled;
    if(!SettingsOpen && Settings.radioEnabled!=SavedPreferences.radioEnabled) SavePreferences();
    if(RadioPlaying && RadioLoaded!=RadioSong) { if(!Pending) TuneRadio(); }
    else ApplyAudioSettings();
}

void ASolarPawn::ToggleSettingsRadio()
{
    SetRadioPlaying(!RadioPlaying);
}

// The audio clock is independent from accelerated household time.
void ASolarPawn::RadioQueue()
{
    if(!RadioPlaying || RadioLoaded!=RadioSong || !RadioWave || RadioPCM.Num()==0 ||
       RadioWave->GetAvailableAudioByteCount()>=96000) return;
    int32 Left=96000;
    while(Left>0)
    {
        const int32 N=FMath::Min(Left,RadioPCM.Num()-RadioHead);
        RadioWave->QueueAudio(RadioPCM.GetData()+RadioHead,N);
        RadioHead=(RadioHead+N)%RadioPCM.Num();
        Left-=N;
    }
}

void ASolarPawn::TuneRadio()
{
    const int32 Ticket=++RadioTicket;
    const int32 Song=RadioSong;
    const FString Path=FPaths::ProjectContentDir()/solarfront::Tracks[Song];
    RadioFailed=false;
    RadioLoading=true;
    // Discard the previous source before decoding. It must not outlive a mute.
    if(RadioPlayer) { RadioPlayer->Stop(); RadioPlayer->DestroyComponent(); }
    RadioPlayer=nullptr;
    RadioWave=nullptr;
    RadioLoaded=-1;
    const TWeakObjectPtr<ASolarPawn> OwnerRef(this);
    // Disk work and large PCM copies never run inside the render/game tick.
    Async(EAsyncExecution::Thread,[OwnerRef,Ticket,Song,Path]()
    {
        TArray<uint8> Data;
        bool Flac=false;
#if SOLAR_WITH_FLAC
        const FString File=IFileManager::Get().ConvertToAbsolutePathForExternalAppForRead(*(Path+TEXT(".flac")));
        Flac=solarradio::Decode(TCHAR_TO_UTF8(*File),Data);
#endif
        if(!Flac)
        {
            TArray<uint8> Bytes;
            FWaveModInfo Info;
            if(FFileHelper::LoadFileToArray(Bytes,*(Path+TEXT(".wav"))) && Info.ReadWaveInfo(Bytes.GetData(),Bytes.Num()) &&
                Info.pChannels && Info.pBitsPerSample && Info.pSamplesPerSec && *Info.pChannels==2 &&
                *Info.pBitsPerSample==16 && *Info.pSamplesPerSec==48000 && Info.SampleDataStart &&
                Info.SampleDataSize>=192000 && Info.SampleDataSize%4==0)
                Data.Append(Info.SampleDataStart,Info.SampleDataSize);
        }
        AsyncTask(ENamedThreads::GameThread,[OwnerRef,Ticket,Song,Flac,Data=MoveTemp(Data)]() mutable
        {
            ASolarPawn* P=OwnerRef.Get();
            if(!P || Ticket!=P->RadioTicket || P->RadioSong!=Song) return;
            P->RadioLoading=false;
            auto Failure=[P]()
            {
                P->RadioPlaying=false;
                P->RadioFailed=true;
                P->Notice=TEXT("Titel nicht verfügbar. Mit F5 weiter.");
                P->NoticeTime=2.5f;
                UE_LOG(LogTemp,Warning,TEXT("SolarRadio missing wave or output, title %d"),P->RadioSong+1);
            };
            if(Data.IsEmpty()){ Failure(); return; }
            P->RadioWave=NewObject<USoundWaveProcedural>(P);
            P->RadioWave->SetSampleRate(48000);
            P->RadioWave->NumChannels=2;
            P->RadioWave->Duration=INDEFINITELY_LOOPING_DURATION;
            P->RadioWave->bLooping=false;
            P->RadioPlayer=UGameplayStatics::CreateSound2D(P,P->RadioWave,1.f,1.f,0.f,nullptr,false,false);
            if(!P->RadioPlayer){ P->RadioWave=nullptr; Failure(); return; }
            P->RadioPCM=MoveTemp(Data);
            P->RadioHead=0;
            P->RadioLoaded=Song;
            P->ApplyAudioSettings(); // Read the latest slider values after async loading.
            UE_LOG(LogTemp,Display,TEXT("SolarTrack ready=%d bytes=%d play=%d codec=%s"),
                Song+1,P->RadioPCM.Num(),int(P->RadioPlaying),Flac?TEXT("FLAC"):TEXT("WAV"));
        });
    });
}

bool ASolarPawn::UpdateRadio(APlayerController* PC)
{
    using namespace solarfront;
    float X=0.f,Y=0.f;
    const bool HomeScreen=!LibraryOpen && Session.step==solar::Step::Select && Front==Page::Home;
    const bool Controls=HomeScreen || Paused;
    const bool Click=(Controls || RadioList) && PC->WasInputKeyJustPressed(EKeys::LeftMouseButton) && solarrun::Pointer(PC,X,Y);
    // The art-direction home screen has one compact strip. Volume moves to
    // F7 / F8 and the settings sheet there.
    const bool Compact=HomeScreen && !Paused && homeLayout.modern;
    const solarfront::Rect StationArea=Compact?homeLayout.station:station,SongArea=Compact?homeLayout.songs:songs;
    const bool Toggle=PC->WasInputKeyJustPressed(EKeys::F6) || (Click && Controls && StationArea.hit(X,Y));
    const int Adjust=int(PC->WasInputKeyJustPressed(EKeys::F8) || (Click && Controls && !Compact && louder.hit(X,Y)))-
                     int(PC->WasInputKeyJustPressed(EKeys::F7) || (Click && Controls && !Compact && quieter.hit(X,Y)));
    const int Shift=int(PC->WasInputKeyJustPressed(EKeys::F5))-int(PC->WasInputKeyJustPressed(EKeys::F3));
    int Select=Shift?(RadioSong+Shift+SongCount)%SongCount:-1;
    bool Consumed=false;
    if(!Controls) RadioList=false;
    if(Controls && ((Click && SongArea.hit(X,Y)) || PC->WasInputKeyJustPressed(EKeys::F4)))
    {
        RadioList=!RadioList;
        Consumed=true;
    }
    else if(RadioList && (Click || PC->WasInputKeyJustPressed(EKeys::Escape)) && !Adjust && !Toggle)
    {
        if(Click) for(int I=0;I<SongCount;++I) if(song(I).hit(X,Y)) Select=I;
        RadioList=false;
        Consumed=true;
    }
    if(Adjust)
    {
        const int Volume=FMath::Clamp(Settings.radioVolume+10*Adjust,0,100);
        if(Settings.radioVolume!=Volume)
        {
            Settings.radioVolume=Volume;
            ApplyAudioSettings();
            SavePreferences();
        }
    }
    if(Select>=0 || Toggle) SetRadioPlaying(Select>=0 || !RadioPlaying,Select);
    RadioQueue();
    if(Toggle || Adjust || Select>=0)
    {
        Notice=FString::Printf(TEXT("%02d  ·  %s  ·  %d %%  ·  F3 / F5 Titel  ·  F6 %s"),
            RadioSong+1,Tracks[RadioSong],Settings.radioVolume,RadioPlaying?TEXT("Pause"):TEXT("Start"));
        NoticeTime=HomeScreen?0.f:2.3f;
        UE_LOG(LogTemp,Display,TEXT("SolarRadio play=%d gain=%d bytes=%d offset=%d track=%d"),int(RadioPlaying),RadioLevel,RadioPCM.Num(),RadioHead,RadioSong+1);
    }
    return Consumed || (Click && (Toggle || Adjust));
}
