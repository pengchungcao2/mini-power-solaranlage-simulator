#pragma once
#include "SolarReport.h"
#include <string_view>

namespace solar::report::output
{
enum class Result { Empty,Malformed,Failed,Partial,Saved };
enum class Part { Document,Table,Picture };

// Keep the report primary. Missing sidecars must never hide a verified PDF.
// The storage adapter must exclusively create each file and read it back.
template<class Create,class Read>
Result publish(const Files& files,Create create,Read read)
{
    if(files.pdf.empty()) return Result::Empty;
    if(!files.pdf.starts_with("%PDF-") || !files.pdf.ends_with("%%EOF\n")) return Result::Malformed;
    const auto verified=[&](Part kind,const std::string& bytes)
    {
        return create(kind,bytes) && read(kind)==std::string_view(bytes);
    };
    if(!verified(Part::Document,files.pdf)) return Result::Failed;
    const bool table=files.csv.starts_with("period,") && verified(Part::Table,files.csv);
    const bool picture=files.png.starts_with("\x89PNG\r\n\x1a\n") && verified(Part::Picture,files.png);
    return table && picture?Result::Saved:Result::Partial;
}
}
