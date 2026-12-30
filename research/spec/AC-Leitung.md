# AC 插座走线 · 实施前方案

2026-12-28，按[需求 §3](planung-und-anpassen.md) 的 862cff7 版核对 Windows。仅供确认，尚未实现。这里讨论带交流插头的设备到插座的一根成品线。光伏直流引线、组件串并联、固定接线和配电箱工程另行处理。

## 先纠正两个容易混淆的数

[插座页](../../UE5/Source/Solarwerk/SolarOutletPanel.inl) 的 37–41 行显示两组数。画面里出现的 1.6 m 是当前坐标算出的**路径**。下方把它向上取整到 2.0 m，再按每米 1 € 报价。只替换显示文字会让下单、改装和读档仍走旧逻辑。

建议一直保留路径、所用成品规格、须另购的件数和费用四个独立量。以合适的 Solarbank 3 Pro 为例，走线 1.60 m 用随附 3 m 线，增加 0 €。走线 12.00 m 换用整根 15 m 线，增加 1 件。走线 16.00 m 至少要缩短 1.00 m，不能确认。3 m 与 15 m 不拼接，不另加一条按米计价的 AC 项。

## 数据和依据

店主给定销售规则，厂家文件限定适用型号和接口。以下为 2026-12-28 查阅的网页或 PDF，查阅日不当作生产商的发布日期。采集时分别保存区域、设备 ID、接头、配件 SKU、随附或另购、有效长度（cm）、单价（欧分）、税费条件、来源链接、版本和核实状态。缺失值不以零代替。

| 销售规则 | 核验到的范围 | 接入处理 |
|---|---|---|
| Anker 随附 3 m，可另购 15 m | [Anker 德国站](https://www.ankersolix.com/de/products/a17c5-multisystem?Sort_by=Empfehlungen&collections_anker-solix-solarbank-multisystem=&variant=58394961281373) 提及 Solarbank 3 Pro 随附 3 m。[厂家 15 m 线](https://www.ankersolix.com/de/products/a17c13z1-80) 仅列 Solarbank 2、3 系列 | 15 m 线 A17C13Z1-80 只匹配确认过的 Schuko 机型。不能按品牌自动赋给初代 E1600、Max 或 Power Dock |
| Hoymiles 最长 5 m | [HMS-300W 至 500W-1T 规格表第 2 页](https://www.hoymiles.com/uploadfile/1/202506/2fed5400ca.pdf#page=2) 的可选 Flex-S3 线为 5 m，可定制 | 游戏只提供 5 m。不能把该表当作 HMS-1600、2000 等型号随附 5 m 的证明。按实际套装核对随附状态，未核实的标待确认 |
| Zendure 最长 3 m | [SolarFlow 2400 Pro 官网页](https://www.zendure.de/collections/solarflow-serie/products/zendure-solarflow-2400-pro?variant=56475797979514) 安装条件明确 3 m 交流电源线 | 先按该型号确认。其他型号保留店主的 3 m 规则与独立的待确认标记 |
| 其他品牌无加长选项 | 只取对应型号官方随附规格 | 不借用别家数据。未查到时可移动、试排，结果待确认，建议不出具已验证可连接的订单 |

价格候选为 [Mini Power 德国商品 10108](https://miniminipower.com/collections/anker/products/anker-solix-anschlusskabel-15m) 单件 37.90 €，页面条件为符合 0% 增值税资格、无可选折扣、德国免运。这是商店报价快照。确认采用后把 3790 欧分存进有版本的价表。没有对应价格时只列所需配件并提示价格待确认，不计作免费。不同税率不从这个价格外推。

## 一条路径、一份判定

1. 用稳定的设备和套装 ID 查实际占用插座的 AC 端。纯 DC 储能前端走配套微逆的 AC 端，独立 AC 电池和第二台逆变器逐条查实际接线拓扑。共用干线只在真实插座端计一次，独立插头分别计。固定接线、端口不明或一对多拓扑未支持时单列，不能默认都能接。
2. 规划、三维线段和计费共同使用同一组折点。首版沿用三段正交路径，包括高度差。先校对设备模型 AC 插口原点，不能一律用机身中心。原点、折点和终点不明确时显示预览状态。三段法不声称已绕开任意障碍，后续增加转弯时按每段实际长度累加。
3. 用原始厘米与规格比较，数值非法直接拒绝。只在显示时转换为米。已拥有且兼容的线够长就复用，否则优先随附，再取可买的最短合适成品。超长量按实际路径减最大长度，向上显示到厘米，不让超限 1 mm 显示成 0。提示缩短路径的下界，不能保证沿任一方向移动同样远一定可行。
4. 插座或设备移动、楼层或设备变化、重置、撤销、换型、叠包和 Optimieren 都重算。位置合法与长度合法分别给原因。临时缺设备可保留草稿，确认位置、订单复核、支付和改装成交均重新判定，防止沿用旧报价。
5. 购买时保存 SKU、数量和成交价快照。一根线只结算一次。移近不自动退款，重新移远优先复用，换机后重新检查接头和已占用数量。预览、取消、反复刷新不能增减库存。设备套装内含线列明且不重复收费。

## 落点和兼容边界

以下现有文件均在 [UE5/Source/Solarwerk](../../UE5/Source/Solarwerk)。文件名是改动建议，未创建新代码。

| 环节 | 文件及检查点 |
|---|---|
| 数据和纯判定 | 建议新建 SolarACLead.h 和独立数据表，区分已含、已拥有、需购、过长、待确认、不适用。基于设备 ID 映射，不解析显示名 |
| 折点 | SolarLayout.h 的 acOrigin、acDistance、acHalfMetres、setOutlet，SolarACScene.inl 的 ACEquipmentLead。当前除 Solarbank Max 多用通用偏移。保留旧计费函数给历史校验 |
| 拖动与确认 | SolarRooms.h 的 outletOK、SolarHouseTools.h、SolarOutletPanel.inl、SolarHUD.cpp。原有外墙位置、室内插座和碰撞合法性继续独立生效。文案与布局由美术负责人确认 |
| 费用 | SolarOrder.h 的 quote 第 254–258 行、SolarModel.h 的 reviewOrder 和 approveOrder、SolarLaboratory.cpp 的估价。逐项查 Supply::AC 与 BatteryAC 的实际用途，保留 DC 卷料和接头逻辑 |
| 调整和导出 | SolarUpgrade.inl 的 acQuote、SolarUpgrade.h、SolarReplacementMap.inl、SolarReportPlans.inl、SolarReport.cpp。原方案使用历史成交额，仅候选方案计新增配件 |
| 存档 | SolarArchive.cpp 的 validPurchases 第 547–559 行会复算旧移动记录的半米数和费用，恢复设备和清除安装状态的路径也要回归 |

几何预览和纯判定无须改存档。已付配件与跨次复用需要持久记录。**先保留旧格式和所有旧档原值**，旧 AC 数量是半米单位，不能改释为件数，也不能用今天的厂家限制拒读。建议为新交易另设带版本的配件记录，在确认向后兼容方案前不改序列化、不上线新计费。旧档缺 SKU 时保留旧收据和原有运行状态，只有重新规划受影响的线路才进入新判定。发电、效率和功率模型均不变，投资和回本只接收成交成本差。

## 待落地测试

| 走线或操作 | 期望 |
|---|---|
| Anker 兼容款 160、300、301、1200、1500、1501、1600 cm | 前两者随附，中间三者各一件 15 m，最后两者拦截并显示 1、100 cm |
| Hoymiles 500、501 cm 和 Zendure 300、301 cm | 恰好够长允许，多 1 cm 拦截。无可选长线 |
| 未识别型号、接口不兼容、非有限值、独立双插头 | 无虚构长度、无错误兼容、非法输入不通过、独立线路逐条校验 |
| 购线后移近、再移远、换设备、取消、保存再载入 | 不二次扣费、不自动退款、不重复占用一根线，收据与报告相符 |
| 旧档曾按米付费或走线超新上限 | 旧档加载、历史报告和运行不变，新调整按受影响路线复核 |

扩展 UE5/Tests 的 HouseEditorTests.cpp、OrderTests.cpp、UpgradeTests.cpp 和 ArchiveTests.cpp，另为纯规则做表驱动边界测试。用版本化测试夹具和临时目录验收，不访问个人存档。现阶段等确认后再写实现。
