# Windows 版规划与调整需求盘点

对照 `research/spec/planung-und-anpassen.md` 的 `862cff7` 版。代码复查至 `b8ecacc`，含缺参状态修正。需求和离线表追至 `6b56f98`。下文文件名默认相对 `UE5/Source/Solarwerk/`，测试相对 `UE5/Tests/`。这是源码和数据静态审查，列出的验收项尚需执行。本次没有更改游戏、存档或计算结果。

## 先看年度对比用哪条计算路径

| 能力 | Windows 已接入 | 容易混淆的边界 |
| --- | --- | --- |
| 年度能流 | `SolarEconomics.h` 的 `economics::Cache::capture/project` 结合 `SolarLife.h` 的 `Life::run` 推进整年，月间连续保留电量。试验台也可做 365 天对比。 | `SolarEnergy.h` 的 `Annual::update/dispatchRows` 另用月代表日。`SolarModel.h` 的 `Meter` 用压缩的六月日。三条路径的时间口径不同。 |
| 天气 | `SolarClimate.h`、`SolarCalendar.h` 覆盖 1,738 个地点，有 DWD 2005–2024 和 NASA POWER 2021–2025 资料。`SolarEnergy.h` 的 `record` 读取同一日历日的多年值，`MonthShape::swing` 用月温差拟合日内变化，日照按 18 段取样。`Life::setWeatherTest` 支持天气试验。 | 日历表维度是地点 × 365 日 × 4 项，不能宣称有当地某年 8,760 小时实测气温。天气试验、`Fault::Heat` 的发电折减均不能代替储能温度曲线。 |
| 健康与老化 | `Life` 记录当前电量，`SolarPark.h` 的 `Farm::health` 表示园区维护状态。 | 前者是 SOC，后者不是电池 SOH。网页版 `src/lab-energy.js` 的 `lossYear` 复利折减也不能代替逐型号的组件线性衰减与电池循环老化。 |
| 电价 | `SolarLife.h:55–62` 按固定 0.3797 €/kWh 计算，另有 EV 费用修正。`SolarEV.h` 的 `EVMode::Cheap/cheapRate` 仅调度车辆。 | 网页 `src/lab-energy.js` 有 `p.rate/p.tariff` 入口。Windows 未见全屋 SMARD 年度现货价、储能逐时购电和相应结算。 |
| 负荷 | `SolarEnergy.h::homeW` 有 3,200 kWh/年的 24 小时权重曲线。`Life::initialHouse/homeLoad`、试验台 `setLoads` 还可按家电、车辆等生成负荷。 | 网页 `src/lab-opsd.json` 有 3 份 Konstanz 住户记录，每份 35,040 个 15 分钟点。`src/lab-profiles.js::loadFromCsv` 与 `src/lab-ui.js` 有 CSV 导入。Windows 的 `SolarLaboratory.cpp::ExportTourProject` 是导出，未见等价导入。 |

建议第 5–8 项共用连续年度模拟，固定天气、负荷、初始状态、价格序列和时间轴，复用同一对照样本。既有合成负荷可以做公平对照，另行接入真实负荷须注明来源和时间分辨率。本需求未要求移植整个网页版或完成真实年度校准。

## 1 · 在规划前调整房屋

- **已有**　`SolarRuntime.cpp::Config` 有 `houseEdit.begin(B)` 和快捷房型入口。`SolarHousePlanInput.inl:103–235` 支持外观、烟囱、天窗、最多 12 个禁放区及尺寸编辑。`SolarHouseInteriorInput.inl`、`SolarRooms.h::HouseDesign` 支持房间预设和墙体，`SolarHouseTools.h` 有捕获与撤回。`SolarLayout.h::Build` 的宽深以 20 cm 分档，檐高以 10 cm 分档。瓦屋面坡度在 `SolarRuntime.cpp` 以 5° 调整，范围 20–45°。
- **缺口与改动**　统一规划前入口和操作说明，补外轮廓拖边、独立层高、屋顶切换、可拖动和缩放的侧阳台、老虎窗。`SolarYard.inl::house/has/limits/supportsPanelSite/panelBounds` 现将 `Face::Terrace` 绑定阳台场地，半宽固定 210 cm。须让房屋同时拥有屋面和独立阳台，统一立面局部坐标与禁放区。
- **存档与发电**　扩充 `SolarArchive.cpp::layout` 的房型及障碍物记录，旧房恢复原尺寸。重算碰撞、安装面、走线和遮挡。按 `HouseEditorTests.cpp`、`HouseDimensionsTests.cpp`、`YardClearanceTests.cpp` 补回归，实机计时从任一基础房型到加宽、侧阳台、烟囱并进入规划 ≤2 分钟。

## 2 · 排满、二维与三维、逐块旋转、混品牌

- **已有**　`SolarRuntime.cpp::solarrun::Recommend` 对瓦屋面默认 4 块。End 取 `maxCount()` 后仍受 `inputs()` 限制。`SolarHousePlan.h::Build::placeHousePanels` 保留合法布局或尝试六个起点排指定数量，障碍物另留 10 cm。`SolarPanelPlanning.inl::FPanelPlanFrame` 有安装面投影，`SolarRuntime.cpp::Design/FramePlan` 有三维编辑。`Build::turn` 的 15° 支架偏航不能代替组件横竖切换。
- **缺口与改动**　用同一布局驱动两个视图。抽出安装面边距、障碍留距、板缝和横竖朝向规则，共用 `SolarYard.inl::blockedByZone/panelPositionOK`。实现 Quer、Hochkant、Automatisch 排满搜索。分别报告几何容量、输入约束和程序容量。`maxCount()` 屋顶 40、花园 12、围栏 2、阳台柔性 3 或其他 2、其余墙面 4。`sitePanelLimit()` 另有限制，`energy::maxPanels` 为 40。超过程序容量时要说明上限。尚未取得网站同尺寸、同间距的对照布局，不能宣称结果一致。
- **存档与发电**　`SolarLayout.h` 现有单一 `Build::panel` 和逐板 `pose/lines`。改为逐板型号、方向和输入关系，更新 `panelWidth/Height`、`watts()`、`spec()`、报价与清单。`SolarEnergy.h::ArraySpec` 的相等判断、`MonthShape::repeat` 的复用条件与年度缓存须区分型号和电气参数。`SolarArchive.cpp:149–165,458,572` 要同步改布局和订单校验，旧档逐板继承旧型号与朝向，保留原付款。用带烟囱坡屋顶核对网站块数，再测双品牌横竖混排、逐路合法性、年电量和读档一致性。
- **待店主确认**　两品牌能否分接同一台逆变器的不同输入。

## 3 · AC 连接线

- **已有**　`SolarLayout.h::acOrigin/acDistance/acHalfMetres` 已算走线路径，计价长度向上取整至 0.5 m，最少 1 m。`SolarOutletPanel.inl:37–44` 有预览。`SolarOrder.h:254–258` 按每半米 50 欧分计价，`SolarUpgrade.inl` 复用已付线段。界面上的 1.6 m 不能当作全局常量直接替换。
- **缺口与改动**　分离实际需求长度、产品可选长度与已购配件。按需求核验 Anker 3/15 m、Hoymiles 5 m、Zendure 3 m，其他型号查原厂，缺项待确认。预览显示超长差，首购与调整共用拦截和报价，收据与报告同步。
- **存档与发电**　`SolarUpgrade.h::valid`、`SolarArchive.cpp:552–558` 涉及旧线价校验。保留旧账单，新增配件记录。线价影响投入与回本，无直接发电变化。验收 Anker 12 m 计一次 15 m 配件，16 m 阻止确认并提示移近 1 m。

## 4 · 一键跳过安装

- **已有**　`SolarModel.h::canFinishPanels/batchable/beginCrewMotion/crew` 支持分批完成工序。`SolarRuntime.cpp:2164–2186` 仍有批次和屋钩镜头。`SolarOrder.h` 的配送就有 26 秒，`beginInstallation` 还要求四箱开完。
- **缺口与改动**　从 `approveOrder` 付款后、进入配送前提供跳过分支。复用正常完工逻辑，逐单记录已播放的支架镜头，跳过仅触发一次烟花。核对 `Game::finish`、`SolarRuntime.cpp` 的奖励、`StoreProgress`、`initializeEnvironment` 与 `solarphone::startClock`。
- **存档与发电**　镜头标志可只存在本次订单内。两条路径的接线、计量、已付金额、奖励和运行初态一致，不能重复扣款、重复发奖或快进 SOC。用 `InstallViewTests.cpp`、`RoofHookTests.cpp`、`OrderTests.cpp` 补回归，实测四块瓦屋顶从确认到运行 ≤10 秒。

## 5 · Optimieren 与调整前后两栏

- **已有**　`SolarUpgrade.inl::panelOptions/panelBatch/revisePanel` 操作新增组件，一批最多 8 块。`beginReplacement/moveReplacement` 受换购资格限制。`SolarUpgradeComparison.inl:81–111` 已有净投入、节省、回本、发电、自用、购售电差。`SolarEconomics.h::Cache::compare/upgrade` 已算年度差值。`SolarHousehold.cpp:146–157` 和 `SolarTestBench.h::openUpgrade` 从付款前的有效正价提案进入，`SolarTestBench.cpp::Pair` 支持两栏年度试验，普通 Vergleich 保留三栏。
- **缺口与改动**　改 `SolarHousehold.cpp`、`UpgradeInput.inl`、`UpgradePanel.inl`、`SolarLexicon.inl` 对应入口，区分 `SolarHUD.cpp` 已有同名 Optimieren 操作。扩展既有板移动、90° 旋转、跨面转阳台、设备移位、点机换型及增板。预览保留原方案，确认后自动进入同条件两栏，解决零费用或付款后原报价消失的问题。
- **存档与发电**　用 `Game::previewUpgrade/orderUpgrade/nextUpgrade` 区分预览、成交和历史。成交前不改现场电量、余额或设备年龄。保存真实费用及重建对照所需的原方案。`SolarShadeField.inl::beamCover`、`Life::coveredBySun` 有遮挡判定，年度逐板损失需同条件无遮挡参照。用 `UpgradeTrialTests.cpp`、`UpgradeTests.cpp`、`EconomicsTests.cpp` 验证移开烟囱阴影后的年增发、电费差和增量回本，非正节省不报有限回本年数。

## 6 · 逐时电价与储能取电

- **已有**　`SolarLayout.h::Policy` 的 Self、Reserve、Direct 控制自用、储备和直供。`Life::sample/integrate` 充电来自光伏余量和可回收削峰量，`acChargeW` 是功率限制，不能由此推出设备获准从电网充电。
- **缺口与改动**　单列设备网充支持状态与额定网充功率。新增禁网充、定时和当日最便宜时段补足今晚需求三策略，保留家庭正常购电。将 SOC、容量、时段功率、损耗、光伏余量和已有储备一并纳入约束。不支持的设备仅开放基线。无需套餐对比或价格预测。
- **数据与计费**　新增离线德国/卢森堡 2025 日前价，附 Bundesnetzagentur | SMARD.de、原始来源、下载日和 CC BY 4.0。用唯一 UTC 时间点排序，按德国本地日期处理 23/25 小时日；保留负价，重复或缺失时拒绝导入。若有 15 分钟数据，记录逐时聚合规则。明确模拟年 2027 与价格年 2025 的映射。8,760 小时、均价 89.32 €/MWh、573 个负价小时是需求验收值，本次未下载验证。建议零售电价按（现货 €/MWh ÷ 1,000 + 固定 €/kWh 附加费）×（1 + 税率）计算，待店主确认。损耗导致多购电时固定附加费仍影响净收益。
- **存档与发电**　`Life::Totals::euro/gridCost` 要按时段累计，分开电网来源放电、光伏自用、原始发电和回收削峰量。`SolarEconomics.h:186` 与 `SolarArchive.cpp:277` 有负节省限制，复核有符号金额及历史趋势。存策略、时段、数据版本与累计量。三组同负荷、天气、价格和起始 SOC，核对年末残余电量，输出相对基线的净节省、多购电、额外等效循环。固定价格下网充不能多省，逐时价下智能不劣于定时，单换价格不能改变光伏发电。补 `LifeTests.cpp`、`EVTests.cpp`、`TestBenchLoadTests.cpp` 和经济测试，注明估算不保证收益。

## 7 · 组件参数、储能寿命与温度

- **已有**　`src/lab-catalog.json` 记录 107 款储能和 135 款逆变器，Windows 从 `Build::spec` 生成运行参数。`SolarEnergy.h::available` 有通用热修正及综合折减。`Life::begin` 新建系统从空电量起步，`reserveWh()` 的 10% 或用户储备是放电下限。`SolarTestBench.h::measuredCycle/rewind` 有部分实测或试验参数，常规路径有单程 0.95 的默认值。未见全型号待机损耗、循环及日历 SOH、换电池账单。
- **数据层**　按型号、版本、字段保存值、单位、链接、日期与来源级别。厂家、独立测试、第三方实测分列，冲突保留两套，默认采用匹配条件的实测。一般缺项待确认。仅电池温度在这三级都缺失后依次允许同品牌、同电芯类型估算。来源等级和估算依据仅供内部核对。Windows 绑定稳定型号 ID，不能只补网页 JSON。
- **组件与发电**　补 Wp、Voc、Vmp、Isc、Imp、γPmax、βVoc、αIsc、NOCT、首年和后续线性衰减、适用时的双面率。`SolarStringCheck.h::cellTemperature/modulePower/remainingShare` 可供逐时计算，所需温度、电气约束与第 8 项共用。复核 `SolarEnergy.h` 既有热修正、`yieldFactor` 和转换损耗，避免重复折算。展示夏季正午热损及第 10/25 年剩余比例。
- **储能与存档**　补标称及可用容量、充放电功率、往返效率、待机、网充、备用输出、质保年限及循环或吞吐量、期末容量。新模拟从设备保留电量起算，已运行存档沿用真实 SOC。按设备记录启用日期、累计等效满循环、SOH 与更换记录，移机不重置年龄。按质保承诺分配循环和日历损失，明确权重及上限，逐年更新可用容量，跨更换阈值只计一次费用。
- **温度开关**　默认开。将设备摆放连接到室内温度或室外逐时气温，记录气温数据是观测还是拟合。落实低温限充、禁充、自加热耗电、高温限功率和偏温时的效率下降。用同条件开关对照分别报告冬季与全年少充、少放的 kWh。开关状态进入存档和缓存键，关闭时取消储能温度修正，保持组件热模型独立。
- **验收**　抽三款组件、三款储能追到对应版本。比较同机冬季室内外及关温度结果。零衰减、零热系数在其余假设相同时回归原模型。并列标称与实测下的年发电、自用和 20 年收益。界面和报告注明模型估算不能替代现场测量与安装审核。

## 8 · 每路 MPPT 检查和年度损失

- **已有**　`SolarStringCheck.h::check` 与 `StringCheckTests.cpp` 覆盖冷态开路电压、冷热工作窗、工作电流、热态短路电流和功率。当前为独立计算与测试，未见规划、订单或年度循环直接调用。`SolarLayout.h::spec`、`SolarEnergy.h::ArraySpec::capInputs`、`SolarDailyCurve.inl:106` 已有分组限功率逻辑，含 625 W 与 2,500 W 特例。`SolarTestBench.cpp:1010` 有展示常量，不能据此推断产品全部输入参数。
- **校验缺口**　现有 `Module` 缺独立 βVmp，工作窗沿用 βVoc。`b8ecacc` 已使缺 αIsc 时的短路检查保持未知，汇总优先级为 Unsafe、Unknown、Limited、Ok。缺 `vStart` 时仍可能通过，`complete()` 只看五项状态。须单独记录必填参数是否齐全，区分实测零与缺失，保留所有已知危险和缺项。βVoc、βVmp、αIsc 含义不同，不互填。
- **接入与存档**　逐设备逐路补最大电压、MPPT 范围、最大输入电流、最大短路电流、可用功率及适用启动条件。持久化板到设备、通道和串并联关系，明确共享跟踪器约束。规划和 Optimieren 每次变更后重算，列出通道、规则、差额和替代接法。在 `Game::reviewOrder/approveOrder/orderUpgrade` 付款前复核，Unsafe 直接拦截，资料不足保留待确认。
- **年发电与验收**　`usable()` 只处理功率上限。逐时加入工作电流削峰与 MPPT 越窗停发或有依据的降额，避免多路重复削峰。用相同天气、温度和遮挡下解除该接法限制的年电量作参照，报告年差 kWh 及占比。参照为零时比例不可算。**全年少发严格超过 10% 提示“不建议这样使用”**，恰好 10% 不触发。额定功率削峰比例不能充当年损失。按测试夹具 625 W、22 A、25 A 及其电压条件验证单块 500 Wp 合适、双并过流危险且额定削峰 37.5%、双串冷态过压危险。夹具电压不作为 SunEnergyXT 厂家参数。

## 跨项回归边界

1. `SolarArchive.cpp::layout`、`ArchiveAccess::restore` 和 `canSave` 涉及结构、重建与可存状态。新字段应有版本迁移，旧订单、付款、历史收益和已运行电量不追溯改写。只用隔离测试数据做旧档往返验证。
2. `SolarEconomics.h::Cache`、`SolarTestBench.h::equivalent`、`SolarInvestment.inl`、`SolarReport.cpp` 同步检查缓存键、比较条件和报告字段。逐板型号、方向、接线、投运年龄、温度开关、价格序列或策略变化后，应重算对应结果。
3. 优先分开验证线材计价、几何排布和电气安全，再接年度能流与调整前后对比。取电策略依赖设备网充能力和正确的年度结算。新旧基线用相同输入复算并解释差额，避免把模型升级误报成设备调整收益。

## 最新离线数据与接入边界

- 已另外整理 [SMARD 2025 离线数据](smard/README.md)。8760 个时段、负价 573 小时，均价 89.32 €/MWh。数据文件本身不改变 Windows 的购电或结算路径。
- [储能往返效率表](storage-roundtrip.md) 已有第一批依据。按最新要求分开 AC 充放和组件直充再放电。用电量除以额定容量只描述可交付电量，不能当作往返效率。优先同款实测，然后同品牌至少两款实测的均值，再取同类均值，不能跨高压系统和插电式设备。来源等级留在数据里。电压、电流不做估算。
- [逐路输入](inputs.md)、[组件](panels.md)、[储能](storage.md)、[MSVC 实测](StringCheck-MSVC.md) 和 [AC 线长方案](AC-Leitung.md) 各自独立。设备盘点为原始版本快照，新效率表与 b8ecacc 修复以本节和最新源码为准。
