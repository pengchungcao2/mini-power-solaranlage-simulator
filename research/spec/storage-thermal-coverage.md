# 温度模型补充 · 已核对的 LFP 型号

2026-12-28 核对。本表只补充已确认使用磷酸铁锂（LiFePO₄，LFP）的型号。来源未明示发布日期的以核对日期和链接内版次识别。首 10 个 ID 已在储能效率表中，后 11 个 ID 为 8 款实验设备与 3 款旧式直流缓冲组合，内部校准数据不进入界面或客户报告。

| 设备 ID | 型号 | 运行温度范围 °C | 证据和限制 |
|---|---|---|---|
| `aura5000` | Growatt AURA 5000 AC，5024 Wh | −20～60 | 厂家 2026-09-30 说明电芯，手册工作范围，低温启动值不等于持续运行下限 [原文](<https://de.growatt.com/media/news/growatt-launcht-aura-5000%3A-intelligente-ac-speicherl%C3%B6sung-der-n%C3%A4chsten-generation>) [对照](<https://de.scribd.com/document/1050648625/AURA-5000-user-manual-20260123>) |
| `msa2` | Hoymiles MS-A2 | 充 0～55，放 −20～55 | 厂家数据表 Battery Information，保留低温禁充 [原文](<https://www.hoymiles.com/statics/1/hoymiles/picture/Datasheet-MS-A2_EU_EN_V202412.pdf#page=3>) |
| `jupiterc` / `jupitere` | Marstek Jupiter C / E，2560 / 5120 Wh | −20～55 | 手册 §6 与产品页规格镜像的上限分别为 55 和 60，采用两者交集 [原文](<https://pvundso.de/Doku/Marstek/Jupiter-C/USER_MANUAL_OF_JUPITER_ALL-IN-ONE_multiple_languages.pdf#page=23>) [对照](<https://priwatt.de/wordpress/wp-content/uploads/2025/04/Jupiter-C-E-DE.pdf#page=2>) |
| `jupitercplus` | Marstek Jupiter C Plus，2560 Wh | −20～60 | 厂家规格页 Akkutyp 与 Temperaturbereich [原文](<https://de.marstekenergy.com/products/jupiter-c-plus?variant=67904562921650>) |
| `venusa` | Marstek Venus A | −20～60 | 德国商品页 LFP 及使用范围 [原文](<https://marstek.de/products/marstek-venus-a>) |
| `venusc` | Marstek Venus C，MST-BIE2.5-2500 | −20～55 | C/E 用户手册镜像，铭牌和 Technical Specifications [原文](<https://swissbatt24.ch/media/pdf/1b/fa/48/Marstek-Venus-Manual-Multi.pdf#page=46>) |
| `venuse2` | Marstek Venus E 2.0，5120 Wh | −20～55 | V2 数据表镜像，技术参数 [原文](<https://manuals.plus/m/5a737b222081d9af916e0de66098292a34e9ac19159d64d7a473e4d9fef30023>) |
| `venuse3` | Marstek Venus E 3.0 | −20～55 | 厂家 Gen 3 产品页，Batterietyp、Betriebstemperatur [原文](<https://de.marstekenergy.com/products/venus-e-gen-3-0?variant=67653153128626>) |
| `venusd` | Marstek Venus D | −20～60 | 厂家规格页 Zellchemie 和 Einsatztemperatur，保留 T10 的低温充电点 [原文](<https://de.marstekenergy.com/products/venus-d>) |
| `hp2000ultra` | Jackery HomePower 2000 Ultra | −20～55 | 欧洲支持页，超过 45 °C 要求降功率 [原文](<https://helpcenter.eu.jackery.com/hc/de/articles/52683087160091-HomePower-2000-Ultra-Grundlegende-Informationen>) |
| `avocadoorbitm` | priwatt Avocado Orbit M | −20～55 | 手册 V1.0.0，2025-08-19，第 5–6 页 [原文](<https://api.priwatt.de/media/b4/ab/2c/1756284970/AvocadoOrbit_Bedienungsanleitung_DE_V1.0.0_20250819%20de.pdf>) |
| `conowcbe2000pro` | Conow CBE2000 Pro | 充 0～50，放 −20～55 | 手册 01，2025-10-28，第 15–16 页 [原文](<https://doc.entratek.de/Conow_CBE2000Pro_Benutzerhandbuch.pdf#page=12>) |
| `conowlyra2500pro` | Conow Lyra 2500 Pro | −20～55 | 厂家数据表第 2 页。没有把 CBE 的单独充电窗口套给 Lyra [原文](<https://images.tuyaeu.com/conow/conow_lyra_2500_pro_datasheet_de.pdf>) |
| `indevolt3000pro` | Indevolt SolidFlex 3000 Hybrid Pro | −20～55 | 厂家标注半固态 LFP，使用同一基础化学体系。半固态独立效率曲线待核 [原文](<https://www.indevolt.com/products/indevolt-solidflex-3000-hybrid-pro-solar-power-system-with-semi-solid-lifepo-batteries>) [对照](<https://de.indevolt.com/pages/product-comparison>) |
| `solakonone` | Solakon ONE | −20～55 | 数据表镜像与厂家产品页。温度帮助页的内部芯片上限不当作室外气温 [原文](<https://bilder.obi.de/7a4fa3b5-cb64-4908-ae73-57b96f5f6a02/Solakon_ONE_Datenblatt.pdf#page=2>) [对照](<https://www.solakon.de/products/solakon-one>) [说明](<https://serviceportal.solakon.de/help/solakon-one/solakon-one-temperatur-und-grenzwerte-im-betrieb>) |
| `maxxicharge5v2` | Maxxisun MaxxiCharge 5.0 V2，5222.4 Wh | −20～55 | 原厂手册 §11.1 第 38 页，电池温度。CCU 另有电子器件温控 [原文](<https://maxxisun.de/wp-content/uploads/BA_MaxxiCharge_V2.0_DE.pdf#page=21>) |
| `solmate3` | EET SolMate 3，2560 Wh | −20～55 | 原厂德文 V1 技术数据及脚注 4，0～40 °C 为推荐范围，超过 40 °C 开始估算热降额 [原文](<https://www.eet.energy/app/uploads/2026/03/SM3-User-Manual-DE-V1.pdf#page=3>) |
| `sb1` | Anker Solarbank E1600 A17C0 | 充 0～55，放 −20～55 | 数据表镜像，早期 DC 缓冲，不套 Solarbank 3 的加热模型 [原文](<https://mysolarplant.de/wp-content/uploads/2024/05/Anker_SOLIX_Solarbank_Datenblatt.pdf#page=3>) |
| `pvhub1200` | Zendure Hub 1200 + AB1000 | 充 0～45，放 −20～45 | AB1000 原厂规格，960 Wh [原文](<https://www.zendure.de/products/zendure-solarflow-batterie>) |
| `pvhub2000` | Zendure Hub 2000 + AB2000 | 充 −20～55，放 −20～60 | AB2000 德国 FAQ，1920 Wh，不套用 AB2000X 参数 [原文](<https://www.zendure.de/products/zendure-solarflow-ab2000-batterie>) |

## 接入说明

- 在 `SolarStorageTemperature.inl` 中按 ID 明确加入上述型号。表内没有逐向分开的范围时，仅能确认设备运行环境，不能把它解读为电芯在整段温区均可满功率充电。设备支持加热但未核实功耗时，未另扣固定加热瓦数。
- 软降额沿用原有 LFP 通用假设，充电在 5～15 °C 从 30% 线性升至额定，放电在 0～10 °C 从 50% 升至额定。Venus D 沿用独立低温充电读数。温度效率乘数在 10～25 °C 从 0.97 线性升至 1.00，充放两端各取平方根。高温起点默认 35 °C，Jackery 为 45 °C，SolMate 3 为 40 °C，沿用上限降到 50% 的通用假设。这些中间点与斜率不代表逐款厂家实测。
- `SolarStorageCycle.h` 为缺少效率表记录的试验设备保留 `Profile.count == 0`。通过 `thermalOnly` 仅接入温度和边界，保持原有单程效率基准，关闭温度后恢复该基准。此字段只引用静态试验机型键，不写入存档。未知型号和高压设备没有新增推断。
- 建议宿主验证 MS-A2 在 −1 °C 停充但能放，CBE 在 51 °C 停充但能放，AB1000 在 46 °C 两路停机，AB2000 在 56 °C 停充但能放。切换温度开关后复核三类设备的基准效率、年度缓存和室内温度选择。
