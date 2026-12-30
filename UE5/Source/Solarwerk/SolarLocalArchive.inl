// A city and two local forecasts can produce byte-identical .swa files.
// Bind to the actual published file, not just its contents. The Windows
// replacement and backup renames preserve each file's ID and last write.
// A copy imported without this identity deliberately uses city weather.
struct LocalImage
{
    Path path;
    unsigned long long file=0,stamp=0;
};
LocalImage localImage(const Path& slot,const Path& file)
{
    LocalImage key;
#ifdef _WIN32
    const auto handle=CreateFileW(file.c_str(),FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                                  nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(handle==INVALID_HANDLE_VALUE) return {};
    BY_HANDLE_FILE_INFORMATION info{};
    const bool ok=GetFileInformationByHandle(handle,&info)!=0;
    CloseHandle(handle);
    if(!ok) return {};
    key.file=(std::uint64_t(info.nFileIndexHigh)<<32)|info.nFileIndexLow;
    key.stamp=(std::uint64_t(info.ftLastWriteTime.dwHighDateTime)<<32)|info.ftLastWriteTime.dwLowDateTime;
#else
    struct stat status{};
    if(::stat(file.c_str(),&status)) return {};
    key.file=status.st_ino;
    std::error_code error;
    key.stamp=static_cast<unsigned long long>(fs::last_write_time(file,error).time_since_epoch().count());
    if(error) return {};
#endif
    if(!key.file) return {};
    key.path=slot;
    if(key.path.extension()==L".bak") key.path.replace_extension();
    key.path.concat(L".weather.").concat(std::to_wstring(key.file));
    return key;
}

constexpr unsigned localMagic=0x31585753u; // SWX1
constexpr std::size_t localBytes=header+2*sizeof(unsigned long long)+5*sizeof(int)+24*sizeof(double);
using Local=weather::LocalClimate;
void climateFields(auto& io,auto& local,auto& lat,auto& lon)
{
    io(local.source,local.cell,local.year,lat,lon);
    for(int m=0;m<12;++m) io(local.ghi[m],local.dhi[m]);
}
Local readLocal(const LocalImage& key,const Bytes& data)
{
    if(key.path.empty()) return {};
    std::optional<Bytes> image;
    if(!readImage(key.path,image,localBytes) || !image || image->size()!=localBytes) return {};
    Stream<true> in{*image};
    unsigned id=0,body=0,size=0,crc=0;
    unsigned long long file=0,stamp=0;
    in(id,body,size,crc,file,stamp);
    if(!in.ok || id!=localMagic || body!=checksum(data,0) || size!=data.size() ||
       crc!=checksum(*image) || file!=key.file || stamp!=key.stamp) return {};
    Local local;
    int lat=0,lon=0;
    climateFields(in,local,lat,lon);
    local.latitude=lat/100000.;
    local.longitude=lon/100000.;
    if(!in.ok || in.offset!=localBytes || !local.valid() || local.source>=weather::cityCount) return {};
    return local;
}
bool writeLocal(const LocalImage& key,const Bytes& data,const Local& local)
{
    if(key.path.empty() || !local.valid()) return false;
    Bytes image(header);
    Stream<false> out{image,header};
    out(key.file,key.stamp);
    const int lat=int(std::round(local.latitude*100000.)),lon=int(std::round(local.longitude*100000.));
    climateFields(out,local,lat,lon);
    if(!out.ok || image.size()!=localBytes) return false;
    const unsigned fields[]={localMagic,checksum(data,0),unsigned(data.size()),checksum(image)};
    std::memcpy(image.data(),fields,header);
    return replaceChecked(key.path,nullptr,image);
}
// Stage the companion before exposing the new .swa. A failure at either
// publication point leaves the previous household and its backup intact.
// Never clean up by slot prefix: it also covers the surviving .bak.
bool withLocal(const Path& slot,const Path& temp,const Bytes& data,const Local& local,
               const Path& retired,auto commit)
{
    const auto old=retired.empty()?LocalImage{}:localImage(slot,retired);
    const auto next=localImage(slot,temp);
    const bool active=local.source>=0;
    if(active && !writeLocal(next,data,local)) return false;
    const bool done=commit();
    std::error_code error;
    if(!done && active) fs::remove(next.path,error);
    if(done && !old.path.empty() && old.path!=next.path) fs::remove(old.path,error);
    return done;
}
