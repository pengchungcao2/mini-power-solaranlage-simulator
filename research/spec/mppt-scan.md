# 各设备的跟踪器是否做全程扫描

核对日期 2026-12-29。表：[mppt-scan.csv](mppt-scan.csv)，由 `generate-mppt-scan.py` 写成 `UE5/Source/Solarwerk/SolarPeakScanData.inl`，查表在 `SolarPeakScan.h`，`Build::spec()` 把结果放进 `ArraySpec::peakScan`。状态：未经 UE 编译，未在引擎里看过。

## 为什么要分

组件被挡住一部分时，旁路二极管把被挡的那组电池短接，功率—电压曲线上出现两个以上的峰。只会顺着爬坡的跟踪器停在开路电压一侧的那个峰上，被挡的那组电池拖住整块组件或整串；隔一段时间把整条曲线扫一遍的跟踪器能换到电压较低、功率较高的峰。遮挡组串模型（[shading-string.md](shading-string.md)）里这两种情况已经分开算，之前所有设备都按“会扫描”。

## 游戏里的取法

- 表里记三种：`none` 没有，`optional` 可以在应用或调试软件里打开，`always` 一直开着。目前没有一台查到是 `always`。
- 功能是可选项的，游戏按“已打开”算：有遮挡的屋顶，装的人会去打开它。出厂状态另记在表里（华为一位用户的机器出厂是关的）。
- “没有扫描”在模型里是每个时刻都停在高电压一侧的第一个峰，这是最坏的情况，见 shading-string.md 的“采用的简化”。真实设备早上启动时会从开路电压扫下来一次，所以对没有扫描的设备，这里偏悲观。
- 查不到的先按同品牌，再按同类。

## 查到的

| 设备 | 结论 | 依据 |
|---|---|---|
| Hoymiles HMS-…-WB（HiFlow），游戏里的 HMS-800-2WB、1600-4WB、2000-4WB | 可打开 | WB 系列说明书 5.3.1 的注：“When global MPPT is enabled, there will be short-term fluctuations in the data during global MPPT scanning”；HiFlow Pro 说明书有同一句；HF-800-WB 的一篇测评写明可以打开“全局 MPPT”，按固定间隔扫整条曲线。说明书和测评都没有给出间隔和出厂状态。 |
| Hoymiles 老的 HMS-1600-4T（不在游戏里） | 用户反映只有局部跟踪 | Akkudoktor 论坛两位用户，其中一位说厂家把固件从 1.00.27 升到 2.00.04 也没有变化。只是用户报告，没有厂家书面说法。 |
| Hoymiles HiBattery 4020 X / AC | 可打开（按品牌） | 本机没有说法；4020 AC 的组件仍接在配对的 Hoymiles 微逆上。 |
| Huawei SUN2000 MAP0 / MB0 | 可打开，间隔按分钟设 | Modbus 寄存器 42054“MPPT Multi-peak Scanning”，42055“MPPT Scanning Interval”（分钟）；一位用户的机器出厂是关着的。厂家手册里的默认间隔这次没有读到原文。 |
| HiT 混合逆变器 | 可打开（按同类） | 没查到说法。组串和混合逆变器这一类普遍带扫描（华为、SMA ShadeFix、Solis multi-peak scanning）。 |
| Anker Solarbank 3 Pro / 4 Pro / MAX | 没有（按同类） | 没查到 Anker 的说法，读到的说明和测评都没有提扫描。同类依据：Akkudoktor 论坛一位常驻用户说组件级逆变器通常没有全程扫描，也无法事后加上（2026-06-25）。Photovoltaikforum 有一个标题为“Anker Solix / verschattetes Paneel steckt den ganzen Tag bei max. 30W fest”的帖子，正文这次打不开，没有作为依据。 |
| Zendure SolarFlow 800 Pro 2 / 2400 Pro | 没有（按同类） | 没查到说法。 |
| EcoFlow STREAM Ultra / 5000 | 没有（按同类） | 说明书列了 4 路 MPPT、15–60 V，没有扫描或遮挡功能的条目。 |
| SunEnergyXT 500 / 500 PRO | 没有（按同类） | 没有细查。 |
| NEP BDM-600X | 没有（按同类） | 找到数据表，没有扫描条目。 |
| 对比台里自带组件输入的其它储能 | 没有（按同类） | 逐台都没有自己的说法。交流耦合的对比储能不接组件，按所配的逆变器算。 |

这张表里“按同类”的行最多，而且正好是店里主推的几款阳台储能。它们在有遮挡时会比 Hoymiles 微逆多损失一截，这是推断，不是实测。厂家若有书面说明或有人实测到扫描，把 csv 里那一行的 `scan` 改成 `optional` 或 `always`，重跑 `generate-mppt-scan.py` 即可。

## 没查到的

- 各款的扫描间隔（Hoymiles、Huawei 的默认值）。模型里扫描没有间隔，按每个时刻都在全局最大点算。
- Anker、Zendure、EcoFlow、SunEnergyXT、NEP 的厂家说法。
- Photovoltaikforum 的几个相关帖子这次都打不开。

## 优化器自己的耗电

Tigo TS4-A-O 的数据表（725 W 版和 700 W 版）只给最高效率 99.6 %、输入电压范围和电流，没有自耗一栏；Tigo 的常见问题页也没有。可用的只有 ZHAW 对另一家优化器的实测：约 18 W 时效率 95 %，98 W 时 99.5 %，折合固定损耗约 0.1–0.8 W。游戏取 0.5 W，记在待机表里（`ts4ao`，同类值）：装了优化器的组件在有输出时各扣 0.5 W，夜里不扣（优化器由组件供电）。不管它当时是在变换还是直通，这部分都扣。

## 机架式和高压电池的小负载效率

这类系统没有逐机的充放电测试记录，放电效率原先固定 95 %。现在和插电式用同一个办法：95 % 记在放电功率上限的四分之一处（插电式的测试下限 200 W 也是 800 W 机器的四分之一），其中扣掉待机表里的常开功耗，剩下的随功率变化。例如上限 5 kW、常开 17.8 W 的系统：1250 W 及以上 95 %，200 W 时约 89 %，50 W 时约 72 %。待机开关关掉时仍是固定 95 %。对比台里没有充放电测试记录、走通用模型的储能也是同一段代码，所以它们同样受影响：上限 800 W 的机器，200 W 以下开始下降，和有记录的插电式一致。`TestBenchTests` 里按固定效率核对存量的那一条因此改成：充电侧仍按固定效率精确核对，放电侧在有常开功耗时只要求电芯至少放出 `放电量 ÷ 效率`。

Sources:
- [Hoymiles HMS-1600/1800/2000-4WB User Manual](https://www.offgridtec.com/media/product_attachements/Hoymiles_HMS_4WB_User_Manual.pdf)
- [Hoymiles HiFlow Pro LV series manual](https://www.hoymiles.com/uploadfile/1/202607/b4a49b26c0.pdf)
- [Hoymiles HF-800-WB im Test, smartzone.de](https://www.smartzone.de/hoymiles-hf-800-wb-test/)
- [Akkudoktor Forum: Hoymiles HMS-1600-4T haben keine Globalen MPPT Scan](https://akkudoktor.net/t/hoymiles-hms-1600-4t-haben-keine-globalen-mppt-scan/38844)
- [Akkudoktor Forum: Globalscan für Modulwechselrichter](https://akkudoktor.net/t/globalscan-fuer-modulwechselrichter/39471)
- [Homey Community: MPPT scanning on Huawei SUN2000](https://community.homey.app/t/mppt-scanning-on-huawei-sun2000-modbus-42054-42055/157405)
- [EcoFlow STREAM Ultra & Pro Benutzerhandbuch](https://manuals.ecoflow.com/eu/product/stream-pro-and-ultra?lang=de_DE)
- [Tigo TS4-A-O (725 W) Data Sheet](https://ressupply.com/documents/tigo/TS4-A-O_(725W)_Data_Sheet.pdf)
- [Tigo TS4-A-O data sheet, Schrack](https://image.schrackcdn.com/datenblaetter/h_pvc00101-a_en.pdf)
- [Tigo FAQ Optimizers (TS4-O)](https://support.tigoenergy.com/hc/en-us/articles/35838437199507-FAQ-Optimizers-TS4-O)
