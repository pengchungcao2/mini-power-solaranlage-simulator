# 储能、逆变器与微逆的自耗电（待机功率）

德国市场资料于 2026-12-29 核对，2026-12-30 补入 3 款微逆。原始 [storage-standby.csv](storage-standby.csv) 仅含 48 台插电式储能的读数或参考值，另有 72 行空缺。下表覆盖储能、逆变器、微逆和优化器，共 138 行。

- 数据： [standby-filled.csv](standby-filled.csv)，由 [generate-standby-filled.py](generate-standby-filled.py) 从旧表和本次查到的读数生成，同时写出游戏用的 `UE5/Source/Solarwerk/SolarStandbyData.inl`。改数只改脚本里的表，再跑一次脚本。
- 每行两个功率：`awake_w` 是开机但既不充也不放时整机的自耗（`awake_grid_w` 取自电网，`awake_battery_w` 取自电芯）；`rest_w` 是电放到下限以后的自耗，能休眠的机器取休眠值，没有休眠读数的沿用 `awake_w`。
- `basis` 包括五种依据，`measured` 为测评或带仪表的实测，`user_report` 为论坛用户读数，`manufacturer` 为厂家数据表或手册，`brand_mean` 为同品牌同类已知型号的均值，`class_mean` 为同类全部已知型号的均值。`ids` 列出均值用了哪些型号，`n` 是个数。

## 覆盖情况

| 依据 | 行数 |
|---|---:|
| 测评实测 | 25 |
| 论坛用户读数 | 11 |
| 厂家数据表或手册 | 7 |
| 同品牌均值 | 28 |
| 同类均值 | 67 |
| 合计 | 138 |

43 台有本机读数或厂家值，95 台按均值估算。

- **插电式储能 48 台**：24 台实测，1 台厂家值（CONOW CBE2000 Pro，手册 11.5 W），其余按品牌均值——Anker 7.95 W（4 台），EcoFlow 6.05 W（4 台），Zendure 4.38 W（8 台），Hoymiles 5.95 W（2 台），Marstek 6.19 W（3 台）——再没有的按同类 24 台的均值 6.09 W。
- **直流耦合旧机 8 台**：只有 Zendure PVHub 有一条用户读数（约 10 W），同品牌其余几台沿用；Anker E1600 和 Marstek B2500 没查到任何数，按各自品牌插电式机型的均值，全部记在电芯一侧。
- **扩展电池包 24 个**：每包 1.37 W，是 RCT 每模块 0.6 W（HTW 2026）和 Marstek Jupiter C Plus 带一个扩展包时两台合计 4.27 W 这两条的均值。只算电池管理，不重复算主机。
- **机架式和高压电池 39 行、工商业 4 行**：这些要和混合逆变器配成一套才工作，所以给的是整套系统放空时的待机。Huawei LUNA2000 用厂家的逆变器夜间功耗（< 5.5 W）加论坛读数：电池没进待机时约 50 W，到最低 SOC 后 10–20 W 取 15 W。其余品牌都没有公开数，取 HTW Berlin 2026 年储能检测文中点了名的五个读数的均值 17.8 W（SAX Power 4 W，Fox ESS 4 W，KOSTAL 5 W，SMA 12 W，一台匿名机 64 W）。HTW 的区间是 4–64 W，所以这一组的不确定性最大。工商业柜另有温控辅助用电，表里的数偏低。
- **微逆 11 台**。Hoymiles HMS 数据表给出小于 50 mW，APsystems EZ1-M 为 20 mW，Deye SUN-M80G4 约 50 mW，M60 和 M100 沿用同系列估值。EcoFlow STREAM 800 的 [EF-800 安全资料第 4 页](https://vendomnia.com/media/pdf/b5/af/18/EcoFlow-STREAM-Microinverter-Safety-Instructions_en-de-fr_V1-2.pdf#page=4)给出小于 60 mW，表内按上界记。Growatt、Envertech、NEP 三台取均值 0.05 W。
- **混合逆变器 6 台**（不带电池时）：Huawei MAP0 和 MB0 厂家值 < 5.5 W；Hoymiles HIT 的数据表和手册都没列，沿用 5.5 W。

## 这次查到的新读数

| 代号 | 日期 | 来源 | 读数 |
|---|---|---|---|
| HTW26 | 2026-03 | [HTW Berlin · Stromspeicher-Inspektion 2026](<https://solar.htw-berlin.de/wp-content/uploads/HTW-aquu-Stromspeicher-Inspektion-2026.pdf>) | 放空状态待机 4–64 W；SAX Power 与 Fox ESS 约 4 W；KOSTAL 29 W，4 分钟后 5 W；SMA 22 W，5 分钟后 12 W；匿名机 64 W；电池管理最高 37 W，RCT 5.5 W 加每模块 0.6 W；独栋住宅一年有 1250–3500 小时处于放空状态。100 W 输出时的效率 66%–86%，较差的一台 800 W 时 90%、100 W 时只有 54% |
| SZM | 2026-09-22 | [SMARTzone · Anker SOLIX Solarbank Max AC](<https://www.smartzone.de/anker-solix-solarbank-max-ac-im-test/>) | 自耗 7 W，没有拆成电网和电池两路 |
| HMS | 2023-08 | [Hoymiles HMS-600…1000-2T 数据表](<https://www.solarversand.de/media/pdf/08/54/0e/Daten-HMS-800-2T.pdf>) | 夜间 < 50 mW |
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

慕尼黑，默认家庭 3200 kWh，平屋顶四块组件，自用优先，电价 0.3797 €/kWh。由 `UE5/Tests/StandbyYear.cpp` 算出，同一户人家分别开、关自耗电各跑一年。

| 系统 | 唤醒 W | 放空 W | 全年放电 kWh | 全年空转耗电 kWh | 占放电量 | 多买的电 kWh | 折合 € |
|---|---:|---:|---:|---:|---:|---:|---:|
| Anker SOLIX Solarbank 3 E2700 Pro | 8.6 | 1.4 | 455 | 10.4 | 2.3% | 8.4 | 3.18 |
| Anker SOLIX Solarbank 3 E2700 Pro + BP2700 | 10.0 | 2.8 | 555 | 12.7 | 2.3% | 15.1 | 5.74 |
| Zendure SolarFlow 800 Pro 2 | 4.4 | 4.4 | 390 | 26.4 | 6.8% | 23.9 | 9.06 |
| Anker SOLIX Solarbank 4 E5000 Pro | 7.4 | 7.4 | 565 | 32.2 | 5.7% | 34.0 | 12.92 |
| Hoymiles HiBattery 4020 X | 7.5 | 7.5 | 579 | 32.6 | 5.6% | 33.8 | 12.85 |
| Hoymiles HiBattery 4020 AC | 6.0 | 6.0 | 418 | 31.1 | 7.4% | 31.9 | 12.09 |
| EcoFlow STREAM Ultra | 5.8 | 5.8 | 348 | 34.6 | 9.9% | 32.1 | 12.20 |
| EcoFlow STREAM 5000 | 7.4 | 7.4 | 535 | 33.5 | 6.3% | 34.9 | 13.26 |
| SunEnergyXT 500 | 8.0 | 8.0 | 589 | 33.8 | 5.7% | 35.4 | 13.43 |
| Zendure SolarFlow 2400 Pro | 3.6 | 3.6 | 444 | 20.7 | 4.7% | 19.4 | 7.35 |
| SunEnergyXT 500 PRO | 8.0 | 8.0 | 589 | 33.8 | 5.7% | 35.4 | 13.43 |
| Anker SOLIX Solarbank MAX | 8.0 | 8.0 | 646 | 38.8 | 6.0% | 41.0 | 15.55 |
| EcoFlow STREAM AC 5000 | 6.0 | 6.0 | 334 | 33.0 | 9.9% | 33.4 | 12.66 |
| Zendure SolarFlow 2400 AC + AB3000X | 3.6 | 3.6 | 420 | 19.0 | 4.5% | 19.3 | 7.33 |
| Zendure SolarFlow 2400 AC+ | 3.4 | 3.4 | 394 | 18.7 | 4.7% | 18.5 | 7.01 |
| Anker SOLIX Solarbank Max AC | 7.0 | 7.0 | 410 | 36.9 | 9.0% | 37.7 | 14.31 |
| Hoymiles HIT-10L-G3 + 10 kWh | 17.8 | 17.8 | 653 | 85.9 | 13.2% | 85.7 | 32.54 |
| Huawei SUN2000-15K-MB0 + LUNA2000-14-S1 | 55.5 | 20.5 | 656 | 98.4 | 15.0% | 98.1 | 37.26 |
| Huawei SUN2000-MAP0 + LUNA2000-7-S1 | 55.5 | 20.5 | 745 | 92.1 | 12.4% | 89.1 | 33.83 |
| Huawei SUN2000-MAP0 + LUNA2000-14-S1 | 55.5 | 20.5 | 759 | 88.2 | 11.6% | 86.7 | 32.91 |
| Huawei SUN2000-MAP0 + LUNA2000-21-S1 | 55.5 | 20.5 | 765 | 86.7 | 11.3% | 85.8 | 32.59 |

- 插电式里影响最小的是 Anker Solarbank 3 Pro：放空以后会休眠，一年只多买约 8 kWh，3 欧元。最大的是 Anker Solarbank MAX（按品牌均值）约 41 kWh、16 欧元，其次是 Solarbank Max AC 和 SunEnergyXT 500。
- Zendure 几台待机只有 3–4 W，一年 7–9 欧元。
- 带混合逆变器的整套系统放空时间一样长，但待机功率高得多：一年 86–98 kWh，33–37 欧元，占全年放电量的 11%–15%。这一组用的是类均值和论坛读数，数字最不可靠。
- 这户人家组件少，冬天电池长时间是空的，放空状态一年有四千多小时，比 HTW 给独栋住宅的 1250–3500 小时长。组件多的屋顶上这笔耗电会小一些。

小负载时每从电芯取 1 Wh 能送出多少交流电：

| 系统 | 50 W | 100 W | 200 W | 800 W |
|---|---:|---:|---:|---:|
| Anker SOLIX Solarbank 3 E2700 Pro | 81.7% | 87.9% | 91.4% | 91.4% |
| Anker SOLIX Solarbank 3 E2700 Pro + BP2700 | 80.4% | 87.4% | 91.4% | 91.4% |
| Zendure SolarFlow 800 Pro 2 | 90.2% | 93.9% | 95.9% | 95.9% |
| Anker SOLIX Solarbank 4 E5000 Pro | 84.4% | 90.0% | 93.1% | 93.1% |
| Hoymiles HiBattery 4020 X | 85.7% | 91.6% | 94.8% | 94.8% |
| Hoymiles HiBattery 4020 AC | 68.5% | 71.4% | 73.0% | 91.5% |
| EcoFlow STREAM Ultra | 84.2% | 88.6% | 90.9% | 90.9% |
| EcoFlow STREAM 5000 | 81.3% | 86.5% | 89.4% | 89.4% |
| SunEnergyXT 500 | 84.9% | 91.1% | 94.5% | 94.5% |
| Zendure SolarFlow 2400 Pro | 89.4% | 92.4% | 94.0% | 94.0% |
| SunEnergyXT 500 PRO | 84.9% | 91.1% | 94.5% | 94.5% |
| Anker SOLIX Solarbank MAX | 85.9% | 92.2% | 95.7% | 95.7% |
| EcoFlow STREAM AC 5000 | 59.7% | 62.0% | 63.1% | 88.4% |
| Zendure SolarFlow 2400 AC + AB3000X | 74.6% | 76.6% | 77.7% | 91.7% |
| Zendure SolarFlow 2400 AC+ | 73.7% | 75.6% | 76.6% | 93.0% |
| Anker SOLIX Solarbank Max AC | 62.3% | 65.1% | 66.6% | 91.5% |
| Hoymiles HIT-10L-G3 + 10 kWh | 95.0% | 95.0% | 95.0% | 95.0% |
| Huawei SUN2000-15K-MB0 + LUNA2000-14-S1 | 95.0% | 95.0% | 95.0% | 95.0% |
| Huawei SUN2000-MAP0 + LUNA2000-7-S1 | 95.0% | 95.0% | 95.0% | 95.0% |
| Huawei SUN2000-MAP0 + LUNA2000-14-S1 | 95.0% | 95.0% | 95.0% | 95.0% |
| Huawei SUN2000-MAP0 + LUNA2000-21-S1 | 95.0% | 95.0% | 95.0% | 95.0% |

交流耦合的几台在 200–400 W 有实测的低负载效率（63%–78%），再往下还要更低。带混合逆变器的系统没有分功率的效率数据，仍是固定的 95%，小负载这一项对它们还没有生效——HTW 的数据显示它们在 100 W 时只有 66%–86%，要接进去需要每台逆变器自己的曲线。

## 没做的

- 不带电池的混合逆变器和微逆的夜间功耗只进了表，没有进计算（微逆可以忽略；混合逆变器一年约 20 kWh）。
- 安装当天的预览（`Game::advance` 里的六月日曲线）没有加。
- 机架式电池的小负载效率、工商业柜的辅助用电、冬季加热以外的温控耗电都没有数据。
- COMPUTER BILD、Photovoltaikforum 打不开，Anker E1600、Marstek B2500、Jupiter、Venus C/E 2.0、SunEnergyXT 500、Solarbank MAX、HiBattery 4020 AC 等仍是均值，有了实测应当替换。
