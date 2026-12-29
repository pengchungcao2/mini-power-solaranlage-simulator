# 储能老化补全表（SOH）

核对日期：2026-12-29。数据文件：`storage-aging-filled.csv`，120 个 ID，与 `storage-aging.csv` 一一对应。生成脚本：`generate-aging-filled.py`（只读原表，不改原表）。

## 结论

- 没有找到任何一款店内在售或游戏常用插电式储能（Anker SOLIX、Zendure、Marstek、EcoFlow STREAM、Hoymiles、SunEnergyXT）的独立长期 SOH 实测。`basis = measured` 的行数是 0。
- 唯一的型号级现场读数仍是原表已有的 Pylontech US3000C 论坛个案：2 年、319 次循环、BMS 读数 97%，4 台并联，单次读数。它写在 `observed` 列，没有用来推算别的型号。
- 能追溯到条款的有 24 个 ID（`warranty`）；29 个 ID 用同品牌有条款型号的均值（`fallback_brand`）；67 个 ID 用全表品牌均值的平均（`fallback_chemistry`）。
- 9 个有条款品牌的日历衰减均值是每年 3.07 个百分点。独立现场研究（RWTH Aachen，21 套德国户用储能，最长 8 年）得到每年约 2 到 3 个百分点。两者相符，条款值落在现场范围的上沿，所以按条款列计算的年度报告略偏保守。

## 计算方法

每个 ID 给两条衰减率，游戏里取较差的一条，不叠加：

    SOH(第 n 年) = 100 − max(calendar_fade × n, cycle_fade × 累计等效满循环 / 100)

这和质保条款“年限或吞吐量先到为准”的写法一致。

- `calendar_fade_pct_per_year` = (100 − 期末保留比例) ÷ 质保年数。
- `cycle_fade_pct_per_100_cycles` = (100 − 终点容量) ÷ 循环数 × 100。循环数的取法按顺序：条款里的循环上限；条款里的吞吐量 ÷ 单包容量；厂家规格里的循环数和终点容量。
- 厂家只给循环数、不给终点容量时（如 Solarbank 4 Pro、STREAM 5000 的 10000 次），终点取本行的保留比例，`cycle_basis` 标为 `spec_cycles_with_…`。
- `field_typical_pct_per_year` 固定填 2.5，是现场研究范围的中点，只作对照，不参与上面的公式。接入时如果想用“预期值”而不是“条款下限”，可以把日历项换成这一列。

## 依据等级

| 列 | 取值 | 含义 |
| --- | --- | --- |
| `basis`（日历衰减） | `warranty` | 条款同时给出年数和期末容量 |
| | `fallback_brand` | 同品牌有条款型号的均值 |
| | `fallback_chemistry` | 9 个品牌条款均值的平均，3.069 |
| | `measured` | 独立长期实测，目前 0 行 |
| `cycle_basis` | `warranty` / `spec` | 条款 / 厂家规格 |
| | `spec_cycles_with_fallback_*` | 循环数来自规格，终点容量来自回退值 |
| | `fallback_brand` / `fallback_chemistry` | 品牌均值 / 全表均值 0.581 |
| `years_basis` | `terms` / `fallback_*` | 质保年数来自条款，或按品牌常见值、10 年填 |

## 各品牌情况

| 品牌 | ID 数 | 日历衰减依据 | 说明 |
| --- | ---: | --- | --- |
| Huawei | 13 | 8 条款，5 品牌均值 | S0：10 年 80%，13.17 MWh；S1：15 年 60%，28.84 MWh。均值 2.33 |
| Growatt | 6 | 4 条款，2 品牌均值 | APX 的 10 年 70% 来自澳大利亚版质保文件，欧洲版待核 |
| SunEnergyXT | 3 | 3 条款 | 10 年 70%，40.192 MWh |
| Hoymiles | 10 | 2 条款，8 品牌均值 | MS-A2 和 HiOne 有条款；HiBattery 只有规格循环数 |
| Marstek | 12 | 2 条款，10 品牌均值 | Venus E 的 10 年 70% 是媒体转述，非条款原文 |
| Pylontech | 3 | 2 条款，1 品牌均值 | 7 年 70%，均值 4.29 |
| Sungrow、SolaX、EET | 1、4、1 | 条款，SolaX 另有 3 个品牌均值 | |
| Anker SOLIX | 12 | 全部全表均值 | 条款只写 10 年，没有容量下限。循环项有规格：E1600 6000 次至 80%，Solarbank 3 Pro 6000 次至 70% |
| Zendure | 26 | 全部全表均值 | 条款只写 10 年或 12 年，没有容量、循环或吞吐限制。循环项只有 AB1000 的 3000 次约 80% |
| EcoFlow | 6 | 全部全表均值 | STREAM 条款只写 10 年。STREAM AC Pro 数据表：6000 次至 70% |
| Felicity、Deye、Haier、CONOW、Jackery、priwatt、Indevolt、Solakon、Maxxisun | 10、4、2、2、1、1、1、1、1 | 全部全表均值 | 没有找到容量承诺；Felicity、Maxxisun、Haier 连质保文件也没找到 |

只有平均值、没有自己条款的品牌：Anker SOLIX、Zendure、EcoFlow、Felicity、Deye、Haier、CONOW、Jackery、priwatt、Indevolt、Solakon、Maxxisun。

## 证据强弱

- 强：Huawei、Sungrow、SolaX、Hoymiles MS-A2 / HiOne、SunEnergyXT、Pylontech、EET 的条款数字，原表已有来源键。
- 中：Growatt APX（地区镜像）、Marstek Venus E（媒体转述）、厂家规格里的循环数。
- 弱：所有回退值。同一品牌的循环均值有的只靠一两个型号，例如 Zendure 的 0.667 只来自 AB1000。
- 条款是厂家愿意赔付的下限，不是实测老化曲线。HTW Berlin 2026 年的储能检验统计了 20 家厂商，容量保证在初始容量的 60% 到 85% 之间，本表的条款值都落在这个区间内。

## 本次新增的来源

| 键 | 内容 | 链接 |
| --- | --- | --- |
| RWTH | 21 套户用储能多年现场测量，每年约 2 到 3 个百分点 | https://www.ess-news.com/2024/09/18/most-home-battery-storage-systems-meet-warranty-claims-new-research-finds/ |
| HTW26 | 储能检验 2026，容量保证范围 | https://solar.htw-berlin.de/publikationen/energy-storage-inspection-2026/ |
| ZD-W | Zendure 质保政策 | https://zendure.com/pages/warranty-policy |
| EC-W | EcoFlow 质保条款（经销商镜像） | https://www.offgridtec.com/media/product_attachements/EcoFlow_Garantiebestimmungen.pdf |
| EC-ACP-DS | STREAM AC Pro 数据表 | https://www.zajadacz.de/files/AZ/DB/90/9057006-datenblatt-stream-ac-pro.pdf |
| PVM-MST | Marstek Venus E 产品概览 | https://www.pv-magazine.de/produkte/marstek-ac-speicher-mit-schuko-anschluss-und-notstrom-funktion/ |
| GW-APX-AU | Growatt APX 质保文件（澳大利亚） | https://solarproof.com.au/datasheets/battery_datasheet_Growatt_APX_Battery_Warranty.pdf |
| CB-SB1 | ComputerBase：Solarbank E1600 测评 | https://computerbase.de/2023-08/anker-solix-solarbank-e1600-test-stromspeicher-mini-pv |
| CB-ZD | ComputerBase：Zendure SolarFlow 测评 | https://www.computerbase.de/2023-08/zendure-solarflow-test-stromspeicher-balkonkraftwerk/ |

其余来源键沿用 `storage-parameters.md`。

## 没有查到的

- Anker 德国质保页面、Marstek Venus E 说明书、Stiftung Warentest 的储能测评页面本次无法读取，没有据此填任何数字。
- Zenodo 上的 RWTH 原始数据没有下载核对，采用的是报道里的汇总值。
