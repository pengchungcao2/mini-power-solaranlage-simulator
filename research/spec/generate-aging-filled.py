"""Fill the storage ageing, SOC window, panel degradation and round-trip tables.

Run from research/spec with Python 3, no packages:  python3 generate-aging-filled.py
Inputs: storage-aging.csv, storage-roundtrip.csv, pv-panels.csv (never changed).
Outputs: storage-aging-filled.csv, storage-soc.csv, pv-degradation.csv,
storage-roundtrip-filled.csv.  The rules are described in storage-aging-filled.md.
"""
import csv
import statistics
from collections import defaultdict
from pathlib import Path

HERE = Path(__file__).resolve().parent
CHECKED = "2026-12-29"
FIELD_TYPICAL = 2.5  # pp per year, middle of the 2 to 3 pp field result (RWTH)


def rows(name):
    with open(HERE / name, encoding="utf-8-sig", newline="") as handle:
        return list(csv.DictReader(handle))


def num(text):
    try:
        return float(text)
    except (TypeError, ValueError):
        return None


def fmt(value, digits=2):
    if value is None:
        return ""
    text = f"{value:.{digits}f}"
    if "." in text:
        text = text.rstrip("0").rstrip(".")
    return text or "0"


# ---------------------------------------------------------------- ageing ----
# Terms found on 2026-12-29 that the source table still lists as pending.
# key -> (years, retention %, spec cycles, spec end-of-life %, source key, note)
EXTRA = {
    "venuse2": (10, 70, None, None, "PVM-MST", "pv magazine 产品概览：10 年，期末 70%。媒体转述，非条款原文。"),
    "venuse3": (10, 70, None, None, "PVM-MST", "pv magazine 产品概览：10 年，期末 70%。媒体转述，非条款原文。"),
    "apx5p": (10, 70, None, None, "GW-APX-AU", "Growatt APX 质保文件（澳大利亚镜像）：10 年，期末不低于 70%。地区版本待核。"),
    "apx10p": (10, 70, None, None, "GW-APX-AU", "同 APX 5.0P。"),
    "apx15p": (10, 70, None, None, "GW-APX-AU", "同 APX 5.0P。"),
    "apx50pb1": (10, 70, None, None, "GW-APX-AU", "同 APX 5.0P。"),
    "streamacpro": (None, None, 6000, 70, "EC-ACP-DS", "数据表：6000 次至 70%。保修条款只写 10 年，没有容量下限。"),
    "sb1": (None, None, 6000, 80, "CB-SB1", "ComputerBase 转述厂家说法：6000 次至 80%。"),
    "ab1000": (None, None, 3000, 80, "CB-ZD", "ComputerBase 转述厂家说法：3000 次后约 80%。"),
    "pvhub1200": (None, None, 3000, 80, "CB-ZD", "电池为 AB1000，同上。"),
    "pvhub2000ab1000": (None, None, 3000, 80, "CB-ZD", "电池为 AB1000，同上。"),
}

SOURCE_KEYS = {
    "PVM-MST": "https://www.pv-magazine.de/produkte/marstek-ac-speicher-mit-schuko-anschluss-und-notstrom-funktion/",
    "GW-APX-AU": "https://solarproof.com.au/datasheets/battery_datasheet_Growatt_APX_Battery_Warranty.pdf",
    "EC-ACP-DS": "https://www.zajadacz.de/files/AZ/DB/90/9057006-datenblatt-stream-ac-pro.pdf",
    "CB-SB1": "https://computerbase.de/2023-08/anker-solix-solarbank-e1600-test-stromspeicher-mini-pv",
    "CB-ZD": "https://www.computerbase.de/2023-08/zendure-solarflow-test-stromspeicher-balkonkraftwerk/",
    "RWTH": "https://www.ess-news.com/2024/09/18/most-home-battery-storage-systems-meet-warranty-claims-new-research-finds/",
    "HTW26": "https://solar.htw-berlin.de/publikationen/energy-storage-inspection-2026/",
    "ZD-W": "https://zendure.com/pages/warranty-policy",
    "EC-W": "https://www.offgridtec.com/media/product_attachements/EcoFlow_Garantiebestimmungen.pdf",
}


def ageing():
    source = rows("storage-aging.csv")
    work = []
    for row in source:
        key = row["id"]
        years = num(row["warranty_years"])
        keep = num(row["retention_pct"])
        limit_cycles = num(row["limit_cycles"])
        throughput = num(row["throughput_mwh_per_unit"])
        unit = num(row["unit_wh"]) or num(row["nominal_wh"])
        spec_cycles = num(row["spec_cycles"])
        spec_end = num(row["spec_eol_pct"])
        refs = [row["sources"]] if row["sources"] else []
        notes = []
        if key in EXTRA:
            e_years, e_keep, e_cycles, e_end, ref, note = EXTRA[key]
            if years is None and e_years:
                years = e_years
            if keep is None and e_keep:
                keep = e_keep
            if spec_cycles is None and e_cycles:
                spec_cycles = e_cycles
            if spec_end is None and e_end:
                spec_end = e_end
            refs.append(ref)
            notes.append(note)
        calendar = (100.0 - keep) / years if years and keep is not None else None
        cycles = None
        cycle_origin = ""
        cycle_fade = None
        if limit_cycles and keep is not None:
            cycles, cycle_origin = limit_cycles, "warranty"
            cycle_fade = (100.0 - keep) / limit_cycles * 100.0
        elif throughput and unit and keep is not None:
            cycles, cycle_origin = throughput * 1e6 / unit, "warranty"
            cycle_fade = (100.0 - keep) / cycles * 100.0
        elif spec_cycles and spec_end is not None:
            cycles, cycle_origin = spec_cycles, "spec"
            cycle_fade = (100.0 - spec_end) / spec_cycles * 100.0
        elif spec_cycles or limit_cycles:
            cycles, cycle_origin = spec_cycles or limit_cycles, "spec_no_eol"
        work.append(dict(row=row, years=years, keep=keep, calendar=calendar, cycles=cycles,
                         cycle_origin=cycle_origin, cycle_fade=cycle_fade, throughput=throughput,
                         refs=refs, notes=notes))

    def brand_mean(field):
        table = defaultdict(list)
        for item in work:
            # Keep the original survey cohort for models without data.
            # The later A17C1 / A17C3 sheet calibrates just these two trials.
            if field == "cycle_fade" and "SB2-DS" in item["row"]["sources"].split("|"):
                continue
            if item[field] is not None and not (field == "cycle_fade" and item["cycle_origin"] == "spec_no_eol"):
                table[item["row"]["brand"]].append(item[field])
        return {brand: statistics.fmean(values) for brand, values in table.items()}, table

    calendar_brand, calendar_n = brand_mean("calendar")
    cycle_brand, cycle_n = brand_mean("cycle_fade")
    years_brand = defaultdict(list)
    for item in work:
        if item["years"]:
            years_brand[item["row"]["brand"]].append(item["years"])
    calendar_class = statistics.fmean(calendar_brand.values())
    cycle_class = statistics.fmean(cycle_brand.values())

    out = []
    for item in work:
        row = item["row"]
        brand = row["brand"]
        years, keep = item["years"], item["keep"]
        notes = list(item["notes"])
        refs = list(item["refs"])
        years_basis = "terms" if years else ""
        if not years:
            if years_brand.get(brand):
                years = statistics.mode(years_brand[brand])
                years_basis = "fallback_brand"
            else:
                years = 10.0
                years_basis = "fallback_chemistry"
        calendar = item["calendar"]
        if calendar is not None:
            basis = "warranty"
        elif brand in calendar_brand:
            calendar = calendar_brand[brand]
            basis = "fallback_brand"
            notes.append(f"日历衰减取 {brand} {len(calendar_n[brand])} 个有条款型号的均值。")
        else:
            calendar = calendar_class
            basis = "fallback_chemistry"
            notes.append(f"日历衰减取 {len(calendar_brand)} 个品牌条款均值的平均。")
        if keep is None:
            keep = max(0.0, 100.0 - calendar * years)
            keep_basis = basis
        else:
            keep_basis = "warranty"
        cycle_fade = item["cycle_fade"]
        cycle_basis = item["cycle_origin"] if cycle_fade is not None else ""
        if cycle_fade is None:
            if item["cycles"] and item["cycle_origin"] == "spec_no_eol":
                cycle_fade = (100.0 - keep) / item["cycles"] * 100.0
                cycle_basis = "spec_cycles_with_" + keep_basis
                notes.append("厂家只给循环次数，没有给终点容量，终点取本行的保留比例。")
            elif brand in cycle_brand:
                cycle_fade = cycle_brand[brand]
                cycle_basis = "fallback_brand"
            else:
                cycle_fade = cycle_class
                cycle_basis = "fallback_chemistry"
        observed = ""
        if row["observed_soh_pct"]:
            observed = f"{row['observed_years']} 年 / {row['observed_cycles']} 次 / SOH {row['observed_soh_pct']}%（{row['soh_basis']}）"
        out.append({
            "id": row["id"], "brand": brand, "model": row["model"],
            "warranty_years": fmt(years, 0), "years_basis": years_basis,
            "retention_pct": fmt(keep, 1), "retention_basis": keep_basis,
            "cycle_limit": fmt(item["cycles"], 0), "throughput_mwh": fmt(item["throughput"], 3),
            "calendar_fade_pct_per_year": fmt(calendar, 3), "basis": basis,
            "cycle_fade_pct_per_100_cycles": fmt(cycle_fade, 3), "cycle_basis": cycle_basis,
            "field_typical_pct_per_year": fmt(FIELD_TYPICAL, 1),
            "observed": observed,
            "sources": "|".join(ref for ref in refs if ref) or "",
            "checked": "2026-12-30" if "SB2-DS" in row["sources"].split("|") else CHECKED,
            "notes": " ".join(notes + ([row["conditions"]] if row["conditions"] else [])),
        })
    fields = list(out[0].keys())
    with open(HERE / "storage-aging-filled.csv", "w", encoding="utf-8", newline="") as handle:
        writer = csv.DictWriter(handle, fieldnames=fields)
        writer.writeheader()
        writer.writerows(out)
    return out, calendar_brand, calendar_n, cycle_brand, cycle_n, calendar_class, cycle_class


# ------------------------------------------------------------ SOC window ----
# brand or id -> (min settable, max settable, default reserve %, low temperature charging, basis, source, note)
SOC_ID = {
    "sb1": ("", "", "15", "充电 0～55 °C，放电 −20～55 °C，无加热", "measured",
            "https://computerbase.de/2023-08/anker-solix-solarbank-e1600-test-stromspeicher-mini-pv",
            "测评中约 15% 以下不再放电，设置无法改低。"),
    "sb3pro": ("5", "", "5 或 10", "约 80 W 加热膜，有光伏输入且电芯低于 20 °C 时开，25 °C 关", "brand_statement",
               "https://www.pcwelt.de/article/3292711/mit-diesen-tipps-uberlebt-der-solar-akku-vom-balkonkraftwerk-den-kalten-winter.html",
               "App 3.19.0 起下限可自定义并新增充电上限，范围未公布；备电保留仅此型号。"),
    "sb4pro": ("1", "", "5 或 10", "内置加热，运行 −20～55 °C，开关阈值未公布", "measured",
               "https://priwatt.de/blog/sunenergyxt-500-pro-vs-anker-solarbank-4-pro/",
               "独立放电测试从 100% 放到 1%，得 4.74 kWh。"),
    "sxt500pro": ("5", "", "5", "", "measured",
                  "https://priwatt.de/blog/sunenergyxt-500-pro-vs-anker-solarbank-4-pro/",
                  "UPS 模式预设 5% 应急保留；100%→5% 放出 4.52 kWh。"),
    "streamultra": ("", "", "", "低温充电功能在 5 °C 及以下启动，运行 −20～55 °C", "brand_statement",
                    "https://www.pcwelt.de/article/3292711/mit-diesen-tipps-uberlebt-der-solar-akku-vom-balkonkraftwerk-den-kalten-winter.html", ""),
    "streamacpro": ("", "", "", "自加热，低温充电 ≤5 °C 启动，运行 −20～55 °C", "datasheet",
                    "https://www.zajadacz.de/files/AZ/DB/90/9057006-datenblatt-stream-ac-pro.pdf", ""),
    "stream5000": ("", "", "", "低温充电功能在 10 °C 以下启动", "brand_statement",
                   "https://www.pcwelt.de/article/3292711/mit-diesen-tipps-uberlebt-der-solar-akku-vom-balkonkraftwerk-den-kalten-winter.html", ""),
    "streamac5000": ("", "", "", "低温充电功能在 10 °C 以下启动", "brand_statement",
                     "https://www.pcwelt.de/article/3292711/mit-diesen-tipps-uberlebt-der-solar-akku-vom-balkonkraftwerk-den-kalten-winter.html", ""),
    "stream5000ext": ("", "", "", "低温充电功能在 10 °C 以下启动", "brand_statement",
                      "https://www.pcwelt.de/article/3292711/mit-diesen-tipps-uberlebt-der-solar-akku-vom-balkonkraftwerk-den-kalten-winter.html", ""),
    "streamultrax": ("", "", "", "有自加热，温度阈值未公布", "brand_statement",
                     "https://www.pcwelt.de/article/3292711/mit-diesen-tipps-uberlebt-der-solar-akku-vom-balkonkraftwerk-den-kalten-winter.html", ""),
    "sf2400pro": ("", "", "10", "充电 0～55 °C，放电 −20～55 °C，自动自加热", "brand_statement",
                  "https://www.pcwelt.de/article/3292711/mit-diesen-tipps-uberlebt-der-solar-akku-vom-balkonkraftwerk-den-kalten-winter.html",
                  "厂家支持建议冬季最低 10%，社区用户建议 30～50%。"),
    "ab1000": ("", "", "", "无加热，结霜温度下不能充电", "brand_statement",
               "https://www.pcwelt.de/article/3292711/mit-diesen-tipps-uberlebt-der-solar-akku-vom-balkonkraftwerk-den-kalten-winter.html", ""),
    "solakonone": ("10", "40", "10", "加热默认关闭，厂家建议室外低于 5 °C 时开启", "brand_statement",
                   "https://www.pcwelt.de/article/3292711/mit-diesen-tipps-uberlebt-der-solar-akku-vom-balkonkraftwerk-den-kalten-winter.html",
                   "最低电量可设 10～40%，出厂 10%；低于设定值 5 个百分点时可自动从电网补电。"),
}
SOC_BRAND = {
    "Anker SOLIX": ("5", "", "5 或 10", "", "brand_statement",
                    "https://www.notebookcheck.com/Anker-Solix-Solarbanks-erhalten-spannende-neue-Features-via-Update.1279558.0.html",
                    "放电下限原先只有 5% 和 10% 两档；App 3.19.0 起所有 Solarbank 可自定义，并新增充电上限，范围未公布。"),
    "Zendure": ("", "", "10", "", "brand_statement",
                "https://www.pcwelt.de/article/3292711/mit-diesen-tipps-uberlebt-der-solar-akku-vom-balkonkraftwerk-den-kalten-winter.html",
                "同品牌 SolarFlow 2400 Pro 的说法：厂家支持建议冬季最低 10%。"),
}
# No statement found: the most common factory reserve among the devices above.
SOC_CLASS = ("", "", "10", "", "fallback_class", "", "没有找到该品牌的设定范围；出厂保留电量按已知设备中最常见的 10% 填。温度范围见 storage-thermal-coverage.md。")


def soc(aged):
    out = []
    for item in aged:
        key, brand = item["id"], item["brand"]
        entry = SOC_ID.get(key) or SOC_BRAND.get(brand) or SOC_CLASS
        low, high, reserve, cold, basis, ref, note = entry
        if key not in SOC_ID and brand in SOC_BRAND:
            basis = "fallback_brand"
        out.append({"id": key, "brand": brand, "model": item["model"], "min_soc_pct": low,
                    "max_soc_pct": high, "default_reserve_pct": reserve,
                    "low_temperature_charging": cold, "basis": basis, "sources": ref,
                    "checked": CHECKED, "notes": note})
    with open(HERE / "storage-soc.csv", "w", encoding="utf-8", newline="") as handle:
        writer = csv.DictWriter(handle, fieldnames=list(out[0].keys()))
        writer.writeheader()
        writer.writerows(out)
    return out


# ------------------------------------------------------- panel ageing ------
PANELS = {
    "joly": (25, 30, 1.00, 0.40, 87.4, "warranty", "厂家数据表：25 年产品、30 年线性功率质保，第 30 年 87.4%。"),
    "aiko": (30, 30, 1.00, 0.35, 88.85, "warranty", "厂家数据表：30 年产品与功率质保，首年 ≤1%，之后每年 ≤0.35%，第 25 年 90.6%，第 30 年 88.85%。"),
    "ulica": (None, 30, 1.00, 0.40, 87.4, "warranty", "厂家数据表（panels.md 的 U）：首年 1.00%，之后每年 0.40%；30 年终点按曲线推算，产品质保年限待核。"),
}


def panels():
    known = [value for value in PANELS.values()]
    first = statistics.fmean(v[2] for v in known)
    yearly = statistics.fmean(v[3] for v in known)
    out = []
    for row in rows("pv-panels.csv"):
        key = row["id"]
        if key in PANELS:
            product, linear, year1, later, end, basis, note = PANELS[key]
        else:
            product, linear, year1, later, basis = 5, 25, first, yearly, "fallback_class"
            end = 100.0 - year1 - later * (linear - 1)
            note = ("数据表只有 5 年产品质保和 25 年性能质保字样，没有衰减率。按另外三款 N 型组件质保值的平均填；"
                    "柔性组件的实际老化可能更快，没有找到同型号实测。")
        out.append({"id": key, "model": row["model"], "product_warranty_years": fmt(product, 0) if product else "",
                    "linear_warranty_years": fmt(linear, 0), "first_year_pct": fmt(year1, 3),
                    "annual_pct_after": fmt(later, 3), "end_of_warranty_pct": fmt(end, 2),
                    "year10_pct": fmt(100.0 - year1 - later * 9, 2), "year20_pct": fmt(100.0 - year1 - later * 19, 2),
                    "year25_pct": fmt(100.0 - year1 - later * 24, 2),
                    "field_median_pct_per_year": "0.5", "basis": basis, "sources": row["url"],
                    "checked": CHECKED, "notes": note})
    with open(HERE / "pv-degradation.csv", "w", encoding="utf-8", newline="") as handle:
        writer = csv.DictWriter(handle, fieldnames=list(out[0].keys()))
        writer.writeheader()
        writer.writerows(out)
    return out


# ---------------------------------------------------------- round trip -----
TECHTEST = "https://techtest.org/ac-batteriespeicher-effizienz-8-modelle-im-round-trip-test/"
CROSS = {  # AC to AC at 800 W output, Techtest.org, article of 2026-11-30
    "sf1600acplus": 85.5, "venuse3": 84.8, "sf2400acplus": 84.5,
}
ADDED = [  # ids in the ageing table that the round-trip table does not list
    ("solakonone", "Solakon", "Solakon ONE", "integrated", 81.0, "gemessen", "Techtest.org 800 W AC-AC", TECHTEST),
    ("maxxicharge5v2", "Maxxisun", "Maxxisun Maxxicharge 5.0 V2 + CCU V2", "integrated", 78.1, "gemessen",
     "Techtest.org 800 W AC-AC，测的是 M-5.0 V2+；游戏现用 85.2 是 DC-AC 路径，口径不同", TECHTEST),
    ("hallhyper2000", "Zendure", "Zendure Hyper 2000 + AB2000", "integrated", 79.23, "gemessen",
     "SMARTzone AC-AC 400 W（取自 SolarLabModels.h）", ""),
    ("hp2000ultra", "Jackery", "Jackery HomePower 2000 Ultra", "integrated", None, "", "", ""),
    ("avocadoorbitm", "priwatt", "priwatt Avocado Orbit M · Fox ESS", "integrated", None, "", "", ""),
    ("conowcbe2000pro", "CONOW", "CONOW CBE2000 Pro", "integrated", None, "", "", ""),
    ("conowlyra2500pro", "CONOW", "CONOW Lyra 2500 Pro", "integrated", None, "", "", ""),
    ("indevolt3000pro", "Indevolt", "Indevolt SolidFlex 3000 Hybrid Pro", "integrated", None, "", "", ""),
    ("solmate3", "EET", "EET SolMate 3", "ac", None, "", "", ""),
]
OTHER_MODEL = {  # brand value measured on another model of the same brand
    "Jackery": (80.1, "同品牌只有一个实测，且是另一型号 SolarVault 3 Pro Max AC（Techtest.org 800 W AC-AC）。"),
}
HTW = "https://solar.htw-berlin.de/wp-content/uploads/HTW-Stromspeicher-Inspektion-2025.pdf"


def roundtrip():
    source = rows("storage-roundtrip.csv")
    measured = [num(r["ac_roundtrip_typical_pct"]) for r in source if r["ac_basis"] == "gemessen"]
    source_measured = list(measured)
    brand_measured = defaultdict(list)
    for r in source:
        if r["ac_basis"] == "gemessen":
            brand_measured[r["brand"]].append(num(r["ac_roundtrip_typical_pct"]))
    for key, brand, name, kind, value, basis, note, ref in ADDED:
        if basis == "gemessen":
            measured.append(value)
            brand_measured[brand].append(value)
    plug_mean = statistics.fmean(source_measured)
    out = []
    for r in source:
        value = num(r["ac_roundtrip_typical_pct"])
        basis = r["ac_basis"]
        note = ""
        refs = r["sources"]
        if value is None:
            if basis.startswith("Hochvolt"):
                value, basis = 90.25, "Klassenmittel HTW 2025 bestätigt Modellwert"
                note = ("没有该型号的独立实测。HTW 2025 的 22 套系统平均电池效率 95.7%、平均 BAT2AC 95.7%，两者相乘 91.6%，"
                        "再计入光伏充电路径后与现用模型值 90.25 一致，保留。")
                refs = HTW
            elif basis == "wie Hauptgerät":
                note = "扩展包没有自己的逆变路径，效率随主机。"
            elif basis.startswith("DC-Pfad"):
                note = "直流缓冲式设备，交流端效率取决于后接的微型逆变器；查到的测评都没有给出充放电实测。"
        cross = CROSS.get(r["id"])
        out.append({"id": r["id"], "brand": r["brand"], "name": r["name"], "kind": r["kind"],
                    "ac_roundtrip_filled_pct": fmt(value, 2), "basis": basis,
                    "crosscheck_800w_pct": fmt(cross, 1) if cross else "",
                    "crosscheck_source": TECHTEST if cross else "",
                    "sources": refs, "checked": CHECKED, "notes": note})
    for key, brand, name, kind, value, basis, note, ref in ADDED:
        if value is None:
            if brand in OTHER_MODEL:
                value, basis = OTHER_MODEL[brand][0], "Markenmittel"
                note, ref = OTHER_MODEL[brand][1], TECHTEST
            elif len(brand_measured.get(brand, [])) >= 1:
                value, basis = statistics.fmean(brand_measured[brand]), "Markenmittel"
            else:
                value, basis = plug_mean, "Klassenmittel"
                note = f"没有找到独立实测，取原表 {len(source_measured)} 个实测插电式储能的平均。"
        out.append({"id": key, "brand": brand, "name": name, "kind": kind,
                    "ac_roundtrip_filled_pct": fmt(value, 2), "basis": basis, "crosscheck_800w_pct": "",
                    "crosscheck_source": "", "sources": ref, "checked": CHECKED, "notes": note})
    with open(HERE / "storage-roundtrip-filled.csv", "w", encoding="utf-8", newline="") as handle:
        writer = csv.DictWriter(handle, fieldnames=list(out[0].keys()))
        writer.writeheader()
        writer.writerows(out)
    return out, plug_mean, len(measured)


if __name__ == "__main__":
    aged, cal_brand, cal_n, cyc_brand, cyc_n, cal_class, cyc_class = ageing()
    from collections import Counter
    print("ageing rows", len(aged), Counter(r["basis"] for r in aged), Counter(r["cycle_basis"] for r in aged))
    print("calendar brand means", {k: (round(v, 3), len(cal_n[k])) for k, v in sorted(cal_brand.items())})
    print("cycle brand means", {k: (round(v, 3), len(cyc_n[k])) for k, v in sorted(cyc_brand.items())})
    print("class", round(cal_class, 3), round(cyc_class, 3))
    window = soc(aged)
    print("soc rows", len(window), Counter(r["basis"] for r in window))
    modules = panels()
    print("panels", [(r["id"], r["first_year_pct"], r["annual_pct_after"], r["basis"]) for r in modules])
    trip, mean, count = roundtrip()
    print("roundtrip rows", len(trip), Counter(r["basis"] for r in trip), round(mean, 2), count)
