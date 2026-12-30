# 第 7 项 · Windows 储能数据审计

资料基线 `c313a01`，按 `07eb06f` 补查温度，并按 `862cff7` 的 `research/spec/planung-und-anpassen.md` 第 7 项更新展示与验收要求。核对日 2026-12-28。上述提交间储能目录和本报告引用的 Windows 储能实现无变更。仅核对数据，未改工程、目录或模型。

**目前可先补 SunEnergyXT 两款的可用容量，分开登记各型号的网充、备电口和实测待机功耗。** 华为 S1 有欧洲质保文件可追到单包吞吐量。其余机型仅凭使用寿命和循环宣传值，仍无法标定质保衰减曲线。

## 目录覆盖和 Windows 实际路径

- `src/lab-catalog.json` 的 `batteries` 共 107 条，含主机、模块和套装。按字段非空计，`nominal` 107，`usable` 16，`dcCharge` 53，`dcDischarge` 59，`acIn` 33，`acOut` 41，`pvMax` 32，`mppt` 31，`manual` 107，`dcSource` 63，`powerBasis` 3。目录日期 2026-12-25。缺少统一的往返效率、待机、网充许可与上限、备电可用性与上限、质保年限与循环或吞吐量、期末承诺及逐值来源日期字段。`notes` 有部分文字线索。对被动电池包，网充与备电取决于主机。
- Windows 按 `UE5/Source/Solarwerk/` 下 `SolarReport.cpp::units`、`SolarLayout.h::batteryWh` 和 `Build::spec()` 对照。31 个主机槽位中 19 个带电池，15 个能对应 14 条目录记录，另 4 个只指定 10 kWh。独立 AC 套装 4 种，扩容包可选 8 种、预留 1 种。表中编号互相独立，目录 ID 按型号及组合对应。
- 下表为仓库已有值，出处为上述提交的同 ID 目录行与 C++ 常量。**这些值不自动视为已核准的一级资料。** “—”表示此列待确认或无独立接口。容量单位 Wh，目录已从 kWh 换算。已匹配各行标称容量与 Windows 数值相符。功率单位 W，目录 DC 充 / 放、AC 入 / 出分列。最后一列 DC 指代码写入的充电上限，AC 分支列出配置表的输入 / 输出与往返系数。网口、备电口、主机电池、整套系统限值须分别记录。

| Windows 编号 | 设备及目录 ID | 标称 | 可用 | 目录 DC | 目录 AC | Windows 参数或宿主 |
|---|---|---:|---:|---:|---:|---|
| 2 | Anker SOLIX Solarbank 3 E2700 Pro (A17C5)（`sb3pro`） | 2688 | — | 1800 / 1200 | 1200 / 800 | DC 1800，特定单机 >800 配独立备电 1200 |
| 3 | Zendure SolarFlow 800 Pro 2 (ZDA2503)（`sf800pro2`） | 1920 | — | 1440 / 1440 | 1000 / 800 | DC 1440 |
| 4 | Anker SOLIX Solarbank 4 E5000 Pro (AE103)（`sb4pro`） | 5024 | — | — / — | 2500 / 2500 | DC 2512，0.5C 假设 |
| 5 | Hoymiles HiBattery 4020 X (HB-4020-X)（`hb4020x`） | 4020 | — | 2000 / 2000 | 2000 / 800 | DC 2000 |
| 6 | Hoymiles HiBattery 4020 AC (HB-4020-AC)（`hb4020ac`） | 4020 | — | 2000 / 2000 | 2000 / 800 | 配微逆，缺专用 AC 充电上限 |
| 7 | EcoFlow STREAM Ultra（`streamultra`） | 1920 | — | — / — | 1050 / 800 | DC 960，0.5C 假设 |
| 12–15 | Hoymiles HIT-10/12/15/20L-G3 + 10 kWh | 10000 | — | — | — | DC 5000，电池型号待确认 |
| 16 | EcoFlow STREAM 5000（`stream5000`） | 5024 | — | 2500 / 2500 | 2500 / 2500 | DC 2500，未按扩容提高 |
| 21 / 28 | Huawei LUNA2000-14-S1（`luna14s1`） | 13800 | 13800 | 7000 / 7000 | — / — | MB0 充放各 7000，MAP0 放电还受逆变器限制 |
| 22 | SunEnergyXT 500（`sxt500`） | 5024 | — | 2400 / 2600 | 2400 / 800 | DC 2400，未独立设 EPS |
| 23 | Zendure SolarFlow 2400 Pro (ZDSF2400P)（`sf2400pro`） | 2400 | — | 2400 / 2400 | 2400 / 2400 | DC 2400，放电上限 2400 |
| 24 | SunEnergyXT 500 PRO（`sxt500pro`） | 5024 | — | 2400 / 2600 | 2400 / 2400 | DC 2400，未独立设 EPS |
| 27 | Huawei LUNA2000-7-S1（`luna7s1`） | 6900 | 6900 | 3500 / 3500 | — / — | MAP0 充 3500，放电还受逆变器限制 |
| 29 | Huawei LUNA2000-21-S1（`luna21s1`） | 20700 | 20700 | 10500 / 10500 | — / — | MAP0 充 10500，放电还受逆变器限制 |
| 30 | Anker SOLIX Solarbank Max (AE111)（`sbmax`） | 7000 | — | 3500 / 3500 | 3500 / 4600 | 独机充放各 3500，加 1 / ≥2 包充 7000 / 10000，放 4600，备电 3500 |
| AC 0 | EcoFlow STREAM AC 5000（`streamac5000`） | 5024 | — | 2500 / 2500 | 2500 / 2500 | AC 2500 / 2500，80% |
| AC 1 | Zendure SolarFlow 2400 AC + 1 × AB3000X（`sf2400ac`） | 2880 | — | 2400 / 2400 | 2400 / 2400 | AC 2400 / 2400，84%，含 1 包 AB3000X |
| AC 2 | Zendure SolarFlow 2400 AC+ (ZDSF2400AC+)（`sf2400acplus`） | 2400 | — | 2400 / 2400 | 2400 / 2400 | AC 2400 / 2400，84.5% |
| AC 3 | Anker SOLIX Solarbank Max AC (A17E2)（`sbmaxac`） | 7000 | — | 3500 / 3500 | 3500 / 3500 | AC 3000 / 800，83.5%，特定试验可到 3500 |
| 包 0 | Anker SOLIX BP1600 (A17C13Z1-85)（`bp1600`） | 1600 | — | 1000 / — | — / — | 预留，价格为 0，不可选 |
| 包 1 | Anker SOLIX BP2700 (A17C53Z1-85)（`bp2700`） | 2688 | — | 1800 / — | — / — | 2、4，≤5 包 |
| 包 2 | Anker SOLIX BP5000 (AE1033Z1-85)（`bp5000`） | 5024 | — | — / — | — / — | 2、4，≤5 包 |
| 包 3 | Zendure AB2000L（`ab2000l`） | 1920 | — | 1440 / 1440 | — / — | 3，≤5 包 |
| 包 4 | Hoymiles HiBattery 4020 S (HB-4020-S)（`hb4020s`） | 4020 | — | 2000 / 2000 | — / — | 5、6，≤3 包 |
| 包 5 | EcoFlow STREAM Erweiterungsbatterie 5000（`stream5000ext`） | 5024 | — | 1800 / 1800 | — / — | 16，≤2 包 |
| 包 6 | SunEnergyXT B500（`sxtb500`） | 5024 | — | 2400 / 2600 | — / — | 22、24，≤5 包 |
| 包 7 | Zendure AB3000L (ZDB2503)（`ab3000l`） | 2880 | — | 1680 / 1680 | — / — | 23，≤5 包 |
| 包 8 | Anker SOLIX BP7000 (A17E23Z1-80)（`bp7000`） | 7000 | — | 3500 / 3500 | — / — | 30、AC 3，落地 ≤5 包，AE111 壁挂 ≤3 包 |

`SolarUpgrade.h::storagePacks/stackLimit/acStores/acStackLimit` 和 `SolarMax.h` 定义上述扩容组合。扩容通常仅增 Wh，AE111 另按包数调功率。AC 1 已含 AB3000X，不能再算一次。`SolarLayout.h::spec()` 只给 AC 3 写单独的 `acChargeW`，其余 AC 分支受现有功率回退逻辑约束。上表亦未计入试验、并机和总线限制。

`SolarLabModels.h::labModels` 还含 15 种只用于试验台的储能。6 个目录 ID 直接对应 `sb2pro`、`sb2ac`、`sb1`、`pvhub1200`、`pvhub2000`、`msa2`。另 9 个均有 `src/lab-advanced.json` 记录，单独计数，9 个 `usable` 均为空。下表为该头文件已有数据。

| 试验组合 | Wh | 核对进度 |
|---|---:|---|
| Jackery HomePower 2000 Ultra | 2048 | 支持页可读，手册及单独的 AC 输入待确认 |
| priwatt Avocado Orbit M | 2110 | 见下方原厂手册 |
| CONOW CBE2000 Pro | 2048 | 见下方原厂页 |
| CONOW Lyra 2500 Pro | 2560 | 见下方原厂页 |
| Indevolt SolidFlex 3000 Hybrid Pro | 2010 | 同页出现不同容量，需按型号手册拆分 |
| Solakon ONE | 2110 | 见下方原厂手册 |
| Maxxisun Maxxicharge 5.0 V2 + CCU V2 | 5222 | 扩展目录 5222.4 Wh，Windows 整数取 5222 Wh。目录 DC 充 / 放 3000 / 2000 W，试验代码仅明确放电限制 |
| EET SolMate 3 | 2560 | 待确认 |
| Zendure Hyper 2000 + AB2000 | 1920 | `hallhyper2000` 与目录 `hyper2000` 的 AB2000X 有别，不套用 |

## 一级资料核对

本次逐个请求 `batteries[].manual`，仅移除页码锚点，保留版本查询串。79 个独立 URL 中 8 个返回可读文档或商品页，其余 71 个本次工具未取得正文，不能据此判定链接失效。以下区分目录直链、代码已有链接及另查原件。网页未标明发布日期或修订号时均记“待确认”，核对日不能代替发布日期。PDF 页码按文件页序从 1 起算。

### Windows 主机和扩容包

| 原厂资料及位置 | 可单独登记 | 待确认与限制 |
|---|---|---|
| [SunEnergyXT 500 / 500 PRO](https://sunenergyxt.com/details-500-series)，`SolarUpgrade.h` 已链，系列对比、Batteriekapazität、FAQ，日期与版本待确认 | 两款标称 5024 Wh，可用 **4800 Wh**。支持网充，PV 和 AC 合计最多 2400 W。并网输出依次 800 / 2400 W。备电口 2400 W，与并网输出共享 2400 W。保修 10 年 | >10000 次为电芯测试，25±2 °C、80% DoD、充放均 0.5C、末容量 >70%。质保吞吐和期末承诺待确认。目录 DC 放电 2600 W 不等同于 AC 输出 |
| [Anker A17C5](https://www.ankersolix.com/de/balkonkraftwerk-mit-speicher/solarbank3-a17c5)，目录扩容包 `dcSource`，技术规格、FAQ，日期与版本待确认 | 2688 Wh，单机最高充电 1800 W，附 1–5 个 BP2700 时达 3600 W。明确可网充 1200 W，离网口 1200 W，保修 10 年 | AC 输入及旁路 2000 W 均非网充上限。产品页并网最大 1200 W 与目录德国档 800 W 须保留接法与地区。6000 循环后 70% 为寿命声明。当前代码仅加包不提高充电上限 |
| [Anker BP2700](https://www.ankersolix.com/de/products/a17c53z1-85sr)，目录 `manual`，规格及 FAQ，页面日期待确认 | 2688 Wh，单包充电 1800 W，10 年保修，寿命宣传上限 6000 次 | 不能据此写成质保 6000 次。页面所列手册链接日期 2025-04-27 仅用于追查版本 |
| [Anker Max AE111](https://www.ankersolix.com/de/plug-in-solarspeicher/solarbank-max-ae111) 与 [Max AC A17E2](https://www.ankersolix.com/de/balkonkraftwerk-mit-speicher/solarbank-max-a17e2)，`SolarMax.h` 和 `SolarUpgrade.h` 已链，规格及 FAQ，日期与版本待确认 | 各 7000 Wh，10 年保修，10000 次为寿命。AE111 交流充放上限为插接 3500 W、固定 4600 W。A17E2 工厂充 / 放 3000 / 800 W，独立回路最高 3500 / 3500 W | 两官网均写离网 3680 W，代码注释按两数据表第 2 页取有功 3500 W，明确区别 3.68 kVA。原表暂未取到，保留冲突。A17E2 的 30 MWh 为寿命宣传，网充策略及质保吞吐须再核 |
| [EcoFlow STREAM 5000](https://www.ecoflow.com/eu/stream-series-plug-and-play-solar-battery/specs?generalKey=stream-5000-ac)，目录 `dcSource`，Specs → Battery，日期与版本待确认 | 5024 Wh，主机电池充放各 2500 W，系统最高充 / 放 4000 / 3000 W，AC 充电输入与离网口各 3000 W，并网 800 / 3000 W，10000 次寿命，10 年保修 | URL 含 AC，但实际响应标题为 STREAM 5000 且含 PV。只按普通版登记候选，AC 5000 与扩容电池须另核。目录 AC 2500 / 2500 W 的配置范围待确认 |
| [Zendure AB3000L ZDB2503](https://cdn.shopify.com/s/files/1/0550/5312/3661/files/AB3000L_6_20260422_removed.pdf?v=1779939696#page=3)，目录 `manual`，德文 PDF 第 3 页，印刷页 10 §1，文件名标记 20260422，正式发布日期与版本待确认 | 2880 Wh，单包最大输入 / 输出各 1680 W，两个或更多时手册列 1920 W，循环寿命 6000 次 | 不按包数乘功率。第 9 页默认待机 10 分钟为时长，不提供 W。质保周期及 EOL 待确认 |
| [华为 LUNA2000 S1 德文原件](https://solar.huawei.com/dam/asset/view/a2c1390860e44a34b458a1fbdcfce68f.pdf#page=2)，另查 DE V2，2025-12，第 2 页及脚注 1、4，与 [DE V1](https://solar.huawei.com/admin/asset/v1/pro/view/3ea7840b450f4a1ca3a8b326271f927f.pdf#page=2) 2023-03 交叉核对 | 7 / 14 / 21-S1 对应 6.9 / 13.8 / 20.7 kWh 可用，最大充放各 3.5 / 7 / 10.5 kW。初始 25 °C、0.2C、100% DoD。目录已有 | 手册脚注提示温度降额，未给曲线。按 7-E1 模块组合来选行，不能按逆变器型号替代。网充和备电还需主机、附加设备及地区配置 |
| [华为欧洲质保政策](https://solar.huawei.com/dam/asset/view/0037bf38d384473ea477e3ebf9c8f6df.pdf#page=11)，另查 V1.2，2026-11-23，第 5–6、9、10–11 页附录 3 | S1 每个 6.9 kWh 包 28.84 MWh、期末 60%，以时间和吞吐条件先达到为准。总计 15 年，第 6–15 年有 FusionSolar 接入条件 | 未接入或连续断开超过 6 个月影响进阶质保。按单包记录，吞吐计量点待确认。第 9 页另一段性能质保适用 241 系列，不混用 |

### 另查原厂资料，核对同名版本

- [Hoymiles HB-4020-X](https://www.hoymiles.com/uploadfile/1/202606/95d670b3a3.pdf#page=2) REV 1.1、[HB-4020-AC](https://w3oss.hoymiles.com/uploadfile/1/202610/287c58a5c3.pdf#page=2) REV 1.3，均为英文表，©2026，发布日期待确认。两份的第 2 页列主机，第 3 页列 HB-4020-S。各 4020 Wh，电池充放上限 2000 W，寿命 ≥8000 次至 70% SOH，保修 10 年。主机离网口均为 2500 W。X 版并网 800 W，XM 为 2500 W。AC 英文表并网额定范围与德国目录 800 W 档需按市场核对。
- [Anker AE103](https://www.ankersolix.com/de/products/ae103?o_c=de&s_main=AE1033Z1-DE&s_panel=BUNDLE-A5553412-8&varId=64928774226269) 与 [BP5000](https://www.ankersolix.com/de/products/ae1033z1-85) 技术栏分别为 5024 Wh、保修 10 年。AE103 备电口 2500 W。各网页版本、日期待确认。
- [EcoFlow AC 5000](https://de.ecoflow.com/products/stream-ac-solar-battery) 德国规格单列 5024 Wh，单机电池充放 2500 W，系统各 3000 W，AC 输入与离网口 3000 W，并网 800 / 3000 W，10000 次，10 年。与普通版系统充电上限不同。[STREAM Ultra](https://eu.ecoflow.com/products/stream-ultra-pro) 自身规格栏为 1920 Wh、AC 充电输入 1050 W、并网 800 W、6000 次、10 年。网页版本、日期待确认。
- [Zendure AB2000L / X / S](https://www.zendure.de/products/zendure-solarflow-batterie-ab2000s-ab1000s?variant=55208541979002) 对应规格栏。AB2000L 1920 Wh、单包 1440 W、两个以上 1920 W，寿命 6000 次。网页版本、日期待确认。

### 扩展试验台与其余可读目录链接

- [priwatt Orbit M](https://api.priwatt.de/media/b4/ab/2c/1756284970/AvocadoOrbit_Bedienungsanleitung_DE_V1.0.0_20250819%20de.pdf#page=5)，V1.0.0，文件标记 20250819，第 5 页。2110 Wh，最大充放电流各 60 A，EPS 1200 VA。[Solakon ONE WF2000M](https://www.solakon.de/cdn/shop/files/Solakon_ONE_Bedienungsanleitung_050925_71695673-363d-46f8-b56d-f8f9db6c9256.pdf?v=8488876551935588973#page=33) 第 33 页同列 2110 Wh、60 A、EPS 1200 VA，文件名标记 050925，正式日期待确认。均保留原单位。
- [CONOW CBE2000 Pro](https://doc.entratek.de/Conow_CBE2000Pro_Benutzerhandbuch.pdf#page=15)，手册 01，2025-10-28，第 15–16 页及第 31 页。CME03-2BS204-08 标称 2048 Wh、最大充 / 放 40 / 45 A，支持网充限额，旁路关闭自耗 11.5 W，10 年，25 °C 下 >6000 次。[Lyra 2500 Pro](https://images.tuyaeu.com/conow/conow_lyra_2500_pro_datasheet_de.pdf#page=2) 第 2 页，日期与版本待确认，2560 Wh、单机 EPS 1500 W、并机 2400 W、10 年、25 °C 下 >6000 次。二者的 94.8% 最大输出和 94.5% 充电效率都不能直接记为往返效率。
- [Indevolt](https://www.indevolt.com/products/indevolt-solidflex-3000-hybrid-pro-solar-power-system-with-semi-solid-lifepo-batteries) 页同时出现 1792 / 2010 Wh、2400 / 3000 W，版本对应关系待确认。扩展目录 9 个手册链接中 6 个可取得页面或文档，Maxxisun、EET、Hyper 本轮未取得正文。
- [Hoymiles HB-1920-AC-SV](https://cdn.shopify.com/s/files/1/0798/3818/3654/files/Datasheet_HB-1920-AC-SV_Global_DE_REV1_d1b27363-ecc6-4892-86de-6cff25042483.pdf?v=1792743684#page=2) 第 2 页，文件标记 REV1，©2025，保修 10 年、寿命 ≥6000 次，离网连续 800 VA、峰值 1200 VA 持续 10 s，电池充放各 1000 VA。[Zendure AB2000S](https://cdn.shopify.com/s/files/1/0722/0956/3903/files/AB2000S_User_Manual_V2.0_2040903.pdf?v=1732607989#page=5) V2.0 第 5 页，1920 Wh，最大输入输出各 1200 W。准确发布日期均待确认。
- [Marstek SATURN B2500-D](https://de.marstekenergy.com/products/saturn-b2500-d) 规格页，日期待确认，2240 Wh，>6000 次、保修 10 年。[VENUS-E 数据表](https://miniminipower.com/cdn/shop/files/Marstek_Venus_E_5.12kWh_Datasheet.pdf?v=13274225725830642386#page=2) 第 2 页写 5120 Wh、90% DoD，未注明 2.0 版本，不回填。[Deye BOS-G Pro](https://deye.com/wp-content/uploads/2026/04/deye-bos-g-pro-series_brochure-20260414v1.0.pdf#page=3) V1.0，2026-04-14，第 2–3 页区分单包 5.12 kWh 与最小 5 包系统，不能把系统值写入模块。[Pylontech US5000C](https://miniminipower.com/products/pylontech-us5000-lifepo4-batterie-4-8kwh) 为商家页，须另核厂家原件。

## 二级资料能补哪些值

`src/lab-evidence.json` 共 200 条，按目录 ID 相交得到 34 个储能 ID 的 120 条，含 AC 74、DC 9、容量 2、说明 27、逆变器 3、现场 5。原记录有来源、链接和说明，缺统一日期、温度和版本。`src/lab-efficiency.js::pointsFor()` 区分路径和负载。以下逐篇核对，日期为所引文章刊出或更新日。不同测试不直接平均。便携插座测得的可交付电量已经含放电损耗，不能再乘一次同一路效率。

| 型号与独立测试来源 | 可用观测 | 待机及限制 |
|---|---|---|
| A17C5 [EnergieMagazin](https://www.energiemagazin.com/anker-solix-solarbank-3-pro-e2700-balkonkraftwerk-speicher-test/) 2026-08-15 | SOC 5–100%，800 W 放电，AC→AC 82.1%，DC→AC 83.5% | 市电待机约 9.5 W，休眠 0 W。另一篇 [SMARTzone](https://www.smartzone.de/anker-solarbank-3-pro-im-test/) 2025-05-07 记录 7.7 W、关闭外部插座约 2–3 W，需保留模式 |
| AE103 [CHIP](https://www.chip.de/test-kaufberatung/haushalt-garten/anker-solix-solarbank-4-pro-im-test_004767d5-281c-4986-8db8-764d3aba7ea2.html) 2026-08-21、[COMPUTER BILD](https://www.computerbild.de/artikel/Tests-Energie-Anker-Solarbank-4-Pro-Test-40996219.html) 2026-06-09 | AC→AC 73.5%，PV→电池→家网 200 / 800 W 时 77% / 84.3%。另一测试单放 100→1%、约 1800 W 得 4.74 kWh | 待机 7.4 W，离网口开启 35.6 W |
| HB-4020-X [SMARTzone](https://www.smartzone.de/hoymiles-hibattery-4020x-im-test/) 2026-07-22、[COMPUTER BILD](https://www.computerbild.de/artikel/Tests-Energie-Hoymiles-HiBattery-4020-X-Dieser-Balkonkraftwerk-Speicher-ueberrascht-im-Test-f0d91a2-41140997.html) 2026-11-09 | 多负载 AC 放出 3550 Wh / 输入 4331 Wh ≈ 81.97%。独立单放 100→10% 约 3500 Wh | 正常待机约 7.5 W，离网口另核 |
| STREAM 5000 [CHIP](https://www.chip.de/test-kaufberatung/haushalt-garten/ecoflow-stream-5000-im-test_8402f043-3dd1-4391-96ef-b9d7710787ad.html) 2026-11-19 | AC→AC 65.1%，PV→电池→家网 200 / 800 W 时 68.4% / 79.9% | 待机 7.4 W，离网口开启 9.6 W |
| SolarFlow 2400 Pro [SMARTzone](https://www.smartzone.de/zendure-solarflow-2400-pro-im-test-das-laeuft-und-laeuft-und-laeuft/) 2026-03-21 | 混合负载，保留 5%，2255 Wh / 2600 Wh ≈ 86.73% | 并网表端 0.1–0.3 W，脱网 24 小时约耗 72 Wh。两种工况不可相加 |
| AE111 [COMPUTER BILD](https://www.computerbild.de/artikel/Tests-Energie-Balkonkraftwerk-Speicher-Anker-Solarbank-Max-Test-42518987.html) 2026-12-21 | 两次 AC 充放测得 84.2% | 待机待确认 |
| A17E2 [Energienerds](https://energienerds.nl/index.php/2026/05/16/anker-solix-solarbank-max-ac-review) 2026-05-16、[COMPUTER BILD](https://www.computerbild.de/bestenlisten/Tests-Energie-AC-Speicher-Balkonkraftwerk-Anker-Jackery-EcoFlow-im-Vergleich-bc99610-41280707.html) 2026-10-09 | 前者 800 / 2500 W 测得 83.5% / 83.7%，后者 86.2% | 前者区分内部自耗 29 W 和网侧 2.64 W，套用前要剔除往返已含部分 |
| SunEnergyXT 500 [COMPUTER BILD](https://www.computerbild.de/artikel/Tests-Energie-SunEnergyXT-500-Test-40853375.html) 2026-04-15 | 备电口约 1830 W，95→10% 实放 4.1 kWh | 4.82 kWh 为外推值，缺输入量，无法计算往返 |

## 温度证据

**本节用于内部数据核对。** 来源等级、估算类别、证据链接、日期及条件仅保存在内部数据文件。客户界面和客户报告均不逐值标注估算或来源等级，仅保留整体说明，告知结果为模型估算，不能代替现场测量和安装审核。厂家值与同工况实测值均应留档，默认使用实测值。

**温度计算默认开启，客户可以关闭。** 后续验收在相同设备、负荷、天气和电价下对照室内与室外的冬季可用电量差异。关闭时应回到未考虑电池温度的基准值，不再扣除电池温度引起的额外加热开销、充放降额或效率损失。只切换此项，不连带改变光伏组件温度、普通待机或其他模型参数。该开关为需求，当前尚未实现。

表中级别按字段分开。**1** 为厂家，该级的工作区间或加热说明只证明运行边界。**2** 为独立测试，**3** 为第三方实测。没有同型号功率点时列“估”作为下一步候选，绝不把相邻型号的数写入实测栏。温度均为 °C。下表链接沿用上文同型号原文，另查资料随行标出。未注明版本、日期的原厂网页及文件均待确认。

### 厂家新增边界与冲突

- [Zendure 低温说明](https://www.zendure.de/blogs/news/solarspeicher-laedt-bei-kaelte-nicht)，2026-11-02，分型号表和加热供电段。2400 Pro、2400 AC+、4000 Mix Pro、4000 Mix AC+ 充 0～55，放 −20～55。该文说明需要充电且电芯 ≤0 时预热，典型约 8～10 停，不同固件有差别。原 AB1000 无加热。Hub 1200 / 2000 加热只靠 PV，2400 AC / AC+ 靠市电，2400 Pro 可结合 PV 与市电。厂家示例 70 W × 20 分钟约 23 Wh，不可替代各设备实测。
- [ZDA2503 手册镜像](https://www.solocal-energy.de/wp-content/uploads/2026/05/Anleitung-Datenblatt-SolarFlow_800_Pro_2_20260317_removed.pdf#page=3) 第 3 页，文件标记 20260317，充 0～55，放 −20～55。单机电池充放 1440 W，加包后 2000 W。当前 Windows 仍按 1440 W。[ZDSF2400P 手册镜像](https://www.akkuman.de/shop/mediafiles/PDF/Zendure/SolarFlow%202400%20Pro/SolarFlow_2400_Pro_User_Manual_DE_20260122_removed_029d5a1d-2417-486e-a826-87e6bc05d85b.pdf#page=3) 第 3 页，印刷页 32，文件标记 20260122，电池充放 2400 W，并网默认 800 W、Premium 2400 W。此表另列 AC 最大输入 3200 W，不用作网充限值。[2400 AC+](https://www.zendure.de/collections/solarflow-serie/products/zendure-solarflow-2400-ac-plus?variant=56475800764794) 自身规格支持自加热。
- [2400 AC 套装](https://www.zendure.de/products/zendure-solarflow-2400-ac?variant=55167555142010) 采用 AB3000X，单包输入输出 2880 W，控制器电池端 2400 / 2600 W，并网输入输出及离网输出 2400 W。规格栏的包充电 0～50 与 [DE V01 第 2 页](https://r2.pvsale24.de/media/SolarFlow2400ACFlyer.pdf#page=2) 0～55 不同，需核对 ZDAB3000X-gy / -s2-gy，放电 −20～60、自热 −20～0 一致。
- [SunEnergyXT 500 系列德文表](https://cdn.balkonkraftwerk.de/downloads/SunEnergyXT%20500/Datenblatt%20SunEnergyXT%20500.pdf#page=2) 文件标记 260211，第 2 页明确 500 / PRO 工作 −20～55、**超过 45 开始降额**，未列降额斜率和具体方向。第 3 页 B500 工作 −20～55，不能照搬主机曲线。
- [Anker BP7000](https://www.ankersolix.com/de/products/a17e23z1-80?o_c=&s_main=A17E23Z1-80-DE&varId=64764064891229) 与 [Solarbank 2 Pro / Plus](https://www.ankersolix.com/de/products/a17c13z1?o_1=&o_2=1&o_2_p=0&o_3=&o_3_v=) 规格栏，BP7000 工作 −20～55、主动加热，2 Pro / Plus 标注充放 −20～55。[EcoFlow AC Pro](https://de.ecoflow.com/products/stream-ac-pro-ac?variant=55835191837053) 规格与 [Ultra X](https://eu.ecoflow.com/products/stream-ultra-x) 规格均列工作 −20～55、低温充电自热触发 ≤5。与 5000 系列 ≤10 有别。
- [MS-A2 德文表](https://www.hoymiles.com/uploadfile/1/202505/99a899db51.pdf#page=4) V1.5，2024-12-16，第 4 页充 0～55，放 −20～55。[华为 S0](https://solar.huawei.com/de/products/LUNA2000-5-10-15-S0/specs/) 规格栏为工作 −20～55，单独记录，不能套 S1 的质保。
- 园区有独立柜与集装箱。[LUNA2000-215-2S10](https://solar.huawei.com/admin/asset/v1/pro/view/0fd2247dd2bd4f2ba5e4926fbdd0e4eb.pdf#page=1) 第 1 页，215 kWh、108 kW、最高循环效率 91.3%，工作 −30～55，超过 50 降额。[LUNA2000-2.0MWH-2H1](https://solar.huawei.com/admin/asset/v1/pro/view/609cbe93e3e24c1a9c9fe02f812129fc.pdf#page=1) 第 1 页，2032 kWh、≤0.5C，额定 338.7 kW × 3，工作 −30～55。代码按外置 PCS 1000 kW。两份原厂 PDF 均未核明版次及发布日期，最高效率不作全年实测值。

### 二级温度实测及第三级线索

| 证据号与来源 | 可录入的功率或加热观测 | 使用限制 |
|---|---|---|
| T1 [SMARTzone A17C5](https://www.smartzone.de/anker-solarbank-3-pro-im-test/) 2025-05-07 | 电池 3 / 12 / 19 °C 充 300 / 580 / 860 W。−18 °C 经约 45 分钟预热至 3 °C，加热 120–150 W | 表列 26 °C 满功率，正文另提 22 °C，拐点待核。核对是否附扩容包 |
| T2 [SMARTzone A17C2](https://www.smartzone.de/anker-solarbank-2-ac-im-test-das-neue-speichersystem-mit-direkter-netzkoppelung/) 2025-03-06 | 3 / 11 / 18 / 22 °C 充 200 / 370 / 550 / 1000 W | 低温时加热并非每次可靠启动 |
| T3 [SMARTzone STREAM 5000](https://www.smartzone.de/ecoflow-stream-5000-test/) 2026-11-17 | 电芯 12–16 °C 约 700 W，约 17–19 °C 恢复满功率 | 低温放电同时改变负载，无法隔离效率。原文 4357 Wh 与 5420 Wh 的比值和其自报 79.2% 不同，且始末 SOC 不齐，不作为校准值 |
| T4 [SMARTzone HiBattery 1920 AC](https://www.smartzone.de/hoymiles-hibattery-1920-ac-im-test-kleiner-speicher-ganz-gross/) 2025-12-15 | −20 °C 预热约 55 分钟至 9 °C，约 150 W。9 至不足 18 °C 充 200 W，18 °C 起达 1000 W | AC 路径实测，不能移给 4020 系列 |
| T5 [SMARTzone SolarFlow 2400 Pro](https://www.smartzone.de/zendure-solarflow-2400-pro-im-test-das-laeuft-und-laeuft-und-laeuft/) 2026-03-21 | 起温 −15 °C，约 80 分钟达 6 °C，可满功率充电。表端网侧加热最高 75 W，PV 支持约 22 W | 自动模式与手动 AC 充电触发逻辑有别，App 显示与插座读数有别 |
| T6 [SMARTzone 800 Plus](https://www.smartzone.de/zendure-solarflow-800-plus-test/) 2026-01-13 | 更新说明列 3 / 14 / 21 °C 充电可达约 370 / 800 / 1200 W | 早期固件另有 6 °C 500–580 W。具体固件号待核 |
| T7 [SMARTzone 800 Pro](https://www.smartzone.de/zendure-solarflow-800-pro-im-test-das-zenki-speichersystem/) 2025-06-07 | 市电加热约 90 W，−15 至 8 °C 约 50 分钟，随后满功率 | 不属于 800 Pro 2 |
| T8 [SMARTzone 4000 Mix Pro](https://www.smartzone.de/zendure-solarflow-4000-mix-pro-test/) 2026-12-11 | SOC 20% 时 1–2 °C 仅 163 W，3 °C 约 804 W。6 °C 约 1206 W | 与测试文中所引厂家低温预期有差异，原表待核，未将放电图推成数值 |
| T9 [SMARTzone AB2000](https://www.smartzone.de/zendure-ab2000-akku-test/) 2023-12-13 | PV Hub 场景，加热 1–72 W，本轮预热约耗 60 Wh | 仅加热过程，未确认全部主机或包修订号 |
| T10 [SMARTzone VENUS D](https://www.smartzone.de/marstek-venus-d-im-test/) 2025-12-10 | 户外 −4 至 −7 °C，可用 PV 约 1000 W，实充 550–700 W | 现场观测，缺电芯温度和固定 SOC |
| T11 [SMARTzone 4020 X](https://www.smartzone.de/hoymiles-hibattery-4020x-im-test/) 2026-07-22 | 室温 22 °C 以 2000 W 充电后同功率放电 | 仅单点，室外另一组为散热片温度，不能拟合充放降额曲线 |

**第三方实测筛查。** [Photovoltaikforum 2400 AC，第 1282 帖](https://www.photovoltaikforum.com/thread/248058-zendure-ac-2400/?pageNo=129)，2026-08-15，使用额外风扇，环境均值 26.5 °C，系统约 25～40 °C。缺原机功率与效率的温度对照，仅保留线索。[Zendure Community 2400 Pro](https://flarum-eu.zendure.tech/d/24068) 帖子本次未核到精确日期，不取数。原记录里的视频未核到含型号、工况、仪表和日期的可复测温度组。本轮没有采用第三级温度曲线。

### 逐型号温度证据等级

按 `batteries` 107 条、扩展试验 9 条、`systems` 两个参考系统、园区集装箱和 HIT 未定型号组排列。园区柜已在 `luna2152s10` 行。**“—”指本轮未核到合格数据，不能按无损耗或不支持处理。** 本轮先核 Windows 实际用到的设备及目录已链资料，未穷尽 107 款的站外搜索。第 2 列给出已有等级。第 3 列均为一级资料，引用上文同型号原件。第 4 列为二级功率测点，只有单个工作点时单列。第 5 列为第三级线索。第 6 列专指同款、同负载有可分离温度效应的整机往返效率，所有行仍缺。第 7 列仅供后续查证，均未套数。

| 目录 ID 或 Windows 组合 | 温度证据等级 | 厂家工作范围或阈值 °C | 独立充放功率 | 第三方实测 | 往返效率随温度 | 充放缺口的候选 |
|---|---|---|---|---|---|---|
| `sb1` | 待确认 | — | — | — | — | 估 T1 / T2 |
| `sb2pro` | 1 范围 | 充放 −20～55 | — | — | — | 估 T1 / T2 |
| `sb2plus` | 1 范围 | 充放 −20～55 | — | — | — | 估 T1 / T2 |
| `sb2ac` | 2 充 | — | T2 充，预热 | — | — | 只用上述测点 |
| `sb3pro` | 1 范围，2 充 | 工作 −20～55，低温加热 | T1 充，预热 | — | — | 只用上述测点 |
| `sb4pro` | 1 范围 | 工作 −20～55 | — | — | — | 估 T1 / T2 |
| `sbmax` | 1 范围 | 工作 −20～55 | — | — | — | 估 T1 / T2 |
| `sbmaxac` | 1 加热 | 加热可至 −20 | — | — | — | 估 T1 / T2 |
| `stream5000` | 1 范围，2 充 | 工作 −20～55，自热 ≤10 | T3 充 | — | — | 只用上述测点 |
| `streamac5000` | 1 范围 | 工作 −20～55，自热 ≤10 | — | — | — | 估 T3 |
| `sf800plus` | 1 加热，2 充 | 有自热 | T6 充，预热 | — | — | 只用上述测点 |
| `sf1600acplus` | 待确认 | — | — | — | — | 估 T5–T9 |
| `sf2400ac` | 1 上限冲突 | 包充 0～50 或 55，放 −20～60，自热 | — | 改装，未采用 | — | 估 T5–T9 |
| `sf2400acplus` | 1 范围 | 充 0～55，放 −20～55，自热 | — | — | — | 估 T5–T9 |
| `sf2400pro` | 1 范围，2 充 | 充 0～55，放 −20～55，自热 | T5 充，预热 | 无准确日期 | — | 只用上述测点 |
| `sf3000mixacplus` | 待确认 | — | — | — | — | 估 T5–T9 |
| `sf4000mixacplus` | 1 范围 | 充 0～55，放 −20～55，自热 | — | — | — | 估 T5–T9 |
| `sf4000mixpro` | 1 范围，2 充 | 充 0～55，放 −20～55，自热 | T8 充 | — | — | 只用上述测点 |
| `hb4020x` | 1 范围，2 单点 | 充放 −20～55，低于 0 预热 | T11 单点充放 | — | — | 估 T4 |
| `hb4020ac` | 1 范围 | 充放 −20～55，低于 0 预热 | — | — | — | 估 T4 |
| `hb1920ac` | 1 范围，2 充 | 充放 −20～55 | T4 充，预热 | — | — | 只用上述测点 |
| `streamacpro` | 1 范围 | 工作 −20～55，自热 ≤5 | — | — | — | 估 T3 |
| `streamultra` | 1 范围 | 工作 −20～55，自热 ≤5 | — | — | — | 估 T3 |
| `streamultrax` | 1 范围 | 工作 −20～55，自热 ≤5 | — | — | — | 估 T3 |
| `sf800` | 1 包 | AB2000X 自热，主机另核 | — | — | — | 估 T5–T9 |
| `sf800pro` | 1 加热，2 充 | 有自热 | T7 预热后满充功率 | — | — | 只用上述测点 |
| `sf800pro2` | 1 范围 | 充 0～55，放 −20～55，自热 | — | — | — | 估 T5–T9 |
| `hyper2000` | 1 包 | AB2000X 自热，主机另核 | — | — | — | 估 T5–T9 |
| `aio2400` | 待确认 | — | — | — | — | 估 T5–T9 |
| `sxt500` | 1 阈值 | 工作 −20～55，低于 0 加热，高于 45 降额 | — | — | — | 估 G |
| `sxt500pro` | 1 阈值 | 工作 −20～55，低于 0 加热，高于 45 降额 | — | — | — | 估 G |
| `aura5000` | 待确认 | — | — | — | — | 估 G |
| `msa2` | 1 范围 | 充 0～55，放 −20～55 | — | — | — | 估 T4 |
| `b2500d` | 1 范围 | 工作 −10～50 | — | — | — | 估 T10 |
| `jupiterc` | 待确认 | — | — | — | — | 估 T10 |
| `jupitere` | 待确认 | — | — | — | — | 估 T10 |
| `jupitercplus` | 待确认 | — | — | — | — | 估 T10 |
| `venusa` | 待确认 | — | — | — | — | 估 T10 |
| `venusc` | 待确认 | — | — | — | — | 估 T10 |
| `venuse2` | 待确认 | VENUS-E 表 −20～55，代次待确认 | — | — | — | 估 T10 |
| `venuse3` | 待确认 | — | — | — | — | 估 T10 |
| `bp1600` | 待确认 | — | — | — | — | 估 T1 / T2 |
| `bp2700` | 1 范围 | 工作 −20～55 | — | — | — | 估 T1 / T2 |
| `bp5000` | 1 范围 | 工作 −20～55 | — | — | — | 估 T1 / T2 |
| `bp7000` | 1 范围 | 工作 −20～55，主动加热 | — | — | — | 估 T1 / T2 |
| `stream5000ext` | 待确认 | — | — | — | — | 估 T3 |
| `ab2000x` | 1 范围 | 充 0～55，放 −20～60，自热 −20～0 | — | — | — | 估 T5–T9 |
| `ab2000l` | 1 范围 | 充 0～55，放 −20～60，自热 −20～0 | — | — | — | 估 T5–T9 |
| `ab3000x` | 1 上限冲突 | 充 0～50 或 55，放 −20～60，自热 | — | — | — | 估 T5–T9 |
| `ab3000l` | 1 范围 | 充 0～55，放 −20～60，自热 −20～0 | — | — | — | 估 T5–T9 |
| `hb4020s` | 1 范围 | 工作 −20～55，低于 0 预热 | — | — | — | 估 T4 |
| `sxtb500` | 1 范围 | 工作 −20～55 | — | — | — | 估 G |
| `jupitercplusext` | 待确认 | — | — | — | — | 估 T10 |
| `lb16dg3` | 待确认 | — | — | — | — | 估 T4 |
| `lb15dg3` | 待确认 | — | — | — | — | 估 T4 |
| `lb6dg3` | 待确认 | — | — | — | — | 估 T4 |
| `hione8bg3` | 待确认 | — | — | — | — | 估 T4 |
| `luna1071s11` | 待确认 | — | — | — | — | 估 G |
| `luna1612s11` | 待确认 | — | — | — | — | 估 G |
| `luna2152s10` | 1 阈值 | 工作 −30～55，高于 50 降额 | — | — | — | 估 G |
| `luna5s0` | 1 范围 | 工作 −20～55，降额曲线待核 | — | — | — | 估 G |
| `luna7s1` | 1 范围 | 工作 −20～55，降额曲线待核 | — | — | — | 估 G |
| `luna10s0` | 1 范围 | 工作 −20～55，降额曲线待核 | — | — | — | 估 G |
| `luna14s1` | 1 范围 | 工作 −20～55，降额曲线待核 | — | — | — | 估 G |
| `luna15s0` | 1 范围 | 工作 −20～55，降额曲线待核 | — | — | — | 估 G |
| `luna21s1` | 1 范围 | 工作 −20～55，降额曲线待核 | — | — | — | 估 G |
| `luna5e0` | 待确认 | — | — | — | — | 估 G |
| `luna7e1` | 待确认 | — | — | — | — | 估 G |
| `luna5e1` | 待确认 | — | — | — | — | 估 G |
| `fla48206wg1eu` | 待确认 | — | — | — | — | 估 G |
| `flb48230wg1h` | 待确认 | — | — | — | — | 估 G |
| `flb48100wg1h` | 待确认 | — | — | — | — | 估 G |
| `fla48230eu` | 待确认 | — | — | — | — | 估 G |
| `fla48280tg2eu` | 待确认 | — | — | — | — | 估 G |
| `fla48460tg2eu` | 待确认 | — | — | — | — | 估 G |
| `flb48314tg1h` | 待确认 | — | — | — | — | 估 G |
| `fla48280eu` | 待确认 | — | — | — | — | 估 G |
| `flb48314tg1` | 待确认 | — | — | — | — | 估 G |
| `luxe48100lg04` | 待确认 | — | — | — | — | 估 G |
| `us3000c` | 待确认 | — | — | — | — | 估 G |
| `us2000c` | 待确认 | — | — | — | — | 估 G |
| `us5000c` | 待确认 | — | — | — | — | 估 G |
| `sef5proc` | 待确认 | — | — | — | — | 估 G |
| `seg51prob` | 待确认 | — | — | — | — | 估 G |
| `bosg51pro` | 待确认 | — | — | — | — | 估 G |
| `sbr096` | 待确认 | — | — | — | — | 估 G |
| `tbat58v2` | 待确认 | — | — | — | — | 估 G |
| `hv11550v2` | 待确认 | — | — | — | — | 估 G |
| `tbhs51` | 待确认 | — | — | — | — | 估 G |
| `axe50l` | 待确认 | — | — | — | — | 估 G |
| `apx5p` | 待确认 | — | — | — | — | 估 G |
| `apx10p` | 待确认 | — | — | — | — | 估 G |
| `apx15p` | 待确认 | — | — | — | — | 估 G |
| `apx50pb1` | 待确认 | — | — | — | — | 估 G |
| `hbp80` | 待确认 | — | — | — | — | 估 G |
| `hbp50` | 待确认 | — | — | — | — | 估 G |
| `venusd` | 2 充 | — | T10 户外充电 | — | — | 只用上述测点 |
| `venusdext` | 待确认 | — | — | — | — | 估 T10 |
| `ab1000` | 1 加热 | 无自热 | — | — | — | 估 T5–T9 |
| `ab2000` | 1、2 加热 | 有自热 | T9 预热 | — | — | 估 T5–T9 |
| `ab2000s` | 1 范围 | 充 0～55，放 −20～60，自热 −20～0 | — | — | — | 估 T5–T9 |
| `pvhub1200` | 1 包 | AB1000 无自热 | — | — | — | 估 T5–T9 |
| `pvhub1200ab2000` | 1 包 | 对应包有自热，Hub 仅用 PV 加热 | — | — | — | 估 T5–T9 |
| `pvhub2000ab1000` | 1 包 | AB1000 无自热 | — | — | — | 估 T5–T9 |
| `pvhub2000` | 1 包 | 对应包有自热，Hub 仅用 PV 加热 | — | — | — | 估 T5–T9 |
| `pvhub2000s` | 1 包 | 对应包有自热，Hub 仅用 PV 加热 | — | — | — | 估 T5–T9 |
| `venusaext` | 待确认 | — | — | — | — | 估 T10 |
| `hp2000ultra` | 待确认 | — | — | — | — | 估 G |
| `avocadoorbitm` | 1 范围 | 工作 −20～55，有加热 | — | — | — | 估 G |
| `conowcbe2000pro` | 1 范围 | 充 0～50，放 −20～55 | — | — | — | 估 G |
| `conowlyra2500pro` | 1 范围 | 工作 −20～55 | — | — | — | 估 G |
| `indevolt3000pro` | 待确认 | — | — | — | — | 估 G |
| `solakonone` | 1 范围 | 工作 −20～55，有加热 | — | — | — | 估 G |
| `maxxicharge5v2` | 待确认 | — | — | — | — | 估 G |
| `solmate3` | 待确认 | — | — | — | — | 估 G |
| `hallhyper2000` | 1 包 | AB2000 有自热 | — | — | — | 估 T5–T9 |
| `bosg25pro` | 1 范围 | 充 0～55，放 −20～55 | — | — | — | 估 G |
| `ths102` | 待确认 | — | — | — | — | 估 G |
| 园区 LUNA2000-2.0MWH-2H1 | 1 范围 | 工作 −30～55 | — | — | — | 估 G |
| Windows 12–15 未定型号 10 kWh | 待确认 | — | — | — | — | 先查型号 |

### 估算的来源、适用条件与缺口

- **品牌估算候选** 只取上表 T 编号对应的同品牌测点。须复核相同化学体系、加热方式、包数、电池管理系统、SOC 区间和 AC / DC 路径。优先同一代产品。容量不相同时先按实测对应的 C 倍率比较。仅有充电测量时不能推放电或效率。T9 只有预热数据。若产品线不同或证据不足，应跳过该品牌测点。
- **通用估算候选 G** 只适用于已核实的磷酸铁锂电芯。功率方向可参考 [Victron Lithium NG 25.6 V 手册](https://www.victronenergy.com/upload/documents/Lithium_NG_battery_25%2C6_V/173204-Lithium_NG_battery_manual-pdf-en.pdf#page=23) §5.3 印刷页 20–21 的电芯温度与持续充放倍率图，文档号 173204，版期待确认。该图只提供另一款 LFP 电池的限流形状，禁止将其停充温度和倍率当作本机厂家参数。效率方向可参考 [Journal of Power Sources 2025-03-30，DOI 10.1016/j.jpowsour.2025.236290](https://www.sciencedirect.com/science/article/pii/S0378775325001260) §3.4 图 5、6 的 LIB HE 磷酸铁锂组，实验范围 10～45 °C。只在同倍率、SOC 区间和测温位置下比较相对常温的变化，不外推到冻结区间，不把钠电组或纯电芯效率直接用于整机 AC。没有可验证的高温效率斜率时保留待确认。电芯类型未知、液冷工商业机柜及未核实的加热策略须先补资料。
- 后续按字段记录设备、版本、来源及日期、级别、环境 / 电芯温度、SOC、负载、功率方向、连接方式、加热功率及供能源。设备温度和外界温度分别保存。室外取当地逐时气温，室内取室温。不得把室外气温直接视为已经预热的电芯温度。预热占用 PV 或购电额应单列，和效率、待机损耗去重。冬季与全年分别比较同一负荷、天气和电价下少充、少放的 kWh。

## Windows 健康度及待办边界

- `SolarLayout.h::storage()` 对主机、扩展、AC 套装直接加 Wh。`SolarLife.h::reserveWh()/sample()/integrate()` 维护实际储量，默认下限 10%，保留策略另设，停电时用 10%。初始成员 `stored=0`，试验台也可能从既有储量开始，尚无统一的“从设备保留量起算”年初规则。储量、保留比例和健康度要各自建账，容量若已扣厂家底保不能重复扣减。
- `Life::efficiency` 默认单程 0.95，折合往返 90.25%。AC 加装分支取各自往返系数平方根。一般放电上限沿用总线与专用上限的较小值，缺专用值回退为容量的 0.5C，备电缺专用值回退到并网放电值。该回退不能证明设备有备电口。当前家庭电池充电来源为 PV 富余量及可捕获的直流余量，`acChargeW` 不代表已支持分时购电。
- `SolarTestBench.h::measuredCycle()` 只在实测模式或 AC 加装分支应用。独机 2 / 4 / 5 / 7 / 16 有单列实测，2 + 1 个 BP2700 与 4 + 1 个 BP5000 各有独立观测。其他并机或扩容不推断。扩展试验台有 5 条参考系数，含不同路径。不会自动把网页全部测试带入持续运行。
- 未查到家用储能按包记录的 SOH、等效满循环、日历老化、质保吞吐累计、独立待机和热控能耗或更换计费。`SolarLife.h` 中热故障处理影响 PV。`SolarPark.h::Farm` 的 `health` 影响园区发电并可维护恢复，`capacity()` 仍按设备数量计算。即使 `SolarArchive.cpp` 已写入 `f.health`，这也不能作为电池 SOH。
- 目前能整理原值和证据，仍待确定老化中循环与日历的分配、各自上限、更换阈值、替换费用及新旧包装混合规则。按年连续 SOC、模型退化回归、同参数年度发电与自用和 20 年收益差、冬季与年度温度损失需在接入模型后验证，本轮未实施。
