// The original .swa contains the last 29 days and remains byte-for-byte
// readable by earlier releases. Keep older readings in a companion tied to
// this exact save body, so rotating the backup or editing a title is safe.
constexpr std::uint32_t dayMagic=0x31594144u; // DAY1
std::uint32_t dayKey(const Bytes& data)
{
    std::size_t start=header;
    if(data.size()>=header+8 && data[4]==titleVersion)
    {
        std::uint32_t length=0;
        std::memcpy(&length,data.data()+header+4,sizeof(length));
        if(length<=maxTitle) start+=8+4*length;
    }
    return checksum(data,start);
}
Path dayFile(const Path& slot,const Bytes& data)
{
    return Path(slot).concat(L".days.").concat(std::to_wstring(dayKey(data)));
}
bool saveDays(const Path& slot,const Bytes& data,const Life& life)
{
    const auto& history=life.recent;
    if(history.earlier.empty()) return true;
    if(history.count!=Life::RecentDays::capacity || history.size()>life.days) return false;
    Bytes image(header);
    Stream<false> out{image,header};
    out(life.year,life.month,life.day,life.days,life.total.pv,life.total.load);
    for(const auto& row:history.earlier) out.dailyReading(row);
    if(!out.ok) return false;
    const std::uint32_t fields[]={dayMagic,dayKey(data),std::uint32_t(history.earlier.size()),checksum(image)};
    std::memcpy(image.data(),fields,header);
    const auto path=dayFile(slot,data);
    return matchesFile(path,&image) || replaceChecked(path,nullptr,image);
}
// Missing/torn companion (including an imported single-file save) only
// removes access to older days. Never pad a gap by manufacturing zeroes.
void restoreDays(const Path& slot,const Bytes& data,Life& life)
{
    if(life.recent.count!=Life::RecentDays::capacity || life.days<=life.recent.count) return;
    const auto available=std::size_t(life.days-life.recent.count);
    constexpr std::size_t prefix=header+4*sizeof(int)+2*sizeof(double), stride=9*sizeof(double);
    std::optional<Bytes> image;
    if(!readImage(dayFile(slot,data),image,prefix+available*stride) || !image || image->size()<prefix) return;
    Stream<true> in{*image};
    unsigned id=0,key=0,count=0,crc=0;
    int year=0,month=0,day=0,days=0;
    double pv=0.,load=0.;
    in(id,key,count,crc,year,month,day,days,pv,load);
    if(!in.ok || id!=dayMagic || key!=dayKey(data) || count>available || image->size()!=prefix+count*stride ||
       crc!=checksum(*image) || year!=life.year || month!=life.month || day!=life.day || days!=life.days ||
       pv!=life.total.pv || load!=life.total.load) return;
    std::vector<Life::Reading> rows(count);
    for(auto& row:rows) in.dailyReading(row);
    if(in.ok && in.offset==image->size()) life.recent.earlier=std::move(rows);
}
void retireDays(const Path& slot,const Bytes& retired,const Bytes& current,const Bytes& backup)
{
    if(retired.size()<header || dayKey(retired)==dayKey(current) || dayKey(retired)==dayKey(backup)) return;
    const auto path=dayFile(slot,retired);
    std::optional<Bytes> image;
    if(!readImage(path,image,header+32+10000000ull*9*sizeof(double)) || !image || image->size()<header) return;
    std::uint32_t fields[4]{};
    std::memcpy(fields,image->data(),header);
    if(fields[0]!=dayMagic || fields[1]!=dayKey(retired) || fields[3]!=checksum(*image)) return;
    std::error_code error;
    fs::remove(path,error);
}
