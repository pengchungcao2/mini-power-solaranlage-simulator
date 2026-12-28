# Windows 成品 AC 线规则

2026-12-28，接续[实施前方案](AC-Leitung.md)，采用 [d82f5d6 第 3 节](planung-und-anpassen.md) 的店主确认范围。适用于带插头的设备到插座一段。组件引线、直流电缆卷料、固定接线和配电箱工程保持原有计算。

## 设备规则

| 对象 | 随附或套装规则 | 可另购 | 依据和未决项 |
|---|---:|---:|---|
| Anker Solarbank 2、3、4、Max | 3 m | 15 m | [厂家 15 m A17C13Z1-80](https://www.ankersolix.com/de/products/a17c13z1-80) 只列 2、3。4 与 Max 按店主 99e4543 确认。初代和 Power Dock 不据此取得兼容性。 |
| Hoymiles 插电式 | 5 m | 无 | 店主确认 5 m 现成线。各具体套装的厂家随附证明待确认，HIT 固定接线排除。 |
| Zendure 插电式 | 3 m | 无 | 店主确认，[2400 Pro](https://www.zendure.de/collections/solarflow-serie/products/zendure-solarflow-2400-pro?variant=56475797979514) 有厂家长度依据，其他套装待逐项确认。 |
| EcoFlow STREAM Ultra | 1.5 m | 无 | [德国站套装 Lieferumfang](https://de.ecoflow.com/pages/stream-series-plug-in-battery?variant=57977220170109) 列出一根 1.5 m STREAM AC 线。 |
| STREAM 5000 / AC 5000、SunEnergyXT 500 / PRO、NEP BDM600X | 待确认 | 无 | 仅有另售配件、并联线或通用套装信息时不认定为该型号的随附线。 |
| 固定接线、高压与共用汇流设备 | 不适用 | 无 | 不把独立插头规则分配给 Power Dock、Gateway 或固定接线。旧固定接线费用沿用原算法。 |

活动报价取 [Mini Power 10108](https://miniminipower.com/collections/anker/products/anker-solix-anschlusskabel-15m) 德国 0% 增值税适用情形下的单件 37.90 欧元。只买一整根，不加收 3 m 或每米费用。适用范围属于店铺销售规则，不构成电气安装审核。

## 可确认距离

所有带插头的设备统一以 15 m 为确认上限，包括标配长度待确认的设备。正好 15 m 可确认，16 m 须把设备或插座移近至少 100 cm。固定接线不属于这项成品线规则。

- 对列出的 Solarbank，路径大于 3 m 且不超过 15 m 时检查是否已有兼容长线。未拥有时按一件计价。
- 对其余有明确标配长度的设备，超过标配且不超过 15 m 时显示“Für diese Länge haben wir kein fertiges Kabel.”，保留确认，不给配件行，不收按米费或延长费。客户自行解决。未知标配的机型保留待确认，不虚构现成长度。
- 主机和独立 AC 储能分别判定。无可售线不影响另一端确实需要的 15 m 成品线费用。

## 技术入口

- `SolarACLead.h` 存成品规则、状态、零售快照与收据校验。以原始厘米验证，超长提示向上取整至厘米。15 m 以内无现货为 Unavailable，未知套装保持 Pending，均可继续草拟或下单，未给出虚构长度、产品或价格。Pending 不应显示为已验证。
- `Build::acLead(point)` 与 `acStoreLead(point)` 分别查询主机和独立 AC 储能。设备端坐标对应模型 AC 接口；走线按横、纵、高度三段长度相加。受原有几何模型限制，未自动绕障，不能代表实际走线验收。独立 AC 架不借用另一根线。双 HMS 按游戏现有共享入户端计算，不给未建模的插头虚构位置。
- `seedACLead()` 仅在新计划两端均为自动且走线超长时寻找附近合法机位，优先保留原插座。篱笆场景的地面机位与房子距离较远；若原插座附近无可用机位，第二轮在实际房间前墙（局部 x = 45 cm）选插座，重新检查插座、整套布局和 DC 走线。已有安装、手动机位、手动插座及加载流程均不迁移。找不到合法位置时不能结算。
- `Game::reviewOrder` 和 `approveOrder` 各自重新报价。未确认替换和预览均不增加库存。交易历史中已购买的兼容 15 m 线可在同一端继续复用，移近不退款。独立储能架与主机两端分别计件。扩容层高影响端口高度，改数量时先冲掉旧报价再重新计算。

## 兼容约定

存档版本、字段布局、原收据总价和序列化顺序均不变。

| 原字段 | 新收据约定 |
|---|---|
| Unavailable 或 Pending | 不产生对应配件行。零件数为零与旧单的半米计费行分开处理 |
| PurchaseLine，Supply::AC 或 BatteryAC，number 为 0 | 历史半米数或固定接线，金额保留每半米 50 分 |
| 同类记录，number 为 3、5、15 | 单位为整根，amount 固定 1。3 和 5 是随附线，15 表示另购 10108 |
| 同类记录，number 为 150 | 150 cm 随附线，amount 固定 1。显示用 aclead::metres(number) 解码 |
| 迁址或 MAX 扩容同时包含 DC 费用 | 15 m 的既有明细为 acHalfMetres 30、acCents 3790。没有另购 AC 线则两项为 0。历史有非零半米数且金额符合旧单价的记录按原几何和购置记录复核 |
| 其他单独加装或原位替换 | 既有 cableCents 表示单根配件金额，不向原格式未序列化的字段写入费用。升级记录由 bought15() 查询 |

## 界面、验证与待核实场景

[17-outlet.png](../art/captures/w5/17-outlet.png) 是本轮 AC 逻辑接入前的画面基线，只供核对浅色界面和按钮对比度。截图中的按米报价、按钮状态和走线提示不代表新规则。随后已将路径、规格、超长差额和价格绑定到原有控件，未移动控件或更改色板。新增完整文案以德语为准。

- 插座草稿和设备拖动时用当前草稿机位与插座重算。主机调用 `acLead`，独立 AC 架调用 `acStoreLead`。显示 `cm / 100` 为路径，`metres` 为成品规格，`cents` 是新增费用。TooLong 必须显示 `shortenCm()` 并禁用确认，Invalid 也不可确认。Pending 不显示虚构规格、价格或已核验状态。Fixed 不套用成品线文案。
- 采购清单按件显示成品规格。改造预览通过 `retrofit::owns15` 核对既购库存，已成交配件使用 `UpgradeOffer::bought15()`。旧收据保留原数量及历史金额。订单、升级和报表读取相同的计价结果。
- 尚待核实 STREAM 5000、STREAM AC 5000、SunEnergyXT 500 / PRO 和 NEP 各具体套装的厂家随附线；Hoymiles 各型号 5 m 和部分 Zendure 3 m 仍按店主口径。同类设备的另售附件、直流电缆或并联线不能替代套装证明。
- 带 Power Dock、Gateway、并联线和双 HMS 的接线拓扑需要逐机核实实际墙插数；目前只计算游戏已有的入户端及另设的独立 AC 架。三段路径尚未处理墙体穿孔位置、服务余量和自动绕障。墙挂、斜屋顶、跨楼层、扩容叠包和真实机型插口均需结合实机图纸复核。

## d82f5d6 验收

2026-12-28，Windows，MSVC C++20，/W4 /WX。使用合成住户、临时订单和测试专用存档目录。数据来自程序运行，金额为游戏内模拟价。

| 用例 | 断言与结果 |
|---|---|
| Zendure，Windows 单元 3 和 23 | 主机端口到楼内插座恰好 800 cm。两款均返回 Unavailable，确认后没有 AC 成品线行，整单与短线对照相同，分别为 852.86 和 1022.86 欧元。再把同一设备移至 1600 cm，原确认页和新报价均被拦截，余额不变。 |
| 房屋编辑器 | 8 m 时显示“Keine fertige Leitung in dieser Länge”和“kein Aufpreis”，点击应用成功。16 m 时提示超长，不能应用。 |
| 独立储能架 | 27 笔购买和存取回归通过。原屋面位置加两块 BP7000 后路径为 1516.54 cm，提示至少缩短 17 cm。该位置不生成可付款的材料 PDF。合法位置长线报价为 4059.58 欧元，含一根 37.90 欧元的 15 m 线。 |
| 商店与升级 | 448 笔初购与 51788 个模拟动作。269 个升级项目，359 单。报价、升级界面、材料表、独立储能和 PDF 分别验证。 |
| 旧档 | 保留历史半米收费、原先标配未知的 16 m 迁址。新订单不得复用超长例外。Zendure 8 m 不含成品线行的订单重复保存字节相同，加组件后仍可读，伪造随附行和虚构费用均拒绝。 |
| 自由摆放 | 未改 AC 端点时不追溯旧单。撤销不扣费。已购 15 m 线随同一插头复用，移近再移远不收费。已付的半米记录不冲销。 |

新规则见 [ACLeadTests.cpp](../../UE5/Tests/ACLeadTests.cpp)、[HouseEditorTests.cpp](../../UE5/Tests/HouseEditorTests.cpp)、[ArchiveTests.cpp](../../UE5/Tests/ArchiveTests.cpp)、[ReportTests.cpp](../../UE5/Tests/ReportTests.cpp)。控件文字和事件由 C++ 测试替身检查，未将此前验收的 17 图作为新报价的像素证据。

## 与模型分支的交接

成品线和素材在本分支，电池效率、温度和逐路发电限制在 [codex/energy-model](https://github.com/pengchungcao2/mini-power-solaranlage-simulator/tree/codex/energy-model)。两套回归各自通过时按不同基线计价与发电。后续整合时须同时保留规划、报价、付款、自由摆放和升级复查的两类校验，尤其留意 SolarModel.h、SolarUpgrade.inl、SolarRuntime.cpp、SolarHUD.cpp 和 UpgradePanel.inl 中的公共入口。合并后的场景需要复测，不能用一侧整文件替换另一侧。
