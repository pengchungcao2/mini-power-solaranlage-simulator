# 储能、逆变器与微逆的自耗电（待机功率）

2026-12-31 更新，覆盖 120 行储能、12 台微逆、6 台独立混合逆变器和 1 台优化器。原始 [storage-standby.csv](storage-standby.csv) 仍作为设备索引和早期读数，最新运行数据见 [standby-filled.csv](standby-filled.csv)。

- 在项目根目录依次运行 python research/spec/generate-standby-filled.py 和 python UE5/Tools/BuildStorageFacts.py，生成待机表和参数页。两处共用同一组网侧和电芯侧读数。
- awake_w 是唤醒但没有充放电时的自耗。awake_grid_w 和 awake_battery_w 分别表示网侧与电芯侧。仅有整机或插座测量时，将已知耗电统一归入可读侧，另一侧为零只表示没有单列数据。rest_w 是达到放电下限后的自耗，未测时沿用唤醒值。
- measured、user_report 和 manufacturer 分别表示测评、用户读数和厂商资料。brand_mean、class_mean 表示同品牌或同类代理值，ids 与 n 列出样本。各通道分别取瓦数均值，同一设备的不同套装不重复投票。设备上限按上界估算。

## 覆盖情况

| 依据 | 行数 |
|---|---:|
| 测评或计量读数 | 26 |
| 论坛用户读数 | 1 |
| 厂家数据表或手册 | 13 |
| 同品牌估算 | 36 |
| 同类估算 | 63 |
| 合计 | 139 |

40 行有设备读数或厂商资料，99 行全部或部分采用代理值。读数有时只覆盖一个通道或一种运行状态。

- **插电式储能 48 台**。同品牌无可比数据时采用同类实测样本。当前分组均值为 Anker 9.56 W、EcoFlow 5.99 W、Zendure 4.01 W、Marstek 5.17 W。其中 Zendure Hyper 的两种套装只用一次主机读数。Hoymiles 的独立通道估算见下方备注。
- **直流耦合旧机 8 台**：只有 Zendure PVHub 有一条用户读数（约 10 W），同品牌其余几台沿用；Anker E1600 和 Marstek B2500 没查到任何数，按各自品牌插电式机型的均值，全部记在电芯一侧。
- **扩展电池包 24 个**。仅计电池管理的增量。HTW 2026 第 26 页给出 RCT 每模块 0.6 W，作为同类估算，样本数 1。Jupiter C Plus 4.27 W 包含主机，无法拆出附加包的独立耗电，已从样本中剔除。MST-E2.5ST-D 与 VENUS D 配套时只对额外模块累计。第二个 MS-A2 按双机实测处理。
- **机架式和高压电池 35 行、工商业 4 行、未指定电池 1 行**：这些要和混合逆变器配成一套才工作，所以给的是整套系统放空时的待机。Huawei LUNA2000 用厂家的逆变器夜间功耗（< 5.5 W）加论坛读数：电池没进待机时约 50 W，到最低 SOC 后 10–20 W 取 15 W。该论坛涉及 S0，不能据此认定 S1 的耗电。这一整组按估算处理。其余品牌都没有公开数，取 HTW Berlin 2026 年储能检测文中点了名的五个读数的均值 17.8 W（SAX Power 4 W，Fox ESS 4 W，KOSTAL 5 W，SMA 12 W，一台匿名机 64 W）。HTW 的区间是 4–64 W，所以这一组的不确定性最大。工商业柜另有温控辅助用电，表里的数偏低。
- **微逆 12 台**。Hoymiles HMS 数据表给出小于 50 mW，APsystems EZ1-M 为 20 mW，Deye SUN-M80G4 约 50 mW，M60 和 M100 沿用同系列估值。EcoFlow STREAM 800 的 [EF-800 安全资料第 4 页](https://vendomnia.com/media/pdf/b5/af/18/EcoFlow-STREAM-Microinverter-Safety-Instructions_en-de-fr_V1-2.pdf#page=4)给出小于 60 mW，表内按上界记。Growatt 0.03 W、Envertech 系列上界 0.10 W、NEP 0.11 W。
- **混合逆变器 6 台**（不带电池时）：Huawei MAP0 和 MB0 厂家值 < 5.5 W；Hoymiles HIT 的数据表和手册都没列，沿用 5.5 W。

## 这次查到的新读数

| 代号 | 日期 | 来源 | 读数 |
|---|---|---|---|
| HMS-2WB | 2026-12-31 核对 | [HMS 800-2WB](https://miniminipower.com/cdn/shop/files/Hoymiles_HMS-800_1000-2WB_Datenblatt_-_Deutsch.pdf?v=5019668574496525564#page=2) | 夜间小于 50 mW |
| HMS-4WB | 2026-12-31 核对 | [HMS 1600/2000-4WB](https://miniminipower.com/cdn/shop/files/Hoymiles_HMS-1600-2000-4WB_Datenblatt_-_Deustch.pdf?v=4817377825317401037#page=2) | 夜间小于 50 mW |
| NEO-800 | 2026-12-31 核对 | [Growatt NEO 800M-X 手册](https://de.growatt.com/upload/file/NEO_800M-X_Benutzeranleitung_DE_202308.pdf#page=14) | 夜间 30 mW |
| NEP-600X | 2026-12-31 核对 | [NEP BDM-600X](https://miniminipower.com/cdn/shop/files/nep-bdm-600x-eu-datenblatt-de.pdf?v=7084566396685324673#page=2) | 夜间 110 mW |
| EVT800 | 2026-12-31 核对 | [Envertech EVT800-B](https://www.envertec.com/attached/file/datasheet/en/EVT800/EVT800-B-EN.pdf#page=2) | 文件名含 B，正文为 EVT800。按系列上限 100 mW 估计 |
| CB-AC5000 | 2026-12-31 核对 | [COMPUTER BILD](https://www.computerbild.de/artikel/Tests-Energie-EcoFlow-STREAM-AC-5000-im-Test-Praezise-geregelt-stark-bei-Notstrom-9b4aafb-41185699.html) 和 [Energienerds](https://energienerds.nl/index.php/2026/07/27/ecoflow-stream-ac-5000-review) | 关闭 EPS/UPS 时网侧 5.5 W 与 6 W，取 5.75 W。开启状态另算 |
| EN-MAX | 2026-12-31 核对 | [Energienerds · Solarbank Max](https://energienerds.de/anker-solix-max-test/) | 网侧 16 W。7 和 14 kWh 测试未拆分，附加包仍按估算 |
| EN-ONE | 2026-12-31 核对 | [Energienerds · Solakon ONE](https://energienerds.de/solakon-one-hybrid-speicher-im-praxistest/) | 4.22 kWh 套装电芯 9.9 W，单机按扣除一份 BMS 后 9.3 W 估计 |
| KWH-Z2 | 2026-12-31 核对 | [kWhRechner · SolarFlow 800 Pro 2](https://kwhrechner.de/zendure-solarflow-800-pro/) | 14 段静息电池 4–4.5 W，取 4.25 W。另计同品牌网侧估算 0.56 W |
| SZ-VA | 2026-12-31 核对 | [SMARTzone · Venus A](https://www.smartzone.de/marstek-venus-a-im-test-das-budget-modell-mit-grossartiger-leistung/) | 网侧 0.1 W，按 SOC 变化推算电芯侧约 2 W |
| MS-A2 | 2026-12-31 核对 | [单机](https://www.smartzone.de/hoymiles-ms-a2-speicher-test/) 和 [双机](https://www.smartzone.de/update-2-0-hoymiles-ms-a2-dual-system-mit-neuer-firmware-im-test/) | 网侧单机 3.5 W，双机 6.5 W，电芯侧按同品牌另两款均值每台 0.195 W。HB-4020-AC 网侧取三款实测均值 5 W |
| T0 | 2026-12-31 核对 | [EnergieMagazin · Solarbank 3 Pro](https://www.energiemagazin.com/anker-solix-solarbank-3-pro-e2700-balkonkraftwerk-speicher-test/) | 放到保留值后休眠，插头 0 W。额外电池包仍按同类估算 |
| HTW26 | 2026-03 | [HTW Berlin · Stromspeicher-Inspektion 2026](<https://solar.htw-berlin.de/wp-content/uploads/HTW-aquu-Stromspeicher-Inspektion-2026.pdf>) | 放空状态待机 4–64 W；SAX Power 与 Fox ESS 约 4 W；KOSTAL 29 W，4 分钟后 5 W；SMA 22 W，5 分钟后 12 W；匿名机 64 W；电池管理最高 37 W，RCT 5.5 W 加每模块 0.6 W；独栋住宅一年有 1250–3500 小时处于放空状态。100 W 输出时的效率 66%–86%，较差的一台 800 W 时 90%、100 W 时只有 54% |
| SZM | 2026-09-22 | [SMARTzone · Anker SOLIX Solarbank Max AC](<https://www.smartzone.de/anker-solix-solarbank-max-ac-im-test/>) | 自耗 7 W，没有拆成电网和电池两路 |
| HMS | 2023-08 | [Hoymiles HMS-600…1000-2T 数据表](<https://www.solarversand.de/media/pdf/08/54/0e/Daten-HMS-800-2T.pdf>) | 夜间 < 50 mW |
| HMS-1T | V202402 | [Hoymiles HMS-400-1T 欧洲版数据表，第 2 页](<https://www.hoymiles.com/uploadfile/1/202506/58fe515e9a.pdf#page=2>) | 夜间 < 50 mW，取 0.05 W 上界。该值只代表额定上界。 |
| EZ1 | 2023-05-31 | [APsystems EZ1-M 数据表 Rev1.0](<https://cdn.shopify.com/s/files/1/0678/1432/6592/files/4306622202_APsystems-Microinverter-EZ1-M-EZ1-H-For-EMEA-Datasheet_-Rev1.0_2023-05-31-DE.pdf?v=1688998194>) | 夜间 20 mW |
| SBL | 未标 | [solaranlage.blog · 微逆对比](<https://solaranlage.blog/balkonkraftwerke-mini-pv/wechselrichter-vergleich-hoymiles-deye-envertech-der-grosse-herstellerueberblick-fuer-balkonkraftwerke/>) | Deye SUN-M80G4 约 50 mW，EcoFlow STREAM 800 W < 60 mW（转述厂家值） |
| HWD | 2024-06 | [Huawei SUN2000-5…12K-MAP0 数据表 02-202406](<https://solar.huawei.com/admin/asset/v1/pro/view/d44e17e9bfcf4481b361798f8039ab4d.pdf>) | 夜间 < 5.5 W |
| HWN | 未标 | [Huawei 夜间功耗说明（经销商镜像）](<https://files.keno-energy.com/dokumentacja/files/SYSTEMY%20FOTOWOLTAICZNE/FALOWNIKI/HUAWEI/SUN2000-8KTL-M1-HC/Nighttime%20Power%20Consumption%20EN.pdf>) | M1、M5、MB0、MAP0 各系列 < 5.5 W，启用 PID 修复时 < 10 W |
| HIT | 2025-06 | [Hoymiles HIT-5…20L-G3 手册](<https://corab.de/media/downloadable_files/4700/Hoymiles_HIT-(5-20)L-G3_User%20Manual_EN.pdf>) | 没有待机一项；电池放电到交流最高 95.7% |
| AK1 | 2024-10-05 至 11-25 | [Akkudoktor 论坛 · Huawei Luna2000 S1 7 kWh](<https://akkudoktor.net/t/huawei-luna2000-s1-7kwh/18251>) | 开着交流充电时电池约 100 W；不开时据称 10–20 W；到最低 SOC 才进待机 |
| PF1 | 未读到正文 | [Photovoltaikforum · Luna2000 schaltet nicht in den Standby](<https://www.photovoltaikforum.com/thread/215856-luna2000-schaltet-nicht-in-den-standby-sondern-verbraucht-ca-50-watt/>) | 只有标题可见：不进待机时约 50 W |
| ZF1 | 2025-03-13 | [Zendure 论坛 · Hyper 2000 mit hohen Eigenverbrauch](<https://flarum-eu.zendure.tech/d/15197>) | 用户读数：每台 Hyper 约 10 W 自耗，连同转换损耗 30–40 W；此前的 SF1200 约 10 W |
| ZF2 | 2024-12-04 至 2025-12-15 | [Zendure 论坛 · Hyper 2000 Selbstentladung](<https://flarum-eu.zendure.tech/d/13158>) | 用户读数：关机状态下约 20 W，10 小时掉 1%–10% 不等；智能插头 15 W |
| BB | 2026-09-08 | [Best Batteries · Zendure AB2000L](<https://de.best-batteries.com/tests/zendure-ab2000l/>) | 静置 24 小时掉约 5%，主要是主机电子部分 |

查过但没有数的：Marstek B2500 的 Akkudoktor 资料帖和 homeandsmart 测评、ComputerBase 的 Anker E1600 测评、elefacts 的 Solarbank 2 Pro 长测（只说自耗“偏高、全部取自电池”）、Macwelt 的 Solarbank Max 测评、Pylontech US5000 手册、Huawei 瑞士版电池说明、solaranlage.blog 的 Hub 2000 测评。打不开的：COMPUTER BILD 的几篇（站点拒绝）、Photovoltaikforum 的帖子正文、EnergieMagazin 的 Hyper 2000 测评、Pylontech 数据表。旧表里已有的 T 开头来源见 [第 7 项](storage-parameters.md)。

## 怎么进计算

实测的充放电效率是在 200 W 以上、一充一放的过程中量的，里面已经含了当时电子部分的耗电。它没有包含两件事，现在分别补上：

1. **不充也不放的时间。** 机器开着就要吃电。电还有的时候按 `awake_w`，放到下限以后按 `rest_w`，都记在交流侧，算作家里多出来的一个负载，电表照常计量。靠电芯给电子部分供电的机器，这部分电事后也得补回去，所以按同样的量记在买电一侧，存量曲线不受影响，结果也不随步长变化。一个时段中途充满或放空的，只对剩下的那一段计。
2. **200 W 以下的小负载。** 把 200 W 处实测的放电效率拆成“随功率变的损耗”和“固定自耗”两部分，往下外推：输出越小，固定的那几瓦占比越大。200 W 及以上保持实测值不变。

三处都接了：规划用的全年计算（`energy::dispatchRows`）、运营模式和测试台的三路对比（都走 `Life`）、电网充电回放（`gridcharge::step`）。省下的钱按净值算：储能自己买的电从收益里扣掉。存档格式没有变，新加的量都不写进存档。

界面取数（Technik 参数表由另一路接）：

| 要显示的量 | 取法 |
|---|---|
| 某个设备的待机功率和依据 | `solar::standby::find(id)` → `awakeW`、`gridW()`、`batteryW()`、`restW`、`source()`（Reading、DataSheet、BrandMean、GroupMean） |
| 已装设备号或扩展包号对应哪一行 | `standby::forUnit(unit)`、`standby::forPack(pack)` |
| 当前这套系统合计 | `b.spec().storage.awakeW`、`.awakeGridW`、`.restW`（主机加扩展包） |
| 小负载放电效率 | `storagecycle::outputLeg(profile, 瓦数)`，例如 50、100、200、800 |
| 运营模式里已经耗掉多少 | `Life::ownDrawWh`（自开始以来，不存档） |
| 对比开关（只给测试和表格用） | `storagecycle::setOwnDrawEnabled(false)` |

## 一年下来差多少

慕尼黑，默认家庭 3200 kWh，平屋顶四块组件，自用优先，电价 0.3797 €/kWh。UE5/Tests/StandbyYear.cpp 从 2027 年元旦起按相同设置跑一年，初始电量为标称容量的 10%，每套分别打开和关闭自耗模型。差额同时反映了空转耗电和低功率损耗。以下为模拟值，未用于反推实测参数。

| 系统 | 唤醒 W | 放空 W | 全年放电 kWh | 全年空转耗电 kWh | 占放电量 | 多买的电 kWh | 折合 € |
|---|---:|---:|---:|---:|---:|---:|---:|
| Anker SOLIX Solarbank 3 E2700 Pro | 8.60 | 0.00 | 440.3 | 3.2 | 0.7% | 0.92 | 0.35 |
| Anker SOLIX Solarbank 3 E2700 Pro + BP2700 | 9.20 | 0.60 | 543.2 | 3.2 | 0.6% | 4.49 | 1.70 |
| Zendure SolarFlow 800 Pro 2 | 4.81 | 4.81 | 392.3 | 28.9 | 7.4% | 26.08 | 9.90 |
| Anker SOLIX Solarbank 4 E5000 Pro | 7.40 | 7.40 | 550.9 | 32.7 | 5.9% | 34.42 | 13.07 |
| Hoymiles HiBattery 4020 X | 7.50 | 7.50 | 585.6 | 32.3 | 5.5% | 33.57 | 12.75 |
| Hoymiles HiBattery 4020 AC | 5.20 | 5.20 | 454.2 | 26.2 | 5.8% | 27.04 | 10.27 |
| EcoFlow STREAM Ultra | 5.80 | 5.80 | 337.2 | 34.6 | 10.3% | 32.23 | 12.24 |
| EcoFlow STREAM 5000 | 7.40 | 6.95 | 504.1 | 32.6 | 6.5% | 33.96 | 12.90 |
| SunEnergyXT 500 | 8.00 | 8.00 | 592.5 | 33.7 | 5.7% | 35.24 | 13.38 |
| Zendure SolarFlow 2400 Pro | 3.64 | 3.64 | 444.0 | 20.6 | 4.6% | 19.28 | 7.32 |
| SunEnergyXT 500 PRO | 8.00 | 8.00 | 592.5 | 33.7 | 5.7% | 35.24 | 13.38 |
| Anker SOLIX Solarbank MAX | 16.00 | 16.00 | 647.4 | 77.6 | 12.0% | 77.31 | 29.35 |
| EcoFlow STREAM AC 5000 | 5.75 | 5.75 | 385.3 | 30.8 | 8.0% | 31.31 | 11.89 |
| Zendure SolarFlow 2400 AC + AB3000X | 3.60 | 3.60 | 443.3 | 19.2 | 4.3% | 19.23 | 7.30 |
| Zendure SolarFlow 2400 AC+ | 3.40 | 3.40 | 418.3 | 18.7 | 4.5% | 18.41 | 6.99 |
| Anker SOLIX Solarbank Max AC | 7.00 | 7.00 | 438.6 | 35.8 | 8.2% | 36.89 | 14.01 |
| Hoymiles HIT-10L-G3 + 10 kWh | 17.80 | 17.80 | 741.2 | 78.0 | 10.5% | 95.84 | 36.39 |
| Huawei SUN2000-15K-MB0 + LUNA2000-14-S1 | 55.50 | 20.50 | 712.5 | 92.9 | 13.0% | 150.24 | 57.05 |
| Huawei SUN2000-MAP0 + LUNA2000-7-S1 | 55.50 | 20.50 | 749.4 | 91.6 | 12.2% | 88.57 | 33.63 |
| Huawei SUN2000-MAP0 + LUNA2000-14-S1 | 55.50 | 20.50 | 709.5 | 93.2 | 13.1% | 146.12 | 55.48 |
| Huawei SUN2000-MAP0 + LUNA2000-21-S1 | 55.50 | 20.50 | 712.3 | 92.3 | 13.0% | 148.71 | 56.47 |

同一家庭中，Solarbank 3 Pro 到达保留下限后按插座读数 0 W 计算。未测到的内部休眠耗电可能使 0.35 € 的全年差额偏低。Solarbank MAX 在离网输出关闭时实测插座 16 W，这组模拟多购电 77.31 kWh，约 29.35 €。HIT 和 LUNA 组合的待机包含代理值，不能据此比较实机优劣。

小负载时每从电芯取 1 Wh 能送出的交流电比例。

| 系统 | 50 W | 100 W | 200 W | 800 W |
|---|---:|---:|---:|---:|
| Anker SOLIX Solarbank 3 E2700 Pro | 71.9% | 76.6% | 81.9% | 91.4% |
| Anker SOLIX Solarbank 3 E2700 Pro + BP2700 | 71.5% | 76.5% | 81.9% | 91.4% |
| Zendure SolarFlow 800 Pro 2 | 89.7% | 93.8% | 95.9% | 95.9% |
| Anker SOLIX Solarbank 4 E5000 Pro | 77.7% | 82.4% | 85.0% | 93.1% |
| Hoymiles HiBattery 4020 X | 85.7% | 91.6% | 94.8% | 94.8% |
| Hoymiles HiBattery 4020 AC | 69.0% | 71.6% | 73.0% | 91.5% |
| EcoFlow STREAM Ultra | 77.0% | 80.6% | 82.5% | 90.9% |
| EcoFlow STREAM 5000 | 70.5% | 74.4% | 76.5% | 89.4% |
| SunEnergyXT 500 | 84.9% | 91.1% | 94.5% | 94.5% |
| Zendure SolarFlow 2400 Pro | 87.5% | 90.4% | 91.9% | 94.0% |
| SunEnergyXT 500 PRO | 84.9% | 91.1% | 94.5% | 94.5% |
| Anker SOLIX Solarbank MAX | 95.7% | 95.7% | 95.7% | 95.7% |
| EcoFlow STREAM AC 5000 | 69.5% | 72.4% | 73.9% | 88.4% |
| Zendure SolarFlow 2400 AC + AB3000X | 74.6% | 76.6% | 77.7% | 91.7% |
| Zendure SolarFlow 2400 AC+ | 85.4% | 88.0% | 89.3% | 93.0% |
| Anker SOLIX Solarbank Max AC | 71.3% | 75.0% | 77.0% | 91.5% |
| Hoymiles HIT-10L-G3 + 10 kWh | 95.0% | 95.0% | 95.0% | 95.0% |
| Huawei SUN2000-15K-MB0 + LUNA2000-14-S1 | 95.0% | 95.0% | 95.0% | 95.0% |
| Huawei SUN2000-MAP0 + LUNA2000-7-S1 | 95.0% | 95.0% | 95.0% | 95.0% |
| Huawei SUN2000-MAP0 + LUNA2000-14-S1 | 95.0% | 95.0% | 95.0% | 95.0% |
| Huawei SUN2000-MAP0 + LUNA2000-21-S1 | 95.0% | 95.0% | 95.0% | 95.0% |

交流耦合机型的一些低负载读数来自 200–400 W 充放电试验，更低功率下的效率为曲线外推。缺少各台高压混合逆变器的实测低负载曲线时仍使用固定的单程效率。
## 剩余不确定性

- 混合逆变器配套系统有整套自耗数据时不能再次叠加独立逆变器的夜耗。
- 安装当天的预览（`Game::advance` 里的六月日曲线）没有加。
- 机架式电池的小负载效率、工商业柜的辅助用电、冬季加热以外的温控耗电都没有数据。
- Anker E1600、Marstek B2500、Jupiter、Venus C/E 2.0、SunEnergyXT 500 和 HiBattery 4020 AC 等仍使用代理值。对只有网侧读数的设备，电芯侧可能低估。

## 1.014 复核

- [SZ-800](https://www.smartzone.de/zendure-solarflow-800-im-test-ein-hyper-light-ganz-gross/) 同款主机配 AB2000S，插座约 0.1 W。游戏为 AB2000X，电池侧仍采用 Zendure 同组估算。
- [T51](https://energienerds.nl/index.php/2026/05/08/zendure-solarflow-mix-review) 第 15 节的 7 W 对应 Mix Pro。Mix AC+ 样机在该工况的插座读数不能代表电芯损耗，整机休眠回退到 4.01 W 同组代理值。
- LUNA2000-107-1S11、161-2S11、215-2S10 在 LTMS 未启动时的 150 W 辅助上限不代表长期平均值。
