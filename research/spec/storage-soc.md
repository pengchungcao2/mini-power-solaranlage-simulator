# 储能 SOC 窗口

> 本页保留 12 月 29 日的历史调查。1.014 的出厂值、实测停止点、模拟窗口及功率采用[新版储能核验表](storage-power.md)。

核对日期：2026-12-29。数据文件：`storage-soc.csv`，120 个 ID。运行和充电温度范围已在 `storage-thermal-coverage.md`，这里只补 SOC 设定和低温充电的启停条件。

## 依据等级

| `basis` | 行数 | 含义 |
| --- | ---: | --- |
| `measured` | 3 | 独立测评里观察到的放电下限 |
| `datasheet` | 1 | 厂家数据表 |
| `brand_statement` | 9 | 厂家或其支持渠道针对该型号的说法，经媒体转述 |
| `fallback_brand` | 33 | 同品牌说法套用到其他型号（Anker SOLIX、Zendure） |
| `fallback_class` | 74 | 没有找到，出厂保留电量按已知设备中最常见的 10% 填 |

## 查到的内容

- Anker SOLIX：放电下限原先只有 5% 和 10% 两档。App 3.19.0 起所有 Solarbank 可以自定义下限并新增充电上限，可设范围没有公布。Solarbank E1600 在测评中到约 15% 就停止放电。Solarbank 4 Pro 在一次独立放电测试里从 100% 放到 1%。
- Solarbank 3 Pro：加热膜约 80 W，有光伏输入且电芯低于 20 °C 时开，25 °C 关。Solarbank 4 Pro 有内置加热，启停阈值没有公布。
- EcoFlow STREAM：没有找到 SOC 设定范围。低温充电功能的启动温度：STREAM Ultra 和 AC Pro 为 5 °C 及以下，STREAM 5000、AC 5000 和扩展包为 10 °C 以下。
- Zendure：SolarFlow 2400 Pro 充电 0 到 55 °C、放电 −20 到 55 °C，自动自加热；厂家支持建议冬季最低 10%。AB1000 没有加热。
- Solakon ONE：最低电量可设 10% 到 40%，出厂 10%。
- SunEnergyXT 500 PRO：UPS 模式预设 5% 应急保留。

## 没有查到的

Marstek、Hoymiles、Huawei、Growatt、Maxxisun 以及其余机架式电池没有找到可设 SOC 范围和出厂默认值，全部是 `fallback_class`。`min_soc_pct` 和 `max_soc_pct` 在这些行留空，只填了 `default_reserve_pct`。
