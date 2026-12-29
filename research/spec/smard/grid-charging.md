# 2025 年网充对比

持续运行中打开 Solar-App 的 Speicher 页，点右下角「Netzladen vergleichen」或按 Enter。点三行中的任一行查看购电量、费用、网充量和循环数。中间按钮或 PageUp / PageDown 切换起止时间，± 或左右键调整一小时。时间段左闭右开，可跨午夜。按 Enter 返回。设备未核实网充能力时不显示比较入口。比较在原经济预测线程运行，不改变实况模式、存档、积分或账单。

## 同一户的一年

使用 GridChargingTests.cpp 的固定户型，慕尼黑平屋顶、4 × 480 Wp、Solarbank 3 Pro、默认家电和温度模型，无随机停电。2025 年 1 月 1 日从可动用电量 0 开始，全年连续计算。三组实际输入负荷均为 3,200.000 kWh，年末可动用电量均为 0。下表来自 Windows 回归的完整年度输出，差值按未舍入读数计算。

| 策略 | 光伏回收 kWh | 电网购电 kWh | 其中网充 kWh | 购电费 € | 比基线增购 kWh | 比基线节省 € | 等效循环 | 增加循环 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 只存光伏 | 1974.174 | 1461.765 | 0.000 | 166.125 | 0.000 | 0.000 | 187.291 | 0.000 |
| 定时 12–15 时 | 1951.293 | 1664.911 | 376.721 | 163.036 | 203.146 | 3.089 | 272.557 | 85.265 |
| 智能，逐日优化 | 1974.174 | 1529.595 | 255.975 | 155.573 | 67.830 | 10.552 | 269.922 | 82.631 |

[逐日账单和实际充放电时段](grid-days-2025.csv) 一共 365 行，时刻附当地时区。智能策略有 203 天净省钱，162 天保持只存光伏，0 天比基线贵。2025 年 1 月 2 日，三组购电费分别为 0.909855、0.937498、0.728065 欧元。当天定时多花 0.027643 欧元，智能节省 0.181790 欧元。全年节省按未舍入的日差额相加。

光伏发电条件相同。定时按用户选择执行，全年少回收 22.881 kWh，智能保留了基线全部光伏回收量。三组充放电损耗依次为 100.064、186.203 和 167.894 kWh。按 0.3797 €/kWh 固定价复核，定时多花 77.134 欧元，智能没有网充或额外循环，电费与基线相同。按同一组电价把总标称容量增至 8.064 kWh，三组全年购电费分别为 155.397、145.232、142.820 欧元，智能 211 天净省钱，154 天保持基线。

### 复核

用 Windows 原生测试工具链编译 `UE5/Tests/GridAudit.cpp`。输出按相同小时连续写入三种策略，带独立的充放电损耗、光伏来源、网充来源和电芯余额。验证器从 SMARD 原表按 UTC 顺序核对时间和电价，再从购电量重算电费。三条模拟逐小时守恒，智能每晚清空网充来源，午夜保留基线所有可用电量。可用 `--two-packs` 复查扩容。

```powershell
./GridAudit.exe > year.csv
node UE5/Tools/CheckGridYear.cjs year.csv days.csv
```

## 算法与口径

- 使用 [原始逐时表和来源记录](README.md)。Bundesnetzagentur | SMARD.de，DE/LU，2025 年，下载于 2026-12-28，[CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)。运行 `node UE5/Tools/BuildGridPrices.cjs --check` 可检查编入程序的整数欧分/MWh 表与 CSV 一致。缺行、重复 UTC、时区或金额格式错误均拒绝导入。全年 8,760 小时，均价 89.32 €/MWh，573 个负价小时。按 UTC 逐小时遍历，3 月 30 日当地跳过 02 时，10 月 26 日两次 02 时分别使用 3.19 和 2.02 €/MWh。
- 按带符号日前批发价除以 1000 得 €/kWh，购电费用保留负价。未叠加零售附加费、增值税、固定月费、上网收益或电池寿命成本。显示批发市场口径，零售换算待店主确认。正式分发前按原数据说明复核许可。
- 每小时按家电时段的重叠分钟数计算用电量。三组重放同一电动车充电负荷，不用家用储能供给电动车。定时在选定窗口内尽量充到上限，允许跨午夜，可能多花钱。
- 智能是以本地自然日为单位的历史回放。保留基线光伏优先的能流，在每天 18 点前买电，当晚 18–24 点抵扣基线仍需购入的家庭用电。只读该日已记录的剩余空间、负荷、设备限额与效率，不看次日数据，不执行滚动 24 小时预测。电池从年初连续运行，网充部分当天用完，其他电量照常跨日。
- 把每个可充时段的电价除以 AC 充电效率，得到每电芯千瓦时的成本。把每个可放时段的电价乘以 AC 放电效率，得到每电芯千瓦时的价值。按最低成本与最高价值配对，每次只分配充电上限、余下需求、充放之间各小时最小可用空间三者中的最小值。所有买入都早于放电，因此充电侧只有累计上限，放电侧只有剩余上限，分别取当前可行的最低成本和最高价值就能得到这一约束下的最优组合。收益相同优先晚充早放，收支相抵时不循环。
- 逐时重放候选方案，再核对完整日账单和日末电量。净节省不为正或电量对不上时，整天沿用基线能流。全年差额由逐日节省求和，和全年账单差交叉核对。这里衡量的是历史批发价下的增量网充收益，未优化基线的光伏放电顺序。

- 光伏优先，网充与光伏共享实际电池空间。两类电量分别记账，网充走 AC 往返效率，光伏走设备自身的 PV 或 AC 路径。按放电功率套用低负载档及常用档，不重复乘已交付比例。保留至少 10% 电量及更高的设备技术下限。等效循环为电芯侧充入和取出之和除以两倍标称容量。年度测试校验电量守恒、冷热路径和不改写实况。

## 网充数据依据

以下为 2026-12-28 查阅的厂家说明。只启用已核实的单主机组合，未知设备、多主机和高压系统暂不提供额外两项。采用电池允许充电功率和交流输入上限的较小值。插接机型不默认启用电工专线增容。光伏与交流并充时保守共享该输入预算。

| 游戏 ID | 限额 W | 厂家资料 |
|---|---:|---|
| sb3pro | 1200 | [Anker SOLIX 3 Pro，最大 AC 充电功率](https://www.ankersolix.com/de/balkonkraftwerk-mit-speicher/solarbank3-a17c5) |
| sb4pro | 2500 | [Anker SOLIX 4 Pro，AC 充电功率](https://www.ankersolix.com/de/products/ae103) |
| sbmax / sbmaxac | 3500 / 3000 | [MAX 插接](https://www.ankersolix.com/de/plug-in-solarspeicher/solarbank-max-ae111) 和 [MAX AC 出厂值](https://www.ankersolix.com/de/balkonkraftwerk-mit-speicher/solarbank-max-a17e2) |
| sf800pro2 | 1000 | [Zendure 800 Pro 2，AC 输入和分时充电](https://www.zendure.de/products/zendure-solarflow-800-pro-2?variant=56707538157946) |
| sf2400ac / sf2400acplus / sf2400pro | 2400 | [AC 输入](https://www.zendure.de/collections/solarflow/products/zendure-solarflow-2400-ac)、[AC+ 合并充电上限](https://www.zendure.de/collections/deutschland-0-mwst/products/zendure-solarflow-2400-ac-plus?variant=56475800174970)、[Pro 合并充电上限](https://www.zendure.de/products/zendure-solarflow-2400-pro) |
| sxt500 / sxt500pro | 2400 | [SunEnergyXT 500 系列，PV + AC 合计](https://sunenergyxt.com/details-500-series) |
| hb4020x / hb4020ac | 2000，扩容 2500 | Hoymiles [X 规格](https://www.hoymiles.com/uploadfile/1/202606/95d670b3a3.pdf) 与 [AC 手册](https://www.hoymiles.com/uploadfile/1/202605/a413dcc35f.pdf)，主机电池与并网输入限值 |
| streamultra | 1050 | [EcoFlow Ultra，AC Ladeeingang](https://de.ecoflow.com/products/ecoflow-stream-ultra-pro) |
| stream5000 / streamac5000 | 2500，扩容 3000 | [EcoFlow STREAM 5000](https://de.ecoflow.com/products/stream-series-solar-battery?variant=58493199581565) 及 [AC 5000](https://de.ecoflow.com/products/stream-ac-solar-battery)，主机与电池系统限值 |
