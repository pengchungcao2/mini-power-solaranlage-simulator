# 第 7 项 · 储能待机、可用电量与老化依据

核对日期为 2026-12-28，市场以德国为准。三表用于内部校准，未修改 [往返效率基准](storage-roundtrip.csv)、Windows 模型、存档、界面或客户报告。取值口径见 [储能盘点](storage.md) 与 [规划需求](planung-und-anpassen.md)。本批每张表的主键和顺序一致。

| 表 | 核验结果 | 不能直接使用的读数 |
|---|---|---|
| [storage-standby.csv](storage-standby.csv) | 29 款有专门记录。10 款有普通待机的电网和电池两路读数，另 8 款有同品牌参考、30 款有同类参考 | 单独插头、低 SOC、离网口开启、整机休眠与装扩展包的读数要分开 |
| [storage-usable.csv](storage-usable.csv) | 18 款有单机并网放电量，20 款取同品牌参考，10 款取同类参考。另有 21 项电池端可用容量 | 备电插座、部分 SOC 窗口、宣传寿命和往返效率都不能直接当成可用容量 |
| [storage-aging.csv](storage-aging.csv) | 75 款有年限线索，18 款有容量下限，其中 14 款给出吞吐量门槛，2 款给出循环门槛。仅 1 款有带时间和循环次数的现场 SOH 快照 | 质保下限、规格寿命与实测健康度分别入列，不能互相代替 |

## 覆盖范围和计算方法

- 从 [lab-catalog.json](../../src/lab-catalog.json) 取 107 条 batteries 和两个整套 systems 参考项，从 [lab-advanced.json](../../src/lab-advanced.json) 取 9 条试验设备。另设两个仅用于盘点的 Windows 键 `luna2000-2mwh-2h1` 和 `hit-unassigned`。后者代表 10 kWh 但电池没有定型的 HIT 组合，不是新增设备 ID。
- 每表 120 行。仅 48 个 `plug_in` 设备进入同类参考组。旧 DC 耦合机、扩展模块、机架或高压系统、工商业设备及未定型组合共 72 行，均不套用此组数值。Huawei 的三个工商业柜即便在设备目录中标为 AC，也不混入插电式设备。扩展包不再算一台逆变器的待机或放电。
- 同一设备优先用适用模式的测量。功率档和重复试验先在同一来源内取平均，再对可比的来源均值等权平均。不同端口或状态不能直接混合。再以每个独立型号一票计算同品牌均值，至少两款直接样本。若无满足条件的品牌组，才使用全部已测的同类均值。无同口径样本的项目不填数，不把其他设备的担保承诺转过来。
- `*_basis` 中 `measured`、`brand_mean`、`class_mean` 分别表示同款实测、品牌均值、同类均值。`*_ids` 按竖线列出实际贡献型号，`*_n` 是型号数。`not_transferable` 不适用插电式均值，`pending` 待核。空白是缺值，显式数字 0 才是观测零值。算术使用未舍入的输入，最后才舍入，分项合计可能相差 0.01 W。
- [lab-evidence.json](../../src/lab-evidence.json) 用于建立线索，按原报道复核测试对象、端口、负载与时间。表中 `sources` 与下面的索引对应，按出现次序解读 `conditions`。平均值需沿 `*_ids` 回查对应实测行。来源单独说明观测读数，不表示作者认可本表的筛选或统计。目录已有的可用容量保留原始手册链接，未逐份重新认证。

## 待机功耗

`grid_idle_w` 是电网输入，`battery_idle_w` 是内部电池供能。后者可来自电量或 SOC 下降换算，精度受容量、电芯温度和 SOC 报告粒度影响。`grid_at_reserve_w` 是储备电量附近的插头读数。`meter_unsplit_w` 是测量者未拆成两路的结果，实际模式在备注中。`eps_grid_w` 和 `eps_battery_w` 对应启用离网口的特殊状态，`manual_self_use_w` 是厂家自耗规格。

只有同一配置下同时交代电网与电池两路的试验才计算 `pair_total_w = pair_grid_w + pair_battery_w`。采用同一来源整组读数，避免把一份测评的电网读数与另一份的电芯损耗拼起来。Hyper 2000 + AB2000 例外使用试验给出的日掉电区间中点 110 Wh ÷ 24 h。分路参考组内 Zendure 7 款平均 4.01 W，Hoymiles 2 款平均 5.95 W，所有 10 款平均 4.96 W。该组受 Zendure 样本占比影响很大。

**分路均值只作参考。** 仅测插头的机型仍保留原读数。如果原读数比配对参考总量还高，应保留原读数作相应测点的下界，不能以较小的参考值覆盖。若有同型号同模式完整实测，应优先采用。不要把参考值与局部观测再相加。

- 例一，SolarFlow 2400 Pro 唤醒待机时从电网取 0.74 W，内部另取 2.90 W。若整整 10 h 在该状态，电表记 7.4 Wh，电池侧扣 29 Wh。开机充放电期间，实测转换效率里已经包含该时刻的开销，不再加全年恒定待机。
- 例二，Solarbank 4 Pro 加 BP5000 共 10.048 kWh，每 6 h 14 min 掉 1% 约为 16 W，另有电网 1 W。不能直接外推到无扩展包的单机。Max AC 的 2.64 W + 29 W 是开启离网口时的结果。
- 例三，PV&E 对 SunEnergyXT 500 PRO 修订了视频原测。固件 9.1.3 的静息读数为整机 8 W，取电点在电网或电池之间切换。原固件夜间 23 W 和白天 PV 运行 35 W 不代表新版普通待机。同篇还给出 10→100→10% 的 76% 往返结果，留作后续核对，未修改基准。

## 可用电量

`usable_wh` 是厂家、集成商或目录列出的电池可用能量，`usable_basis` 区分出处。原目录和两个参考系统共 18 项，另补 SunEnergyXT 500 和 500 PRO 每台 4800 Wh，以及 Eguana Enduro 资料明确写明的 US5000C 4560 Wh。后者与 4800 Wh × 95% 一致。SunEnergyXT 对照表第三个机型是 500 PRO AC Core，不把它当 B500 的容量资料。

`grid_source_means_wh` 保留每份入选报告的均值，`grid_measured_wh` 为这些均值的平均。`grid_share_pct = 100 × grid_measured_wh / nominal_wh`。跨设备只平均比例，再乘各自标称容量得到 `grid_equivalent_wh`。放电端已包含保留电量和单程损耗，**只用于校验“可用电量 × 单程放电效率”**。不可再乘往返效率或重复扣相同 SOC 预留。不要从单个观测反推唯一的直流可用容量或单程效率。

| 组别 | 并网实测型号数 | AC 到户量 / 标称量 |
|---|---:|---:|
| Anker SOLIX | 4 | 88.145% |
| EcoFlow | 2 | 90.497% |
| Zendure | 5 | 90.485% |
| Hoymiles | 3 | 87.318% |
| Marstek | 3 | 87.311% |
| Solakon | 1 | 83.412% |
| 全部插电式 | 18 | 88.517% |

`baseline_ac_share_pct` 与 `baseline_basis` 原样保留既有 107 款的基准列。新版并网表与基准不同的主要原因如下。

- T15 的 4740 Wh、T17 的 3500 Wh 来自备电插座接暖风机。分别移到 Solarbank 4 Pro 与 HiBattery 4020 X 的 `backup_only_wh`，并网样本换回 T14/T35 和 T16。T35 是 800 W 下的最大可用量，保留其负载信息。不同底电与负载导致的小幅差异不应解读为优劣。
- T71 的 Shelly 电表测了三个 10→100→10% 周期，加入 500 W 一档后，(6940 + 7090 + 6930) / 3 = 6986.67 Wh。T44 的 1410 Wh 为单机电表读数，1520 Wh 只是按 SOC 算出的理论值。
- T42 的 1930 Wh 超出 1920 Wh 标称量，未硬截成 100%。T53 只量了 95→10% 的备电口 4100 Wh，未外推。缺明确端口或窗口的结果放在 `excluded_wh` 或备注中。T27 虽经多个电表复核，原文对时长取整后和给定功率相乘不能复现电量，使用时需关注该异常。
## 质保和长期实测

`period_basis` 分为厂家条款（terms）、条款镜像（terms_mirror）、产品规格（spec）、经销商（retailer）和待核。版本不符时以购入批次及销售地区为准。75 个年限中有 51 个来自厂家条款、4 个来自镜像、19 个来自规格、1 个来自经销商。另有 3 款只有规格线索，没有确定年限。产品保修与容量下限分开。

- `retention_pct`、`warranty_reference` 记录承诺的剩余比例和分母。分母可能是标称量（nominal）、设计能量（design）、每个包（pack）、SOH 或条款所称的能量（energy）。`unit_wh` 是相应单元，不是串并联后的系统总量。
- `limit` 区分仅时间、时间或吞吐量先到、时间或指定循环数先到。`throughput_mwh_per_unit` 按单元记录。`throughput_over_nominal` 为 MWh × 1,000,000 ÷ 单元 Wh 的量纲换算。若合同未界定吞吐量是放电、充电还是双向合计，不能据此推算满放次数。`limit_cycles` 与 `limit_dod_pct` 只写条款里明列的循环门槛及其深度。
- `earlier_*` 为同一条款中的前一档门槛，例如 SBR096 的 25.53 MWh 时 80%、40.32 MWh 时 60%。`extension_*` 为满足条件后的总年限和对应下限，不能把延长年限加到标准年限上。`spec_cycles`、`spec_eol_pct` 和 `spec_throughput_mwh` 仅作产品资料线索，所称大于或至少多少次见备注。
- 条款示例，SunEnergyXT 500 / 500 PRO / B500 自 2026-10-31 起的德国版第 2.2 款规定每台 5024 Wh × 8000 = 40.192 MWh，容量下限为标称量的 70%，即 3516.8 Wh。对起始可用 4800 Wh 的两款主机，这相当于可用量的 73.27%。不能直接对 4800 再乘 70%。年限和吞吐量取先到者，容量检测在 25±2 °C、0.2C 下按直流或 BMS 计量。
- Huawei 的 S0 在德国与瑞士用 13.17 MWh / 80%，6.9 kWh S1 用 28.84 MWh / 60%。多包系统应分别跟踪，不能把整机的累计吞吐量逐包扣一遍。HiOne 以 8040 Wh 设计量校对，保留目录的 8000 Wh，澳版参数未混入。
- 目前只有 US3000C 论坛记录同时给出时间、循环数和 SOH。2 年、319 次、97% 是 4 台并联系统的一次 BMS 读数，不能区分日历老化、循环老化和测量偏差，也不是 4 个独立样本。Solarbank 2 Pro 双扩展套装只有 15 个月后的交流端读数。SunEnergyXT 500 PRO 论坛的月度充放 152.59 / 138.03 kWh 缺起止 SOC 和计量边界，未用作 SOH 或受控往返实测。
- `soh_basis` 仅描述长期观测。没有足够的同款跨期同工况样本，品牌和同类的实测衰减均值都留空。用 10 年产品保修或 6000 次寿命宣传值直接填入 SOH 会把合同和物理退化混在一起。将来校准时至少需同设备的初始与复测容量、日期、累计放电能量、温度和 SOC 范围。质保只能提供一个边界，不足以独立确定日历和循环损失的权重，不能把全部允许损失在两项各扣一次。

## 复核办法

以 UTF-8 逗号分隔文件读取，按 id 联接。检查每表 120 个唯一键、目录 107 个键和原基准的逐行对应。对所有参考行按 `*_ids` 重算，贡献型号必须是同类直接样本。品牌均值至少两个同品牌型号。检查并网电量不高于标称，备电及异常样本不进并网平均。按 `sources` 拆分来源键并查下表。正文和三份 CSV 未覆盖的型号或工作状态仍待确认。

## 原始测评和实测

日期为原文测试、发布或更新日。T 编号对应本次抽取清单，链接是定位依据，不依赖外部数组排序。T70 的原始线索挂在 `venusdinv`，正文测量对象为整套 Venus D。

| 键 | 日期 | 出处和测试对象 |
|---|---|---|
| T0 | 2026-08-15 | [EnergieMagazin · Anker SOLIX Solarbank 3 E2700 Pro (A17C5)](<https://www.energiemagazin.com/anker-solix-solarbank-3-pro-e2700-balkonkraftwerk-speicher-test/>) |
| T2 | 2025-05-07 | [SMARTzone · Anker SOLIX Solarbank 3 E2700 Pro (A17C5)](<https://www.smartzone.de/anker-solarbank-3-pro-im-test/>) |
| T3 | 2026-12-11 | [SMARTzone · Zendure SolarFlow 4000 Mix Pro (ZDA2501)](<https://www.smartzone.de/zendure-solarflow-4000-mix-pro-test/>) |
| T4 | 2026-08-29 | [Energienerds · Zendure SolarFlow 4000 Mix Pro (ZDA2501)](<https://energienerds.nl/index.php/2026/08/29/zendure-solarflow-4000-mix-pro-review>) |
| T6 | 2026-07-27 | [Energienerds · EcoFlow STREAM AC 5000](<https://energienerds.nl/index.php/2026/07/27/ecoflow-stream-ac-5000-review>) |
| T7 | 2026-02-10 | [Energienerds · Zendure SolarFlow 2400 AC+ (ZDSF2400AC+)](<https://energienerds.nl/index.php/2026/02/10/zendure-solarflow-2400-ac-review-de-ultieme-ac-stekkerbatterij-voor-salderingsvrij-zelfverbruik>) |
| T8 | 2026-05-16 | [Energienerds · Anker SOLIX Solarbank Max AC (A17E2)](<https://energienerds.nl/index.php/2026/05/16/anker-solix-solarbank-max-ac-review>) |
| T12 | 2026-02-19 | [Energienerds · Zendure SolarFlow 2400 Pro (ZDSF2400P)](<https://energienerds.de/zendure-solarflow-2400-pro-test/>) |
| T13 | 2026-03-21 | [SMARTzone · Zendure SolarFlow 2400 Pro (ZDSF2400P)](<https://www.smartzone.de/zendure-solarflow-2400-pro-im-test-das-laeuft-und-laeuft-und-laeuft/>) |
| T14 | 2026-06-24 | [SMARTzone · Anker SOLIX Solarbank 4 E5000 Pro (AE103)](<https://www.smartzone.de/anker-solarbank-4-pro-test/>) |
| T15 | 2026-06-09 | [COMPUTER BILD · Anker SOLIX Solarbank 4 E5000 Pro (AE103)](<https://www.computerbild.de/artikel/Tests-Energie-Anker-Solarbank-4-Pro-Test-40996219.html>) |
| T16 | 2026-07-22 | [SMARTzone · Hoymiles HiBattery 4020 X (HB-4020-X)](<https://www.smartzone.de/hoymiles-hibattery-4020x-im-test/>) |
| T17 | 2026-11-09 | [COMPUTER BILD · Hoymiles HiBattery 4020 X (HB-4020-X)](<https://www.computerbild.de/artikel/Tests-Energie-Hoymiles-HiBattery-4020-X-Dieser-Balkonkraftwerk-Speicher-ueberrascht-im-Test-f0d91a2-41140997.html>) |
| T18 | 2026-01-13 | [SMARTzone · Zendure SolarFlow 800 Plus (ZDSF800PLS)](<https://www.smartzone.de/zendure-solarflow-800-plus-test/>) |
| T19 | 2025-10-23 | [SMARTzone · Marstek VENUS E 3.0](<https://www.smartzone.de/marstek-venus-e-3-0-im-test-speicher-fuer-balkonkraftwerke-und-mehr/>) |
| T20 | 2025-03-06 | [SMARTzone · Anker SOLIX Solarbank 2 E1600 AC (A17C2)](<https://www.smartzone.de/anker-solarbank-2-ac-im-test-das-neue-speichersystem-mit-direkter-netzkoppelung/>) |
| T21 | 2025-12-15 | [SMARTzone · Hoymiles HiBattery 1920 AC (HB-1920-AC-SV)](<https://www.smartzone.de/hoymiles-hibattery-1920-ac-im-test-kleiner-speicher-ganz-gross/>) |
| T22 | 2026-01-16 | [Energienerds · Hoymiles HiBattery 1920 AC (HB-1920-AC-SV)](<https://energienerds.nl/index.php/2026/01/16/hoymiles-hibattery-1920-ac-de-ultieme-alleskunner>) |
| T23 | 2025-09-02 | [SMARTzone · EcoFlow STREAM Ultra X](<https://www.smartzone.de/ecoflow-stream-ultra-x-im-test-xxl-speicher-fuer-balkonkraftwerke/>) |
| T24 | 2025-11-21 | [Energienerds · EcoFlow STREAM Ultra X](<https://energienerds.nl/index.php/2025/11/21/review-ecoflow-stream-ultra-x-hybride-stekkerbatterij-voor-slimme-zelfconsumptie>) |
| T25 | 2026-11-17 | [SMARTzone · EcoFlow STREAM 5000](<https://www.smartzone.de/ecoflow-stream-5000-test/>) |
| T26 | 2024-09-09 | [SMARTzone · Hoymiles MicroStorage MS-A2](<https://www.smartzone.de/hoymiles-ms-a2-speicher-test/>) |
| T27 | 2024-06-19 | [SMARTzone · Zendure Hyper 2000 + AB2000](<https://www.smartzone.de/zendure-hyper-2000-speichersystem-im-test-der-name-ist-programm/>) |
| T28 | 2026-12-26 | [COMPUTER BILD · Anker SOLIX Solarbank Max (AE111)](<https://www.computerbild.de/artikel/Tests-Energie-Balkonkraftwerk-Speicher-Anker-Solarbank-Max-Test-42518987.html>) |
| T35 | 2026-08-21 | [CHIP · Anker SOLIX Solarbank 4 E5000 Pro (AE103)](<https://www.chip.de/test-kaufberatung/haushalt-garten/anker-solix-solarbank-4-pro-im-test_004767d5-281c-4986-8db8-764d3aba7ea2.html>) |
| T36 | 2026-08-28 | [CHIP · Zendure SolarFlow 2400 Pro (ZDSF2400P)](<https://www.chip.de/test-kaufberatung/haushalt-garten/zendure-solarflow-2400-pro-im-test_4acfcba5-4a5c-453f-a7fb-32f4f27fec0c.html>) |
| T37 | 2026-08-21 | [CHIP · EcoFlow STREAM Ultra](<https://www.chip.de/test-kaufberatung/haushalt-garten/ecoflow-stream-ultra-im-test_c0401fc9-5c76-41b5-9f5e-27e785a74e20.html>) |
| T38 | 2026-11-19 | [CHIP · EcoFlow STREAM 5000](<https://www.chip.de/test-kaufberatung/haushalt-garten/ecoflow-stream-5000-im-test_8402f043-3dd1-4391-96ef-b9d7710787ad.html>) |
| T40 | 2026-10-31 | [Energienerds · Anker SOLIX Solarbank 4 E5000 Pro (AE103)](<https://energienerds.de/anker-solix-solarbank-4-e5000-pro-test/>) |
| T42 | 2025-06-07 | [SMARTzone · Zendure SolarFlow 800 Pro (ZDSF800P)](<https://www.smartzone.de/zendure-solarflow-800-pro-im-test-das-zenki-speichersystem/>) |
| T43 | 2025-11-06 | [Energienerds · Marstek VENUS E 3.0](<https://energienerds.nl/index.php/2025/11/06/review-stekkerbatterij-marstek-venus-e-3-0-ac-thuisbatterij>) |
| T44 | 2025-04-04 | [EnergieMagazin · Anker SOLIX Solarbank 2 E1600 Pro (A17C1)](<https://www.energiemagazin.com/anker-solix-solarbank-2-pro-plus-balkonkraftwerk-speicher/>) |
| T45 | 2025-09-11 | [SMARTzone · Marstek JUPITER C Plus (MST-HIE2.5-0800)](<https://www.smartzone.de/marstek-jupiter-c-plus-im-test-budget-speicher-ohne-kompromisse/>) |
| T48 | 2026-02-13 | [Energienerds · Zendure SolarFlow 1600 AC+](<https://energienerds.nl/index.php/2026/02/13/zendure-solarflow-1600-ac-plus-review-2026>) |
| T50 | 2026-08-27 | [Energienerds · Zendure SolarFlow 3000 Mix AC+ (ZDA2601)](<https://energienerds.nl/index.php/2026/08/27/review-zendure-solarflow-3000-mix-ac>) |
| T51 | 2026-05-08 | [Energienerds · Zendure SolarFlow 4000 Mix AC+ (ZDA2502)](<https://energienerds.nl/index.php/2026/05/08/zendure-solarflow-mix-review>) |
| T53 | 2026-04-15 | [COMPUTER BILD · SunEnergyXT 500](<https://www.computerbild.de/artikel/Tests-Energie-SunEnergyXT-500-Test-40853375.html>) |
| T69 | 2025-09-24 | [Energienerds · Marstek VENUS D (MST-HI-2200)](<https://energienerds.nl/index.php/2025/09/24/marstek-venus-d-hybride-stekkerbatterij-review>) |
| T70 | 2025-12-10 | [SMARTzone · Marstek VENUS D (MST-HI-2200)](<https://www.smartzone.de/marstek-venus-d-im-test/>) |
| T71 | 2026-09-28 | [Olaf Marzocchi · Zendure SolarFlow 3000 Mix AC+ (ZDA2601)](<https://marzocchi.net/wp/2026/09/zendure-solarflow-3000-ac-efficiency-measurements-and-tips/>) |
| T74 | 2026-10-17 | [EnergieMagazin · Solakon ONE](<https://www.energiemagazin.com/solakon-one-balkonkraftwerk-speicher-test/>) |
| T75 | 2026-06-29 | [Techtest · Solakon ONE](<https://techtest.org/solakon-one-im-test-balkonkraftwerk-ac-speicher-off-grid-in-einem-geraet-mit-effizienz-messungen/>) |
| T78 | 2026-08-13 | [EnergieMagazin · Maxxisun Maxxicharge 5.0 V2 + CCU V2 2300 W](<https://www.energiemagazin.com/maxxisun-maxxicharge-balkonkraftwerk-speicher-test/>) |

## 厂家条款、规格、补充测评与用户记录

未列发布日期的网页按本轮核对日期识别。文件路径包含的上传月份不等于文件版次。视频只能核到说明时，未把片名或摘要当成可读的仪表记录。

| 键 | 生效、版本或发布日 | 出处和定位 |
|---|---|---|
| AN | 日期待确认 | [Anker 德国 §4.3，PN 与保修期限](<https://www.ankersolix.com/de/balkonkraftwerk_rueckgaberichtlinien>) |
| AN3 | 日期待确认 | [Anker Solarbank 3，电池寿命](<https://www.ankersolix.com/de/balkonkraftwerk-mit-speicher/solarbank3-a17c5>) |
| AN4 | 日期待确认 | [Anker Solarbank 4，电池寿命与 IP 防护](<https://www.ankersolix.com/de/balkonkraftwerk-mit-speicher/solarbank4-ae103>) |
| ANM | 日期待确认 | [Anker Max AC，寿命宣传值](<https://www.ankersolix.com/de/balkonkraftwerk-mit-speicher/solarbank-max-a17e2>) |
| ANBP27 | 日期待确认 | [Anker BP2700，规格](<https://www.ankersolix.com/de/products/a17c53z1-85sr?variant=57477550997853>) |
| ANBP50 | 日期待确认 | [Anker BP5000，规格](<https://www.ankersolix.com/de/products/ae1033z1-85>) |
| EC5 | 日期待确认 | [EcoFlow STREAM 5000，Vergleich 对照表](<https://de.ecoflow.com/products/stream-series-solar-battery?variant=57977232982397>) |
| EC | 日期待确认 | [EcoFlow 德国，STREAM 保修行](<https://de.ecoflow.com/pages/warranty-policy>) |
| ZD | 日期待确认 | [Zendure 保修表，EU 和瑞士新品](<https://www.zendure.de/pages/garantiebestimmungen>) |
| ZD16 | 日期待确认 | [Zendure 1600 AC+ 产品页](<https://www.zendure.de/products/zendure-solarflow-1600-ac>) |
| ZD24 | 日期待确认 | [Zendure 2400 Pro，AB3000L 电池规格](<https://www.zendure.de/products/zendure-solarflow-2400-pro?variant=56475797946746>) |
| ZD82 | 日期待确认 | [Zendure 800 Pro 2，AB2000L 电池规格](<https://www.zendure.de/products/zendure-solarflow-800-pro-2?variant=56707538026874>) |
| HM4 | 日期待确认 | [Hoymiles 4020 X 和 S，规格页](<https://www.hoymiles.com/uploadfile/1/202606/95d670b3a3.pdf#page=2>) |
| HM4A | 日期待确认 | [Hoymiles 4020 AC，规格页](<https://w3oss.hoymiles.com/uploadfile/1/202610/287c58a5c3.pdf#page=2>) |
| HM19 | 日期待确认 | [Hoymiles 1920 AC，德文 REV1，第 2 页](<https://cdn.shopify.com/s/files/1/0798/3818/3654/files/Datasheet_HB-1920-AC-SV_Global_DE_REV1_d1b27363-ecc6-4892-86de-6cff25042483.pdf?v=1792743684#page=2>) |
| SXT | 日期待确认 | [SunEnergyXT 500 系列，Nutzbare Kapazität 表和 FAQ](<https://www.sunenergyxt.com/details-500-series>) |
| SXG | 2026-10-31 | [SunEnergyXT 500 系列，第 1.2、2.2、3.1 款](<https://sunenergyxt.com/garantie>) |
| MJ | 日期待确认 | [Marstek Jupiter C Plus 产品页](<https://de.marstekenergy.com/products/jupiter-c-plus?variant=67904562921650>) |
| MJE | 日期待确认 | [Marstek Jupiter C Plus 电池规格](<https://de.marstekenergy.com/products/jupiter-c-plus-erweiterungsakku>) |
| MVA | 日期待确认 | [Marstek Venus A 产品页](<https://marstek.de/products/marstek-venus-a>) |
| MVE | 日期待确认 | [Marstek Venus E Gen 3 产品页](<https://de.marstekenergy.com/products/venus-e-gen-3-0?variant=67653153128626>) |
| MVD | 日期待确认 | [Marstek Venus D 产品页](<https://marstekenergy.com/de-de/products/marstek-venus-d>) |
| MVDE | 日期待确认 | [Marstek Venus D 扩展包产品页](<https://marstek.de/products/marstek-venus-d-erweiterungsakku>) |
| HU | 2026-11-23 | [Huawei 欧洲 V1.2，第 5–6、9–11 页，附录 3](<https://solar.huawei.com/dam/asset/view/0037bf38d384473ea477e3ebf9c8f6df.pdf#page=10>) |
| PY | 日期待确认 | [Pylontech 欧洲 US 系列条款镜像，第 2–3、定义及延长保修条款](<https://wallboxcenter.de/wp-content/uploads/2023/03/Pylontech-Batteriespeicher-Garantiebestimmungen.pdf#page=4>) |
| US5 | 日期待确认 | [Eguana Enduro 集成商资料，电池 US5000C 的可用容量](<https://eguanatech.com/_resources/pdf/enduro-data-sheet-en.pdf?v=011712#page=1>) |
| DEG | 2026-01-15 | [Deye SE-G5.1 Pro-B 德文 V1.0，技术页及脚注 3](<https://deye.com/wp-content/uploads/2026/01/deye-se-g5.1-pro-b-series_brochure-20260115v1.0-%E5%BE%B7%E8%AF%AD.pdf#page=2>) |
| DEB | 2026-04-14 | [Deye BOS-G Pro V1.0，第 2–3 页](<https://deye.com/wp-content/uploads/2026/04/deye-bos-g-pro-series_brochure-20260414v1.0.pdf#page=2>) |
| SG | 2021-10-01 | [Sungrow 德国适用 V2.5 历史版镜像，SBR096 双门槛](<https://www.solartraders.com/uploads/production/data_sheet/file/30691/SBR%20Battery%20module%20%283%2C2%20kWh%29%20WA%20EN.pdf?locale=de#page=3>) |
| SL | 2024-08-26 | [SolaX 欧洲德文 V1.5，第 3 款](<https://www.solaxpower.com/uploads/file/20240823/warranty-terms-and-conditions-eu-german-2024826.pdf#page=5>) |
| JA | 日期待确认 | [Jackery HomePower 2000 Ultra 德国产品页](<https://de.jackery.com/products/jackery-homepower-2000-ultra>) |
| AVM | 日期待确认 | [Avocado Orbit M，经销商资料，非合同](<https://www.melle-gallhoefer.de/produkte/speicher/kleinkraftwerk-speicher-orbit-m/p/1436512>) |
| CBE | 2025-10-28 | [Conow CBE2000 Pro 手册 01，第 15–16 页](<https://doc.entratek.de/Conow_CBE2000Pro_Benutzerhandbuch.pdf#page=12>) |
| CLY | 日期待确认 | [Conow Lyra 2500 Pro 规格第 2 页](<https://images.tuyaeu.com/conow/conow_lyra_2500_pro_datasheet_de.pdf>) |
| IND | 日期待确认 | [Indevolt 产品比较表，第一列](<https://de.indevolt.com/pages/product-comparison>) |
| SK | 日期待确认 | [Solakon ONE 官网产品页，寿命问答](<https://www.solakon.de/products/solakon-one>) |
| SKB | 2025-03-24 | [Solakon 所链 Fox ESS V1.0，第 1、5 款，B2B 限制](<https://www.solakon.de/cdn/shop/files/Herstellergarantie_Solakon_ONE.pdf?v=12302958591687920864>) |
| PVE | 9 月 27 日更新，年份未列 | [PV&E，500 PRO 复测，固件 9.1.3](<https://www.pvunde.de/post/getestet-sunenergyxt-500-pro>) |
| VF | 2026-05-12 | [PV&E 的 YouTube 原测，仅核到说明，读数取配套文字复测](<https://www.youtube.com/watch?v=9dI_jEl9n84>) |
| F2 | 2026-01-27 | [Photovoltaikforum #8986，Anker 2 Pro 双扩展套装](<https://www.photovoltaikforum.com/thread/228451-anker-solix-2-solarbank/?pageNo=899>) |
| FS | 2026-08-20 | [Photovoltaikforum #258，SunEnergyXT 500 PRO，30 日统计](<https://www.photovoltaikforum.com/thread/259619-sunenergyxt-500-pro/?pageNo=26>) |
| FP | 2025-12-04 | [Photovoltaikforum #846，4×US3000C 现场 SOH](<https://www.photovoltaikforum.com/thread/159233-pylontech-speicher-mit-solar-edge/?pageNo=85>) |
| MS | 日期待确认 | [Hoymiles MS-A2 欧版镜像，©2025，第 1.1–1.3 款](<https://assets.mikrowechselrichter.eu/hoymiles-ms-a2/de/garantiebedingungen-hoymiles-ms-a2.pdf#page=1>) |
| HM8 | 日期待确认 | [Hoymiles HiOne 欧洲版，第 2 款，©2026](<https://www.hoymiles.com/uploadfile/1/202602/1d306d175d.pdf#page=1>) |
| EET | 日期待确认 | [EET SolMate 3 产品保修，第 2 款](<https://www.eet.energy/app/uploads/2025/10/SM3-Warranty.pdf#page=1>) |
| INDG | 日期待确认 | [Indevolt 欧洲授权渠道产品类别条款](<https://www.indevolt.com/pages/warranty-terms>) |
