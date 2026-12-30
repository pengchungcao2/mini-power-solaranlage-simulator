# 1.011 机型比较的来源和口径

本次增补 10 个机型或明确的组合。设备键与 [机型表](../../UE5/Source/Solarwerk/SolarLabModels.h)、[光伏输入表](pv-inputs.csv)、[待机表](standby-filled.csv)和[储能效率表](storage-roundtrip.csv)对应。容量是名义电量。机壳按手册外包尺寸近似，组合机包括下方电池。价格和在售状态独立更新。

## 新增机型

### 店内款

- **hb1920ac**　Hoymiles HiBattery 1920 AC，HB-1920-AC-SV，1,920 Wh。[原厂手册第 33 页](https://www.hoymiles.com/uploadfile/1/202509/6d1bc9b95b.pdf#page=33)和[机型说明](https://www.hoymiles.com/de/products/hb-1920-ac-sv.html)区分电网接口、转供和电池本体。电池持续双向 1,000 VA，默认并网 800 W，离网连续 800 VA。旁通功率和离网 10 秒峰值均不计入电池持续放电。
- **venusd**　MARSTEK VENUS D，MST-HI-2200 加 1 块 MST-E2.5ST-D，2,560 Wh。[安装手册第 17–19 页](https://miniminipower.com/cdn/shop/files/Marstek_Venus_D_All-in-One_Balkonkraftwerk_mit_Speicher_Installationsanleitung_-_Englisch.pdf?v=13815923788456962331#page=17)给出 4 路追踪、光伏合计 4,000 W、交流输入 2,200 VA、输出 800 或 2,200 VA、备用连续 2,200 VA、峰值 2,500 VA 持续 60 秒。该机型 MPPT 工作范围 16–55 V，启动电压 22 V。[德国产品页](https://de.marstekenergy.com/products/venus-d)出现 2,500 W 和 25–55 V，模型按带完整型号的手册取值。标称循环次数和寿命估算见[老化表](storage-aging-filled.csv)，不作为质保承诺。
- **sf1600acplus**　Zendure SolarFlow 1600 AC+ 加 1 块 AB2000X。按[主机手册第 15 页](https://power2live.de/media/83/39/fc/1770897508/BDA_SolarFlow_1600_AC%2B.pdf?ts=1770897508#page=15)和[套装清单](https://www.akkuman.de/shop/Zendure-SolarFlow-1600-AC-AC-Speicher-fuer-Balkonkraftwerk-384-kWh-1x-AB2000X)，内置 1,920 Wh，扩展 1,920 Wh，合计 3,840 Wh。[厂商产品页](https://www.zendure.de/products/zendure-solarflow-1600-ac)区分默认输出 800 W、主机解限 1,400 W 和带扩展 1,600 W。比较表记录套装双向上限，待机另计扩展 BMS 同类估值 1.37 W。效率沿用主机试验结果，暂无该套装单独测量。[主机尺寸参考](https://www.laboutique-solaire.com/batteries-solaires/batterie-solarflow-1600ac-plus-zendure-plug-and-play.html)。
- **streammicro**　EcoFlow STREAM 800，EF-PS-800。[安全说明第 4 页](https://vendomnia.com/media/pdf/b5/af/18/EcoFlow-STREAM-Microinverter-Safety-Instructions_en-de-fr_V1-2.pdf#page=4)给出 800 W、2 路各 16 A、短路电流各 20 A、启动电压 20 V、MPPT 16–60 V、绝对上限 65 V，夜间自耗低于 60 mW。[原厂手册](https://manuals.ecoflow.com/eu/product/stream-microinverter?lang=de_DE)注明单输入限 430 W。规划校核保守取 60 V 工作上沿，单板只走一个输入。待机按上界估算。效率和参考日电量采用下文独立评测。

### 名人堂

- **sb2plus**　Anker SOLIX Solarbank 2 E1600 Plus，A17C3，1,600 Wh。[手册第 23 页](https://miniminipower.com/cdn/shop/files/anker-solix-solarbank-2-e1600-plus-a17c3-bedienungsanleitung-de-v1-2024-06-03.pdf?v=5694252473929080665#page=23)给出 2 路光伏合计 1,200 W、基础电池充电 800 W、放电及备用输出 1,000 W、并网输出 800 W。电网口只输出，未启用电网充电。未将扩展后的电池功率写到裸机。[原厂数据表第 3、7 页](https://www.e-tec.at/xstorage/1/Produktdatenbl%C3%A4tter/Anker-solix-solarbank-2-E1600-Pro_A17C1_A17C3-datasheeet-DE.pdf#page=7)同时覆盖 A17C1 和 A17C3，两者老化锚点为 6,000 次循环后容量 70%。
- **sf800pro**　Zendure SolarFlow 800 Pro，ZDSF800P，1,920 Wh。[手册第 3、13 页](https://miniminipower.com/cdn/shop/files/zendure-solarflow-800-pro-bedienungsanleitung-de-2025-04-03.pdf?v=15875533886616700007#page=3)给出光伏 4 × 660 W、电池本体充放各 1,440 W、电网充电与备用连续输出各 1,000 W、并网输出 800 W。手册的 14–55 V 是输入工作区间，未用作精确 MPPT 区间。接入时分别核对开路电压和短路电流。
- **venusa**　MARSTEK VENUS A 裸机，2,120 Wh。[数据表第 2 页](https://miniminipower.com/cdn/shop/files/Marstek_Venus_A_Datenblatt_-_Englisch.pdf?v=10056556746329215492#page=2)和[机型页](https://miniminipower.com/products/marstek-venus-a-all-in-one-balkonkraftwerk-speicher)给出 4 路、光伏合计 2,400 W、MPPT 16–60 V、交流双向 1,200 W。A 和 D 的直流电池充电未取得独立上限，沿用模型每小时 0.5 倍容量的估值，分别为 1,060 W 和 1,280 W。
- **venuse3**　MARSTEK VENUS E 3.0，5,120 Wh 交流储能。[安装手册第 31 页](https://docs.sunlight-group.com/media/marstek/installatiehandleiding-marstek-venus-e-v30.pdf#page=31)区分默认并网 800 W、可配置上限 2,500 W、交流充电 2,500 W 和备用输出 2,500 VA。

### 其他品牌

- **sunm60g4**、**sunm100g4**　Deye SUN-M60G4-EU-Q0 和 SUN-M100G4-EU-Q0。[原厂数据表第 2 页](https://www.deyeinverter.com/deyeinverter/2025/04/29/datasheet_sun-m60-80-100g4-eu-q0_250427_en.pdf#page=2)和[原厂机型页](https://www.deyeinverter.com/product/microinverter-1/sunm60-80-100g4euq0-487.html)分别给出 600 W、1,000 W 和建议单板上限 420 Wp、700 Wp。两机同为 2 路各 13 A、各 19.5 A 短路电流，最高 60 V、启动 20 V、MPPT 25–55 V。欧洲加权效率 96.0% 来自厂商，峰值 96.5% 未作为加权值。夜间 0.05 W 沿用同系列估值。

## 独立测量及适用范围

- [Computer Bild 并排测试](https://www.computerbild.de/bestenlisten/Wechselrichter-Test-36047095.html)表中 STREAM 800 的欧洲加权效率为 93.2%，晴天参考 7.96 kWh，多云变化日 6.05 kWh，实测峰值 780 W。多云日正文出现 6.04 kWh，取同一张表的 6.05 kWh。仿真使用加权效率，参考日仅供对照，额定上限仍取 800 W。[Smartzone 复测](https://www.smartzone.de/ecoflow-stream-800w-wechselrichter-im-test-schoene-technik/)在 200、400、800 W 的简单平均为 93.7%，权重不同。
- [Energienerds 的 VENUS A 试验](https://energienerds.de/marstek-venus-a-balkonkraftwerk-stromspeicher-test/)在 1,200 W 下测得交流往返 83–85%，取 84%。[Smartzone 的 VENUS D 试验](https://www.smartzone.de/marstek-venus-d-im-test/)结合 200 W 和动态负载，输入 2,750 Wh，输出 2,280 Wh，往返 82.9%。另一次恒定 100 W 仅输出 1,930 Wh。该测点缺少单独的充电读数，保留作低负载对照，200–400 W 仍为估值。
- Hoymiles HiBattery 1920 AC 的[重复 800 W 测试](https://energienerds.de/hoymiles-hibattery-1920-ac-das-ultimative-allround-geraet/)测得 85.8%。[Smartzone 的 200 W 和动态负载](https://www.smartzone.de/hoymiles-hibattery-1920-ac-im-test-kleiner-speicher-ganz-gross/)合计输入 1,880 Wh，输出 1,582 Wh，约 84.1%，折合名义容量的 82.4%。往返采用两组测量的近似均值 85.0%。
- [Energienerds 的 SolarFlow 1600 AC+ 四次循环](https://energienerds.de/zendure-solarflow-1600-ac-test/)平均 87.6%，[Techtest 的 800 W 试验](https://techtest.org/ac-batteriespeicher-effizienz-8-modelle-im-round-trip-test/)测得 85.5%。主机常用负载取接近两组均值的 86.5%。低功率零馈入实测为 78–82%，未给出统一负载功率，原表 200–400 W 的 73.8% 属于估算。
- [Smartzone SolarFlow 800 Pro](https://www.smartzone.de/zendure-solarflow-800-pro-im-test-das-zenki-speichersystem/)测得输入 2,331 Wh，输出 1,930 Wh，交流往返 82.8%。输出略高于名义 1,920 Wh，未据此增加电池容量。既有效率表以此为依据，光伏至负载经电池的 90.1% 为推导值。交流、光伏和低负载效率分别列示。
- [Smartzone VENUS E 3.0](https://www.smartzone.de/marstek-venus-e-3-0-im-test-speicher-fuer-balkonkraftwerke-und-mehr/)在 10% 保留电量、800 W 并配合变动负载时，输入 5,409 Wh，输出 4,483 Wh，约 82.9%。[Photovoltaikforum 独立电表记录](https://www.photovoltaikforum.com/thread/258512-marstek-venus-e-3-0-roundtrip-effizienz-gemessen/)的两台设备三天合计输入 22.9 kWh、输出 18.3 kWh，含待机约 79.9%，剔除约 15.5 W 待机后约 84%。比较沿用 84% 并单独计待机，避免重复扣损。
- [Reddit 上两名 VENUS E 3.0 用户的家庭记录](https://www.reddit.com/r/thuisbatterij/comments/1yq7paq/thuisbatterijen_halen_in_echte_metingen_70_tot_87/)补充了长周期对照。一户的 Marstek API 半年记录输入约 0.79 MWh、输出约 0.67 MWh，折合 84.8%。另一户通过 HomeWizard 插座得到约 82%。用户、季节、数据接口和测量边界均不同，不能把差值当作统一仪表偏差。
- [MichasWelt 视频](https://www.youtube.com/watch?v=Y0pb5dEkC50)的说明与章节可核对 VENUS E 3.0 机型和效率测试位置，[VENUS D 评测说明](https://www.youtube.com/watch?v=XGIq8ZF4ujE)列出了 300 W 和 800 W 两个测点。两段均未核实完整视频读数。[Reddit 家庭月报](https://www.reddit.com/r/Balkonkraftwerk/comments/1syfnuf)、[8 kWp 与 VENUS E 3.0 实例](https://www.reddit.com/r/DeutschePhotovoltaik/comments/1s52j2l)和[多品牌控制讨论](https://www.reddit.com/r/Balkonkraftwerk/comments/1vywosl)用于发现工况差异。无统一气象、朝向、负载和仪表边界的用户数据未转换成通用效率或固定发电量。

- [c't Phasenlage 低功率实验室视频](https://www.youtube.com/watch?v=si7dmMOXMWc)公开说明给出低功率放电下 40% 至 70% 的效率范围，章节 0:44 标明 Growatt NEXA 2000。说明没有逐型号列出功率、完整充放电量或待机扣除条件。该范围用于核查低功率损耗风险，未套用到特定机型或覆盖可复核的独立测量。

[家庭电表回放和误差边界](load-validation-1011.md)

以上为离线仿真参数。并网、旁通、电池本体与备用端口分别限功率，交流储能仍受宿主系统和当前测试设置约束。手册只给视在功率时，模型在功率因数 1 下近似换算。实际可用电量、调度、温度和固件均会影响结果，未接实机逆变器校准。
