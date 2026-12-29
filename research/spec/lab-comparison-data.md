# Anlagentest 与报告里用到的设备参数

核对日期：2026-12-29。生成脚本：`UE5/Tools/BuildStorageFacts.py`，输出 `UE5/Source/Solarwerk/SolarStorageFacts.inl`（120 个 ID）。界面和 PDF 都从这张表读数，表更新后重新运行脚本即可。

## 每一项从哪来、怎么算

| 项目 | 数据文件和列 | 计算 |
| --- | --- | --- |
| 储能老化（SOH） | `storage-aging-filled.csv`：`calendar_fade_pct_per_year`、`cycle_fade_pct_per_100_cycles` | 容量 = 100 % − max(年数 × 年衰减, 等效满循环 ÷ 100 × 循环衰减)，两项取较差的一项，不叠加。表外设备用 9 个有条款品牌的均值 3,069 和 0,581。 |
| 组件衰减 | `pv-degradation.csv` | 首年 1 %，之后每年 0,40（Jolywood、Ulica）、0,35（AIKO）、0,383（柔性组件，另外三款的平均）。 |
| 放电下限 | `storage-soc.csv`：`min_soc_pct`，没有就取 `default_reserve_pct` 里最小的数 | 只展示。比较和报告里的可用窗口仍是模型的 10 % 到 100 %。 |
| 充放电效率 | `SolarStorageData.inl`（Codex 的实测表）；没有记录的型号取 `storage-roundtrip-filled.csv` 的 `ac_roundtrip_filled_pct` | 单程效率是往返效率的平方根。 |
| 待机功率 | `storage-standby.csv`：型号自己的 `grid_idle_w`、`battery_idle_w`，没有就取 `pair_grid_w`、`pair_battery_w`（表里标为实测、品牌均值或类均值的行）；标为 `not_transferable` 的行留空 | 全年回放里，凡是既不充也不放的小时都计待机：电网侧按 `grid` 瓦数、电池侧按 `battery` 瓦数；电池空了以后两项都由电网承担。电网部分按当小时电价计费，电池部分按该行全年平均购电价计费。待机单独列出，不并入电费和节省金额。 |
| 待机造成的电量损耗 | 同上 | 每个待机日掉电 = 电池侧待机瓦数 × 24 h ÷ 标称容量。 |
| 温度影响 | `SolarStorageTemperature.inl`（Codex 的温度模型） | 表里显示当前这一小时的储能处温度、此刻的充电和放电功率上限、电芯效率、加热功率，以及 5 °C 和 −5 °C 时的充电功率。室内安装按 20 °C。 |
| 并网可用容量 | `storage-usable.csv`：`grid_share_pct`（实测、品牌均值或类均值） | 只展示。 |
| 动态电价 | `tariff/` 下的小时电价表，生成 `SolarTariffPrices.inl` | aWATTar HOURLY 和 Rheine，各带一列分时网费（§ 14a EnWG Modul 3）。三种策略：只存太阳能、固定时段网充、按日前电价滚动 36 小时规划。 |

依据等级写进了生成表的最后三列（老化、待机、交流往返）：1 型号自己的条款或测试，2 品牌均值，3 类均值。PDF 报告的“Berechnungsgrundlagen”一页按这三档写明来源；游戏界面只写数值和条件。

## Maxxicharge 5.0 V2 的两个效率

- 85,2 %：EnergieMagazin，光伏输入到交流输出，800 W。这是该机在比较里实际走的路径（光伏直充再放电），所以比较计算继续用它，界面标为“Speicherpfad”，不再标成交流往返。
- 78,1 %：Techtest 2026-11-30，M-5.0 V2+，交流进、交流出。写进参数表的“Rundlauf AC zu AC”一行。

两个数口径不同，各用在自己的路径上，不互相替换。该机没有网充功率记录，所以动态电价的两种网充策略对它不计算。

## 只有均值、没有本机测试的比较型号

Jackery HomePower 2000 Ultra 80,1 %（同品牌另一型号的实测）；priwatt Avocado Orbit M、CONOW CBE2000 Pro、CONOW Lyra 2500 Pro、Indevolt SolidFlex 3000 Hybrid Pro、EET SolMate 3 用 23 个实测插电式储能的平均 82,04 %。这些值是交流进出口径，用在光伏直充路径上略偏保守。

## 没有数的项

- 直流缓冲式设备（Solarbank E1600、PV Hub 组合等）没有交流往返效率，表里留空。
- 机架式和高压电池没有可套用的待机实测，待机两行留空，全年待机不计。
- 待机功率正在逐台核实，结果会写进 `standby-filled.csv`；届时把脚本的待机来源换成那张表。

## Wetterjahr: Fünfjahresmittel und Einzeljahr

Bilanz has a second page (click on the head line "TARIF 2025"): the year
2025 under aWATTar with the chosen charging strategy, once with every date
as the mean of 2021-2025 and once as a single year with bright and dull days
(`SolarDaySpread.h`). Lines: yield, own use (yield minus export), purchase,
saving; columns: five-year mean, single year, difference. The saving is the
cost of the same consumption (car included) bought from the grid alone,
`tariff::Year::gridOnlyEuro`, minus the bill of the row.

Both years come from one worker per column, `LabTariffs` in
`SolarTestBench.cpp`. The table of the first page follows the year the game
runs on; the other kind is calculated with `weather::spread::Own`, which
changes the choice for the calling thread only, so the live game never sees
it. One more replay per column, no more when the page is turned.

The report carries the same four lines under "Wetterjahr: Fünfjahresmittel
und Einzeljahr" on the page "Berechnungsgrundlagen" (solar only), on a
continuation sheet when the first one is full.

Flat roof, four modules, Solarbank 3 Pro, Munich, solar only
(`TariffPlanTests`): yield 1974.2 / 1881.0 kWh, own use 1841.0 / 1693.5 kWh,
purchase 1469.8 / 1610.0 kWh, saving 433.57 / 397.39 euro.
