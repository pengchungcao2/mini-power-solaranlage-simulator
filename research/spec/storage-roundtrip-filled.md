# 充放电效率补全表

核对日期：2026-12-29。数据文件：`storage-roundtrip-filled.csv`，116 行：原表 `storage-roundtrip.csv` 的 107 行，加 9 个只出现在老化表里的 ID。口径不变：交流充入 1 kWh，交流能放出多少。

## 各依据的行数

| `basis` | 行数 | 说明 |
| --- | ---: | --- |
| `gemessen` | 26 | 原表 23 个，新增 Solakon ONE、Maxxicharge 5.0 V2、Hyper 2000 + AB2000 |
| `Markenmittel` | 14 | 原表 13 个，新增 Jackery HomePower 2000 Ultra |
| `Klassenmittel` | 8 | 原表 3 个（SunEnergyXT 500、500 PRO、Growatt AURA 5000），新增 5 个 |
| `Klassenmittel HTW 2025 bestätigt Modellwert` | 36 | 机架式高压电池，保留模型值 90.25 |
| `wie Hauptgerät` | 24 | 扩展包，随主机 |
| `DC-Pfad, offen` | 8 | 直流缓冲式，留空 |

## 抽查结果

用 Techtest.org 2026-11-30 的 8 款对比测试（800 W 输出，交流进、交流出）核对原表的实测值：

| ID | 原表 | Techtest 800 W | 差 |
| --- | ---: | ---: | ---: |
| sf1600acplus | 86.5 | 85.5 | −1.0 |
| sf2400acplus | 86.4 | 84.5 | −1.9 |
| venuse3 | 84.0 | 84.8 | +0.8 |

差值都在 2 个百分点以内，属于功率点和测试方法的正常差异，没有发现需要改的值。原表数字原样保留，对比值写在 `crosscheck_800w_pct` 列。

店主提到的 Solarbank Max 约 84%、Solarbank 3 和 4 七十几：表里是 Solarbank Max 84.2、Max AC 83.8、Solarbank 4 Pro 77.0、Solarbank 2 AC 78.4，Solarbank 3 Pro 是 81.3。Solarbank 3 Pro 这一项与店主印象不一致，本次没有找到更新的独立测试来改它。

## 需要留意的口径差异

- Maxxicharge 5.0 V2：Techtest 测的是 M-5.0 V2+，交流进交流出 78.1%。游戏实验室型号现用 85.2%，来源是 EnergieMagazin 的 DC 到 AC 800 W 路径。两个数字口径不同，不是互相矛盾；按本表的交流口径应取 78.1。
- STREAM 5000 的 65.1% 明显低于同品牌其他型号，原表来源未变，本次没有找到第二个测试。
- Jackery HomePower 2000 Ultra 用的是同品牌另一型号（SolarVault 3 Pro Max AC，80.1%）的单个实测，标为 `Markenmittel`。

## 留空或用均值的原因

- 机架式电池（Huawei LUNA、Growatt APX、Sungrow、Pylontech、Deye、SolaX、Felicity、Haier、Hoymiles 机架款）：没有型号级独立实测。HTW Berlin 2025 年检验的 22 套锂电系统平均电池效率 95.7%，平均电池到交流转换效率 95.7%，相乘约 91.6%，再计入充电路径后与模型值 90.25 相符，所以保留。
- 扩展包（24 行）没有自己的逆变路径，效率随主机。
- 直流缓冲式设备（Solarbank E1600、AIO 2400、Marstek B2500-D、五个 PV Hub 组合）接在微型逆变器前面，交流端效率取决于后接的逆变器；查到的测评都没有给出充放电实测，所以留空。
- SunEnergyXT 500 和 500 PRO 没有独立的交流进出实测。一篇对比测试只给了放电量（500 PRO 从 100% 到 5% 放出 4.52 kWh），不能换算成效率，保留类平均 82.0。
- 新增的 priwatt Avocado Orbit M、CONOW 两款、Indevolt、EET SolMate 3 没有实测，取原表 23 个实测插电式储能的平均 82.04。

来源：Techtest.org https://techtest.org/ac-batteriespeicher-effizienz-8-modelle-im-round-trip-test/ ；HTW Stromspeicher-Inspektion 2025 https://solar.htw-berlin.de/wp-content/uploads/HTW-Stromspeicher-Inspektion-2025.pdf ；其余沿用原表 `sources` 列。
