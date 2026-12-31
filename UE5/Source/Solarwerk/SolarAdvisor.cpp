#include "SolarAdvisor.h"
#include "Async/Async.h"
#include "Async/ParallelFor.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformFile.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#include "Windows/AllowWindowsPlatformTypes.h"
#include <commdlg.h>
#include "Windows/HideWindowsPlatformTypes.h"
#pragma comment(lib,"Comdlg32.lib")
#endif

namespace solaradvice
{
// Cap work even on high-core-count PCs to keep the game responsive.
static void EvaluateRows(int count,const std::function<void(int)>& row)
{
    std::atomic<int> nextRow{0};
    ParallelFor(FMath::Min(4,count),[&](int32)
    {
        for(int i=nextRow++;i<count;i=nextRow++) row(i);
    });
}

void State::begin(const solar::Build& house,std::uint64_t enabledUnits)
{
    if(!ready()) return;
    // A fresh load calculation starts with every candidate. Returning
    // from a plan, in contrast, keeps the old list and its active filters.
    if(view==Screen::Usage) clearFilters();
    change(Screen::Busy);
    revision=solar::contract::revision();
    powerRevision=solar::powercontrol::revision();
    market=solar::delivery::countryIndex();
    rear=house.rearEnabled;
    thermal=solar::storagecycle::temperatureEnabled();
    pending=MakeShared<Job,ESPMode::ThreadSafe>();
    pending->loads=std::make_shared<const solar::usage::Timeline>(useCsv?csv.intervals:profile.intervals);
    const double price=solar::contract::price(),base=solar::contract::fixedAnnual(),feed=solar::contract::feedIn();
    // No reference to the pawn, viewport, mutable tariff or save in the worker.
    AsyncThread([work=pending,plan=house,price,base,feed,enabledUnits]()
    {
        work->result=solar::recommend::run(plan,*work->loads,price,base,solar::baseBudget,work->horizon,feed,
                                            &work->progress,&work->cancelled,EvaluateRows,enabledUnits);
        work->done.store(true,std::memory_order_release);
    },8*1024*1024,TPri_Normal);
}

bool State::poll()
{
    if(view!=Screen::Busy) return true;
    if(!pending || !pending->done.load(std::memory_order_acquire)) return false;
    filter();
    showPicks();
    return true;
}

void State::readFile(const FString& path)
{
    // Bypass packaged content roots only for this explicitly selected file.
    preview={};
    preview.error="Datei nicht lesbar oder zu groß";
    change(Screen::File);
    TUniquePtr<IFileHandle> source(FPlatformFileManager::Get().GetPlatformPhysical().OpenRead(*path));
    if(!source) return;
    const int64 size=source->Size();
    if(size<1 || size>32*1024*1024) return;
    TArray<uint8> bytes;
    bytes.SetNumUninitialized(int32(size));
    if(source->Read(bytes.GetData(),size))
        preview=solar::usagecsv::parse(std::string_view(reinterpret_cast<const char*>(bytes.GetData()),size_t(size)));
}

void State::browse()
{
#if PLATFORM_WINDOWS
    TArray<WCHAR> path;
    path.SetNumZeroed(32768);
    OPENFILENAMEW dialog{};
    dialog.lStructSize=sizeof(dialog);
    dialog.hwndOwner=::GetActiveWindow();
    dialog.lpstrFilter=L"CSV (*.csv)\0*.csv\0\0";
    dialog.lpstrFile=path.GetData();
    dialog.nMaxFile=path.Num();
    dialog.Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_HIDEREADONLY;
    if(::GetOpenFileNameW(&dialog)) readFile(FString(path.GetData()));
#endif
}
}
