#!/usr/bin/env python3
"""Fill the own-consumption table for every storage, inverter and microinverter.

Reads storage-standby.csv (the 120 storage rows and their test readings),
adds the readings collected on 2026-12-29, fills what is still missing with
the mean of the same brand in the same group and, failing that, the mean of
the group, and writes

  research/spec/standby-filled.csv
  UE5/Source/Solarwerk/SolarStandbyData.inl

Run from anywhere:  python3 research/spec/generate-standby-filled.py
Only the standard library is used.
"""
import csv
from pathlib import Path

here = Path(__file__).resolve().parent
root = here.parents[1]

# id -> (awake total W, share taken from the grid, rest W at the floor or None,
#        basis, sources, condition)
# awake: switched on, no charge and no discharge, grid mode, off-grid socket off.
# rest:  what remains when the unit is empty and may sleep. None = no sleep
#        reading, the awake value is kept.
M, F, U = "measured", "manufacturer", "user_report"
direct = {
    "sf800plus": (1.6, 0.0, None, M, "T12|T18", "并网待机，电网 0 W，电池 1.6 W"),
    "sf1600acplus": (3.0, 1 / 3.0, None, M, "T48", "唤醒待机，电网 1 W，电池 2 W"),
    "sf2400ac": (3.6, 0.0, None, M, "T12", "并网待机，电网 0 W，电池 3.6 W"),
    "sf2400acplus": (3.4, 0.7 / 3.4, None, M, "T7|T12", "并网待机，电网 0.7 W，电池 2.7 W"),
    "sf2400pro": (3.64, 0.74 / 3.64, None, M, "T12|T13|T36", "唤醒待机，电网 0.74 W，电池 2.9 W；CHIP 整机 5.8 W 未混入"),
    "sf4000mixpro": (6.76, 0.0, None, M, "T4|T3", "并网待机，电网 0 W，电池 6.76 W"),
    "sf4000mixacplus": (7.0, 1.0, None, M, "T51", "10% SOC 时电网侧 7 W，作保留电量状态的读数"),
    "hb4020x": (7.5, 1.0, None, M, "T16", "正常待机 7.5 W 全部取自电网"),
    "hb1920ac": (4.39, 4 / 4.39, 2.84, M, "T22|T21", "唤醒 4 W + 0.39 W；深睡 2.6 W + 0.24 W"),
    "hp2000ultra": (9.6, 1 / 9.6, None, M, "T12", "比较表 Hybrid 行，电网 1 W，电池 8.6 W"),
    "hallhyper2000": (6.08, 1.5 / 6.08, None, M, "T27|ZF1|ZF2", "插头 1.5 W，电池 110 Wh/日；论坛用户另报 10–20 W，未混入"),
    "hyper2000": (6.08, 1.5 / 6.08, None, M, "T27|ZF1|ZF2", "与 hallhyper2000 同一主机，读数相同"),
    "sb2ac": (8.8, 1.0, 1.4, M, "T20", "无光照唤醒时 Schuko 侧 8.8 W；夜间可休眠，休眠取扩展包类均值"),
    "sb3pro": (8.6, 1.0, 1.4, M, "T0|T2", "两份测评 9.5 W 与 7.7 W 的均值；睡眠时插头 0 W，电芯侧取扩展包类均值"),
    "sb4pro": (7.4, 3.5 / 7.4, None, M, "T35|T14", "CHIP 整机待机 7.4 W，其中插头 3.5 W"),
    "sbmaxac": (7.0, 1.0, None, M, "SZM", "SMARTzone 2026-09-22：自耗 7 W，未拆两路；开离网口另为 2.64 W + 29 W"),
    "stream5000": (7.4, 1.0, None, M, "T38|T25", "CHIP 普通待机 7.4 W，开离网口 9.6 W"),
    "streamac5000": (6.0, 1.0, None, M, "T6", "离网口关闭 6 W，开 UPS 约 9 W"),
    "streamultra": (5.8, 1.0, None, M, "T37", "CHIP 普通待机 5.8 W，开离网口 8.3 W"),
    "streamultrax": (5.0, 1.0, None, M, "T24|T23", "智能插头夜间 5 W"),
    "sxt500pro": (8.0, 0.5, None, M, "PVE|VF", "固件 9.1.3 静息整机 8 W，电网与电池交替供电"),
    "venuse3": (7.0, 1.0, None, M, "T43|T19", "智能插头 7 W，10% SOC 时 8 W"),
    "venusd": (7.0, 1.0, None, M, "T70|T69", "整机并网 7 W，10% SOC 同值"),
    "jupitercplus": (4.57, 0.3 / 4.57, None, M, "T45", "带一个扩展包：插头 0.3 W，24 h SOC 降 2%（5.12 kWh）"),
    "maxxicharge5v2": (7.0, 0.0, None, M, "T78", "CCU V2 满电接直流电源约 7 W，开 UPS 约 25 W"),
    "conowcbe2000pro": (11.5, 0.0, None, F, "CBE", "手册第 15–16 页，关旁路自耗 11.5 W"),
    # DC-coupled hubs in front of a microinverter.
    "pvhub1200": (10.0, 0.0, None, U, "ZF1", "Zendure 论坛用户：SF1200 约 10 W，应用内读数"),
}
# Whole systems with a hybrid inverter. Night draw of the inverter from the
# data sheet, battery side from owners' readings.
huawei_awake, huawei_rest = 55.5, 20.5
huawei_note = ("逆变器夜间 < 5.5 W（厂家数据表 HWN|HWD）；电池未进待机时约 50 W（论坛 PF1 标题），"
               "到最低 SOC 后 10–20 W 取中值 15 W（AK1，转述）")
# Named readings of the HTW Berlin inspection 2026, discharged state.
htw = [("SAX Power Home Plus", 4.0), ("Fox ESS PQ-H3-Ultra-10.0 + EQ3300-5", 4.0),
       ("KOSTAL PLENTICORE MP G3 M 4.6", 5.0), ("SMA Sunny Boy Smart Energy 5.0", 12.0),
       ("anonymous", 64.0)]
rack_class = sum(v for _, v in htw) / len(htw)
# One battery module more on a host: RCT 0.6 W per module (HTW 2026) and the
# Jupiter C Plus with one extension, 4.27 W from the cells for two units.
pack_class = (0.6 + 4.27 / 2) / 2

micro = [
    # id, brand, model, W, basis, sources, condition
    ("hms800", "Hoymiles", "Hoymiles HMS-800-2WB", 0.05, F, "HMS", "数据表：夜间 < 50 mW"),
    ("hms1600", "Hoymiles", "Hoymiles HMS-1600-4WB", 0.05, "brand_mean", "HMS", "同系列数据表值"),
    ("hms2000", "Hoymiles", "Hoymiles HMS-2000-4WB", 0.05, "brand_mean", "HMS", "同系列数据表值"),
    ("ez1m", "APsystems", "APsystems EZ1-M", 0.02, F, "EZ1", "数据表：夜间 20 mW"),
    ("sunm80g4", "Deye", "Deye SUN-M80G4-EU-Q0", 0.05, F, "SBL", "厂家值约 50 mW，经对比文章转述"),
    ("neo800mx", "Growatt", "Growatt NEO 800M-X", None, "", "", ""),
    ("evt800b", "Envertech", "Envertech EVT800-B", None, "", "", ""),
    ("bdm600x", "NEP", "NEP BDM-600X", None, "", "", ""),
]
hybrid = [
    ("sun2000map0", "Huawei", "Huawei SUN2000-5..12K-MAP0", 5.5, F, "HWD|HWN", "数据表：夜间 < 5.5 W；启用 PID 修复时 < 10 W"),
    ("sun2000mb0", "Huawei", "Huawei SUN2000-15K-MB0", 5.5, F, "HWN", "厂家夜间功耗说明：< 5.5 W"),
    ("hit10lg3", "Hoymiles", "Hoymiles HIT-10L-G3", None, "", "HIT", "数据表与手册未列待机"),
    ("hit12lg3", "Hoymiles", "Hoymiles HIT-12L-G3", None, "", "HIT", "数据表与手册未列待机"),
    ("hit15lg3", "Hoymiles", "Hoymiles HIT-15L-G3", None, "", "HIT", "数据表与手册未列待机"),
    ("hit20lg3", "Hoymiles", "Hoymiles HIT-20L-G3", None, "", "HIT", "数据表与手册未列待机"),
]

rows = list(csv.DictReader(open(here / "storage-standby.csv", encoding="utf-8-sig")))
out = []
for r in rows:
    e = dict(id=r["id"], dataset=r["dataset"], brand=r["brand"], model=r["model"], group=r["group"],
             nominal_wh=r["nominal_wh"], awake_w=None, grid_share=None, rest_w=None, basis="", n=0,
             ids="", sources="", conditions="")
    if r["id"] in direct:
        a, g, s, b, src, note = direct[r["id"]]
        e.update(awake_w=a, grid_share=g, rest_w=s, basis=b, n=1, ids=r["id"], sources=src, conditions=note)
    elif r["group"] in ("rack", "c_i") and r["brand"].lower().startswith("huawei"):
        e.update(awake_w=huawei_awake, grid_share=5.5 / huawei_awake, rest_w=huawei_rest, basis=U, n=1,
                 ids=r["id"], sources="HWD|HWN|PF1|AK1",
                 conditions=huawei_note + ("；工商业柜另有温控辅助用电，此值偏低" if r["group"] == "c_i" else ""))
    out.append(e)

by = {e["id"]: e for e in out}
group_of = {"plug_in": "plug_in", "dc": "dc", "rack": "rack", "c_i": "rack", "unassigned": "rack",
            "expansion": "expansion", "micro": "micro", "hybrid": "hybrid"}


def mean(v):
    return sum(v) / len(v)


def samples(group, brand=None, known=(M, F, U)):
    return [e for e in out if e["awake_w"] is not None and e["basis"] in known and
            group_of[e["group"]] == group and e["id"] != "hyper2000" and
            (brand is None or e["brand"] == brand)]


plug_measured = samples("plug_in", known=(M,))
plug_class = mean([e["awake_w"] for e in plug_measured])
plug_share = mean([e["grid_share"] for e in plug_measured])
dc_known = samples("dc")
for e in out:
    if e["awake_w"] is not None:
        continue
    g = group_of[e["group"]]
    if g == "expansion":
        e.update(awake_w=pack_class, grid_share=0.0, basis="class_mean", n=2, ids="RCT Battery|jupitercplus",
                 sources="HTW26|T45", conditions="每个扩展包的电池管理耗电，不重复计主机；RCT 每模块 0.6 W，Jupiter C Plus 带扩展包两台合计 4.27 W")
        continue
    if g == "rack":
        e.update(awake_w=rack_class, grid_share=1.0, basis="class_mean", n=len(htw),
                 ids="|".join(n for n, _ in htw), sources="HTW26",
                 conditions="放空状态整套系统（逆变器加电池管理）待机，HTW 2026 文中点名的五个读数的均值，区间 4–64 W")
        continue
    same = samples(g, e["brand"])
    if same:
        e.update(awake_w=mean([s["awake_w"] for s in same]), grid_share=mean([s["grid_share"] for s in same]),
                 basis="brand_mean", n=len(same), ids="|".join(s["id"] for s in same),
                 conditions="同品牌同组已知型号的均值")
        continue
    other = samples("plug_in", e["brand"]) if g == "dc" else []
    if other:
        e.update(awake_w=mean([s["awake_w"] for s in other]), grid_share=0.0, basis="brand_mean", n=len(other),
                 ids="|".join(s["id"] for s in other),
                 conditions="同品牌插电式型号的均值，直流耦合机没有自己的读数，全部记在电池侧")
        continue
    pool = dc_known if g == "dc" and dc_known else plug_measured
    e.update(awake_w=mean([s["awake_w"] for s in pool]),
             grid_share=0.0 if g == "dc" else plug_share, basis="class_mean", n=len(pool),
             ids="|".join(s["id"] for s in pool), conditions="同组全部已测型号的均值")

micro.append(("streammicro", "EcoFlow", "EcoFlow STREAM 800", 0.06, F, "EF-800", "EF-PS-800 手册第 4 页给出夜间损耗 < 60 mW，表内取上界"))
micro_known = [m[3] for m in micro if m[3] is not None]
# Extrapolations from one M80 should not count as two more observations.
for rating in (60, 100):
    micro.append((f"sunm{rating}g4", "Deye", f"Deye SUN-M{rating}G4-EU-Q0", 0.05, "brand_mean", "SBL",
                  "同系列 M80 的夜间功耗估算。未找到本功率档的独立夜测。"))
for i, brand, model, w, basis, src, note in micro:
    known = w is not None
    out.append(dict(id=i, dataset="inverter", brand=brand, model=model, group="micro", nominal_wh=0,
                    awake_w=w if known else mean(micro_known), grid_share=1.0, rest_w=None,
                    basis=basis if known else "class_mean", n=1 if known else len(micro_known),
                    ids=("sunm80g4" if i in ("sunm60g4", "sunm100g4") else i) if known else "hms800|hms1600|hms2000|ez1m|sunm80g4|streammicro",
                    sources=src if known else "HMS|EZ1|SBL", conditions=note if known else "微型逆变器数据表夜间功耗的均值"))
for i, brand, model, w, basis, src, note in hybrid:
    known = w is not None
    out.append(dict(id=i, dataset="inverter", brand=brand, model=model, group="hybrid", nominal_wh=0,
                    awake_w=w if known else 5.5, grid_share=1.0, rest_w=None,
                    basis=basis if known else "class_mean", n=1 if known else 2,
                    ids=i if known else "sun2000map0|sun2000mb0", sources=src if known else "HWD|HWN|HIT",
                    conditions=note if known else "不带电池时的夜间功耗，取已知混合逆变器数据表值；" + note))

# Module optimiser. The TS4-A-O data sheets list no own consumption. ZHAW
# measured another make at 95 % near 18 W and 99.5 % at 98 W, a fixed loss of
# roughly 0.1 to 0.8 W. Fed by its module while that delivers, nothing at night.
out.append(dict(id="ts4ao", dataset="optimizer", brand="Tigo", model="Tigo TS4-A-O", group="optimizer", nominal_wh=0,
                awake_w=0.5, grid_share=0.0, rest_w=0.0, basis="class_mean", n=1, ids="ZHAW 2022",
                sources="TS4|ZHAW", conditions="数据表没有自耗一栏；取 ZHAW 对另一家优化器实测折合的固定损耗 0.1–0.8 W 的中间值，只在组件有输出时扣"))

fields = ["id", "dataset", "brand", "model", "group", "nominal_wh", "awake_w", "awake_grid_w", "awake_battery_w",
          "rest_w", "basis", "n", "ids", "sources", "conditions"]
with open(here / "standby-filled.csv", "w", encoding="utf-8-sig", newline="") as f:
    w = csv.DictWriter(f, fieldnames=fields)
    w.writeheader()
    for e in out:
        a, g = e["awake_w"], e["grid_share"]
        rest = e["rest_w"] if e["rest_w"] is not None else a
        w.writerow(dict(id=e["id"], dataset=e["dataset"], brand=e["brand"], model=e["model"], group=e["group"],
                        nominal_wh=e["nominal_wh"], awake_w=f"{a:.2f}", awake_grid_w=f"{a * g:.2f}",
                        awake_battery_w=f"{a * (1 - g):.2f}", rest_w=f"{rest:.2f}", basis=e["basis"], n=e["n"],
                        ids=e["ids"], sources=e["sources"], conditions=e["conditions"]))

code = {M: 0, U: 0, F: 1, "brand_mean": 2, "class_mean": 3}
lines = ["// Generated by research/spec/generate-standby-filled.py. ID, awake W, share from the grid,",
         "// rest W at the floor, basis (0 reading, 1 data sheet, 2 brand mean, 3 group mean)."]
for e in out:
    a, g = e["awake_w"], e["grid_share"]
    rest = e["rest_w"] if e["rest_w"] is not None else a
    lines.append(f'    {{"{e["id"]}",{a:.2f},{g:.3f},{rest:.2f},{code[e["basis"]]}}},')
(root / "UE5/Source/Solarwerk/SolarStandbyData.inl").write_bytes(("\r\n".join(lines) + "\r\n").encode("utf-8"))

from collections import Counter
print(len(out), Counter(e["basis"] for e in out))
print("plug class %.2f share %.2f, rack class %.2f, pack %.2f" % (plug_class, plug_share, rack_class, pack_class))
for b in ("Anker SOLIX", "EcoFlow", "Zendure", "Hoymiles", "Marstek"):
    s = samples("plug_in", b)
    if s:
        print(b, len(s), "%.2f" % mean([x["awake_w"] for x in s]))
