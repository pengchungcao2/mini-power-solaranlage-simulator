# Mini Power Solaranlage Simulator 2027 · UE5 原生版

## 当前版操作

[德中对照操作指南](../setup/SPIELSTART.txt)列出了游戏里的菜单、快捷键和模拟范围。

- 新建整栋住宅首次进入室内时，上下层按外轮廓每边减 30 厘米估算。可手动改净尺寸，公寓单独设定。屋顶窗、烟囱的长宽可分别调整。先在平面图设 AC 接入点，或在布线时选，接入点会影响线长与费用。
- 按 F9 存取十个命名档，0 选第十个，F2 改名。主菜单 Shift+F9 快速读最近的档案。读档前请保存当前进度。
- 在看海模式按 B 进入扩容。换机时按 P 选新位置，或保留原位。送货后按游戏提示完成替换。先比较两套方案的首年电费差，按 L 对照同步 3D 画面、发电量、电池余量和节省金额，再决定是否下单。扩容回报率按节省增量除以追加成本估算。
- 测评里每栏可单独设置主机和副电池数量。Shift+1 至 6 分别跳过 1、3、5、7 天、一个月和一年。运行时 W 切换自动、晴、多云、雨、雪。只有点 PV-Test 24 h 后手动天气才影响之后 24 个模拟小时。
- 园区按 1 结算一月、2 扩建光伏区、3 维护、4 买储能柜、5 买储能集装箱、6 结算到年底。B 改采购量，V 切镜头，Enter 开始下一年，Esc 保存回菜单。每个光伏区有 600 块板。画面限制展示数量，经营账本使用实际购入数量。

## 房屋、手机与电脑画质

- 将整个 Windows 包解压到个人可写目录，再从根目录启动 Solarwerk.exe。换版前保留 Solarwerk/Saved/SaveGames。已测 DX12 SM6。若提示缺少 MSVCP140 或 VCRUNTIME140 系列文件，请使用[微软官方 Visual C++ v14 x64 运行库](https://learn.microsoft.com/de-de/cpp/windows/latest-supported-vc-redist)。

- 在自由模式选定楼型后可直接沿用预设，也可进入“Räume”画内墙、留门洞，再到“Einrichten”选楼层放家具。平面图中点击尺寸直接输入，滚轮放大到 500%，右键平移，中键复位，按住 Shift 拖动可精调至 1 cm。三维预览中点击墙或家具可回到对应编辑项。
- 选用与外墙匹配的室内尺寸，两层会一起跟随外墙更新。手动设定独立尺寸时保留该值。缩小后若现有家具放不下，或屋顶禁装区越界，保留原方案。
- 在持续模拟的室外主视角按 Tab 打开 Solar-App。查看能量流、当日读数或最近 7 天和 30 天。按住图表可拖动查单日，松开后回到累计值。M 进入检修。通信断开时，模拟仍然运行。
- 手机“Speicher”页可选自用、预留或暂停储能。拖动备用比例，或左右键每次调 1%。备用时长按当前负载、无新增太阳能以及 10% 电量保护估算。预计年省电费取决于起算时间和当前存电，和历史已省金额分开计算。手机仅控制游戏内设备。
- 新发电按原模型的 0.945 计入。旧存档的累计电量和费用不重算。早期档案没有逐日历史的部分留空。按 F9 存取 Windows 档。网页的 Export 和 Import 仅用于网页之间转移一份存档，导入到同模式下的空槽。
- 按 F10 打开设置，按 Shift + F10 在原画质与 Sparsam 间切换，切回或退出后恢复，界面分辨率保持不变。发行包的十首配乐采用无损 FLAC。缺少编解码包的开发环境沿用源音频。

## 三主机与配乐更新

启动 Windows 包里的 `Solarwerk.exe`。自由模式或挑战关卡结算后进入 Dauerbetrieb，回到户外按 **B**。在游戏内，三块以上组件且有空间时，兼容的 Power Dock 或 STREAM Gateway 方案最多可接三台主机。STREAM Ultra 直连保留两台。兼容性与容量仅作游戏估算。

- 点击设备编号或按 1、2、3 查看该主机，左右键转动，0 返回全景。报价跟随可加装副电池的设备，只有确认付款才会扣除游戏预算。每台单独记录副电池，三台按整套系统估算荷电量。
- 在主菜单或暂停页选曲。F3 上一首，F4 展开曲目，F5 下一首，F6 暂停或继续，F7 和 F8 调音量。十首原声位于 `Content` 目录。
- 自由模式在选板之前进入房屋编辑，调节房屋尺寸、朝向、烟囱和天窗。禁装区限制排板，本身不投影。邻房和树木在发电界面点 Umgebung 修改，确认后只影响接下来的发电。
- Windows 按 L 在游戏内打开三栏测评，退出后原方案与账本不变。A/S、Q/E、左右键分别切换三栏设备。V 切换系统和设备视角，1 到 4 选 1 天、7 天、30 天或 1 年，Tab 调速，空格暂停，J 查看全年增量。闰日计入日历年。Beispiele 目录里的网页示例独立运行。
- 户外持续发电页点日期或按 D 调时间。重设起点会重新累计，建议先按 F9 存档。N 可选择最高 10,800,000 倍的目标速度。实际速度取决于设备和计算负载。R 导出德语 PDF 至 `Solarwerk/Saved/Berichte`。I 查看投入和回本。WLAN、App 和 API 故障可保持未解决，M 打开服务页。
- 预计回本采用简单回收期。发电节省为模拟少买的市电费用，减去首次安装和历次净投入后才是累计净额。预估不含利息、人工、老化或运维，不代表真实报价、安装许可或收益承诺。
- 自由模式回放可在游戏启动参数中加入 `-SolarRun=Free -SolarHouseTest -SolarWeatherTest -SolarGarageTest -SolarRadioTest -SolarUpgradeTest -SolarUpgradeKind=DockTrio -SolarSongTest -SolarLabTest`。将 `DockTrio` 换为 `FlowTrio` 即切换到 STREAM。加上 `-SolarTiming` 可记录耗时而不导出逐帧画面。挑战全关卡使用 `-SolarRun=Campaign`。

## 早期版本资料

德语界面，0.5.0 版。首屏只有自由模式、挑战模式、金币兑换。[实机回放与章节](../research/licht/index.html) · [完整 MP4](../research/licht/Mini-Power-2027-Spieldurchlauf.mp4) · [动作近景](../research/licht/Mini-Power-2027-Nahaufnahme-4K.mp4) · [测试与限制](../research/licht/验收.md)

## 启动

**Windows 试玩包** 先完整解压 [Mini-Power-Solaranlage-Simulator-2027-Nachtblau-Win64.zip](../Mini-Power-Solaranlage-Simulator-2027-Nachtblau-Win64.zip)，双击根目录的 Solarwerk.exe，保留旁边的 Engine 和 Solarwerk 文件夹。包内 SPIELSTART.txt 有中德文键位。Alt + F4 退出。测试版为 Win64 Development 构建，未在第二台机器验证。

**源码工程** 双击 [Start-Game.cmd](Start-Game.cmd) 打开 1440 × 810 游戏窗口。脚本优先使用已编译的本地游戏模块。源代码包解压后如需编译，会转到 [Play.cmd](Play.cmd)。需要 UE 5.9、VS 2022 C++ 工具链和 Windows SDK。引擎目录依次查找 UE_ROOT、用户目录和 Program Files 下的 Epic Games/UE_5.9。建议使用短英文工程路径。在其他目录安装时，可以这样运行。

```powershell
.\Play.cmd 'D:\Epic Games\UE_5.9'
```

如需在编辑器查看，编译后打开 [Solarwerk.uproject](Solarwerk.uproject)，选择 Play。默认地图是引擎自带的 `/Engine/Maps/Entry`，由 `ASolarGameMode` 启动。建筑、梯具、太阳能板及灯光在运行时生成。游戏模块使用引擎自带的 Core、CoreUObject、Engine、InputCore、ImageCore、SlateCore 和 RenderCore，可离线试玩。

工程已带 84 个静态网格、31 个材质、24 个贴图和网页原版 Barlow Condensed、Manrope 字体。启动脚本可从 SourceArt 按需补导材质、角色、建筑部件和手机能量图。能量图保留了网页 [phone.js](../src/phone.js) 的日间和夜晚图案。需要更新原图时，在项目根目录运行 `node UE5/Tools/BakeDashboard.cjs`，然后用引擎重新执行 [MakeDashboard.py](Tools/MakeDashboard.py)。随包已有资源，正常试玩不依赖 Node 或网络。

## 复现实机录像

进入 Win64 试玩包根目录，在 PowerShell 运行以下命令。默认示例从空白记录开始，按围栏、阳台、外墙、花园、平屋顶、坡屋顶顺序完成六关。`-SolarRun=Free` 运行自由模式，`-SolarRun=Career` 只体验闯关首关，`-SolarRun=Estate` 运行 40 块板的跨年测试。加 `-SolarProbe` 只保存稀疏截图，适合快速检查。自由模式与 40 块板测试可加 `-SolarPointerTour` 走选单、采购、电表和发电图表的鼠标路径。回放白点标记测试的点击位置，正常游玩使用系统鼠标。

```powershell
.\Solarwerk.exe -RenderOffscreen -windowed -ResX=1920 -ResY=1080 -ForceRes -d3d12 -unattended -nosound -usefixedtimestep -fps=24 -SolarRun=Campaign
```

[实机测试脚本](Source/Solarwerk/SolarTour.cpp)根据当前状态向本地玩家发送按键。每秒 24 帧，场景按模拟时间推进，渲染耗时可能更长。它忽略个人存档，逐帧保存游戏画面，收尾时在 `Solarwerk/Saved/Tours` 的对应目录中写入 `input.csv` 和 `result.txt`。确认 PASS 和完整帧数后，在该目录执行 `ffmpeg -framerate 24 -i frame-%06d.jpg -c:v libx264 -crf 16 -pix_fmt yuv420p play.mp4` 可生成静音视频。

六关模式多保存一份 `levels.csv`，每次完成施工、处理故障并进入持续发电后写入该关的首末帧、得分及解锁进度。用 [EncodeCampaign.ps1](Tools/EncodeCampaign.ps1) 的 `-Source` 指向该次完整录像目录，`-Output` 指向独立空目录，`-FFmpeg` 指向 ffmpeg.exe，可生成六段及一部带章节的连续 MP4。合并时直接复制视频流。脚本会检查每一帧文件和回放帧数。 这次在 `input.csv` 末尾保留选表状态 `meterLan` 和电表进度 `smartPage`。验收时还会检查采购前的两次切换、付款后保留的选项、交付与配对、答题和启动的顺序。

若只测渲染时的停顿，在上面的命令末尾加 `-SolarTiming`，不与 `-SolarProbe` 或 `-SolarLogicTest` 同用。这样仍会渲染完整场景，但不保存逐帧图片，节省大量磁盘空间。完成后可按帧号把 `timings.csv` 中的实际帧间隔（毫秒）与同目录的 `input.csv` 对照。模拟时钟固定为每秒 24 帧，所以回放的长短无法说明电脑运行时是否流畅。

若只检查玩法，使用 `-SolarRun=Campaign -SolarLogicTest -nullrhi`，移除 `-d3d12`。此时不会生成任何录像。用 `node tests/check-campaign.cjs <目录> --logic` 核对按键和解锁顺序。完整录像省去 `--logic`。每次测试独立运行，不读取或写入个人存档。

### 另行拍摄单张照片

```powershell
.\Play.cmd 'D:\Epic Games\UE_5.9' --capture all
```

若已完成编译和材质导入，也可以直接启动游戏窗口。

```powershell
& 'D:\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe' "$PWD\Solarwerk.uproject" -game -windowed -ResX=1920 -ResY=1080 -nosplash -nosound -unattended -SolarCapture=all -stdout
```

`-SolarCapture=werkfilm` 从九个独立机位拍摄 1,728 帧动作与环境，按每秒 48 帧回放。`-SolarCapture=success -SolarApp` 查看日间手机，追加 `-SolarNight` 查看夜间。`all`、`finale`、`truck` 使用单独的拍照脚本，供回归检查参考。[旧版相册](../research/realismus/ue5/index.html)记录的是早期场景。

菜单和建筑使用取景预设，物流、安装和发电镜头由[取景程序](Source/Solarwerk/SolarCapture.cpp)以游戏进度重现。结算演练用自动瞄准完成操作。取景会等待材质与贴图准备，通过 UE 视口保存 PNG，输出位置见日志 SolarCapture complete。运行 [CheckFrames.ps1](Tools/CheckFrames.ps1) 可核查 33 张画面的引擎版本、材质、尺寸与重复情况。

## 操作

| 场景 | 按键 |
|---|---|
| 首页 | 点击 Freies Spiel 自由模式、Herausforderung 挑战模式或 Münzen einlösen 金币兑换。也可用方向键选中，按 Enter 确认。返回用左上角的箭头或 Backspace。 |
| 开局 | 先选房型或挑战任务，再选场地和地区。拖动指南针或预算滑杆，预算为 200 到 10,000 游戏欧元。点击 Module auswählen 选择板型、数量与设备。数量和预算行用 Home / End 跳到两端。点击 Anlage planen 进入设计。 |
| 规划和采购 | 规划时 H 切换周围环境。Enter 核对货单，Backspace 回图纸修改。在货单页再按一次 Enter 确认扣款。 |
| 选择智能电表 | 按 Z，或在规划左栏点击 Zähler wechseln。采购单的 Smart Meter 一行也可以换表。每套含一只，游戏内不单独加价。打开第 3 箱核对。 |
| 电表交付 | 完成设备走线后，按 E 查看测量位置、电工交付和 App 配对。Backspace 可回看。最后用 1、2 或鼠标回答功率流向，答错可重试。 |
| 送货拆包 | 付款后按 M 打开货运短信，按 Enter 确认。看车辆进场、尾板下降和工人运货。货到院子后按 E 或左键依次开四组材料。 |
| 行走 | WASD 移动，鼠标或方向键环视，Shift 加速，F 转向目标。V 查看外部视角，再按 V 返回。 |
| 交互 | 接近金色标记，瞄准变绿，按 E 或左键。远处标记只提示位置。 |
| 屋顶 | 在游戏里依次触发防护箱和梯子，W 逐级上升，S 回退。到顶前无法取板或使用工具。每块板在升降架处单独呼叫、接取。 |
| 零部件 | 瞄准标记，按 E 或左键逐件放置。摆放压载块时，先从游戏内小车拿一块，移动到目标再按 E 放下。手持物品时不能改布局。 |
| 支架和压块 | 靠近边缘标记，Q 取出棘轮扳手。按住 E 或左键进入局部视图并拧紧，松手中断，每个点需重新按下。空格可单独开关近景。柔性板直接按住 E 收紧绑带。 |
| 对位 | 方向键修正高低和左右，Q / R 旋转，Shift 微调。在游戏容差内按 E 放下。已解锁辅助时 G 自动对位。 |
| 调试 | 放置所选设备后，依次点亮抽象连线和检查标记。M 或 Tab 开关手机，C 切换储能策略，数字 1、2、3 处理模拟故障。 |
| 施工队 | 出现 X 提示时，一次做完该类重复工序。大阵列也可批量接板。付款、检查和调试仍需自己确认。 |
| 完成后 | 结算页按 A 打开模拟手机，按 Y 查看月份。在手机的曲线上点击时刻可切换白天与夜间。S 开始连续运行，Enter 重新规划，M 切换代表日视图。点击 Hauptmenü 回到首页。 |
| 暂停或重开 | P 暂停或继续。暂停时按 Backspace 放弃本次安装。完成后 Enter 回选关。 |

**这是游戏，所有标记、梯具动作、紧固点、连接顺序、容差及设备组合均为互动设计。不能据此施工、带电操作或判断设备兼容性及合规性。**

## 布置和安装

Freies Spiel 可选 Einfamilienhaus、Etagenwohnung、Doppelhaus、Bungalow。公寓只开放阳台，Bungalow 的屋顶只提供平屋顶。栅栏直接使用地界原有围栏。两种模式都有设计、采购、发货通知、卸货、拆包、安装、接线、调试、结算和运行。默认显示街区，按 H 可隐藏。主菜单按 P 进入 Solarpark，首次用 250 枚金币解锁。

确认购买前可返回修改。已付款的方案保留到本轮施工结束。自由模式完工后收起手机，按 B 可再研究布局。规划时中键环绕、滚轮缩放，V 切换视角。

| 操作 | 按键 |
|---|---|
| 组件 | 鼠标拖动或按 1–4 直选前四块。Tab 循环选择组件和设备。方向键或 WASD 移动，Shift 微调。 |
| 旋转 | 花园和平屋顶的每块板都能用 Q / R 独立转向，步长 15°。墙面和栅栏可左右及上下调整。阳台沿扶手滑动。瓦屋顶沿坡面移动。 |
| 拼接 | F / G 将选中板对齐到相邻板的左侧或右侧。瓦屋顶吸附后共轨，拉开至少 12 cm 后按独立支架显示。 |
| 周围环境 | N 进入或退出。1 阔叶树，2 冷杉，3 邻居住宅，4 烟囱，5 天窗。点击放置或按 E 找空位，拖动编号或用方向键调整。Tab 轮选，X 或右键移除。每个场地最多 16 个对象。 |
| 逆变器或储能 | U 选设备，在可见的地面、阳台平台、主屋外墙或屋面点击、拖动。Q / R 换到另一个可用表面，储能可切到室内一楼 EG 或可用的二楼 OG，方向键沿该表面移动。看左上角的接触点坐标和高度。游戏中确认异层设备时会切换设备近景，按 E 或左键确认。 |
| 手动布线 | C 进入或退出。1–4 直选前四块板，Q / R 切换输入，若已占用则交换。点击表面加折点，每条线最多三个。可拖动到其他表面，或用 E 新增、Tab 选点、方向键移动、X 或右键移除。 |
| 缩短布线 | O 保持板位和设备位置，尝试调整接入通道、线夹方向和进线方向。Shift + O 还会在设备所在表面搜索较短方案。采用新方案时会替换原手动折点。Ctrl + Z 可以撤销。 |
| 应用 | Ctrl + Z 撤销或恢复上一步。Home 恢复默认布置。初次规划 Enter 进入货单，Backspace 返回菜单。若提示越界、重叠或无法布线，需先调整。 |

同一方案使用同型号组件。屋顶最多 40 块，花园最多 10 块，栅栏最多 2 块柔性板，其他位置最多 4 块。需通过空间、走线和预算检查。4–12 块的设备选择按组件数量、输入和预算筛选。更大阵列提供禾迈 HIT 和华为方案。门窗、主屋边界、支架、通道和设备占地限制摆放。选址和接线只作游戏示意。

### 线长怎么算

[三维表面](Source/Solarwerk/SolarYard.inl)与[线路计算](Source/Solarwerk/SolarWire.inl)共用主屋尺寸和坡度。线路可绕过门窗、烟囱、天窗，沿阳台边、屋檐和屋脊换面。画面与米数使用同一条三维折线。每个虚拟输入从板背到设备计一条路径，含支架线束，按中心线计一次。游戏货单按每段向上取半米的长度计价，不推算真实线盘、弯曲半径、接头与施工余量。

自动优化按每个通道组合比较线路。移动设备时先在当前表面尝试 5 × 9 个位置，再围绕较短方案逐步将搜索步长缩小至 1 cm。只接受更短的有效方案，或用可行路径修复原先无法接通的线路。搜索范围有限，结果不保证是全局最短。树木和房屋会投影视觉阴影，年度发电模型不计算这些新增物体的遮挡。

## 关卡和紧固点

纯微逆且无储能的方案无需 Smart Meter。Solarbank 3 / 4 的默认选项参考 [Anker SOLIX Smart Meter Gen 2 兼容列表](https://www.ankersolix.com/de/products/ae1x0310)。切换到独立计量时，Funk 或 LAN 只代表游戏里的家庭监测，不保证跨品牌控制。游戏不会连接真实设备。电工操作以关闭的配电柜和交付示意呈现。原有结算表保留。安装示意不能用作现场接线说明。

验收示例里，家庭负载 420 W、光伏 300 W，电池处于待机状态，因此从电网取电 120 W。进入运行模式后，左上角随发电、负载与电池状态更新模拟值。题目中的固定数字只用于教学。

游戏把零件顺序写入 [SolarRig.h](Source/Solarwerk/SolarRig.h)，实际场景只显示已完成的部分。菜单和自由布局视图展示成品预览。每次动作按一个目标推进。以下是模型的玩法和图示来源。

- **瓦屋顶**先将整排 Dachhaken 逐个放入场景，再铺每段导轨。每段覆盖一至两块相邻组件。只有分段处出现连接片。处理导轨连接点、整理线束和逐个扣好线夹后，才进入逐块吊板、对位和压块阶段。四板连排有八个挂钩、四段轨道和两处接头。独立单板有两根独立轨道，不会生成共轨接头。
- **花园和平屋顶**先逐个放置折弯支脚，再处理底座连接、从小车逐块搬入游戏中的石块、整理线束，最后接取组件。石块的数量、尺寸、摆放位置和小车都是互动示意。游戏没有真实重量、风载、承载力或所需配重计算。
- **阳台**分开处理 J 形挂钩和短轨，倾斜档有伸缩臂，竖直档用侧边压。线夹属于游戏里的收线动作。**墙面**保留背框、墙面和伸缩臂三组独立操作。**栅栏**仍然只在边缘穿绑带。

以下尺寸用于重建游戏几何。各型号的图纸、链接、尺寸差异和简化说明见[支架资料](../research/mounts.md)。玻璃和电池片上没有紧固点。外缘标记仅用于选择，近景分开展示正面压块和背面连接件。

1. 栅栏采用 RENEPV RFMM10NH6-250 柔性板。十二处示意绑带穿过边缘长孔轮廓，上下各四、左右各二。绑带数量为游戏设计。
2. 阳台参考 KSENG 55103。上端两个 J 形挂钩，倾角 60°、65°、70°、75° 时下端在背框连接伸缩臂，90° 时下端变为短轨两侧边压。
3. 墙面参考用户提供的 LEVER Solar LV-B094 方式二。[背框连接图](../research/B094-p20.png) 对应工作台上的两套黑色折叠架及四个 M8 × 20 背框连接点。[上墙图](../research/B094-p23.png) 对应四个独立墙面固定点，最后处理[两根伸缩臂](../research/B094-p24.png)。离墙角 15°、20°、25°、30° 分别对应菜单倾角 75°、70°、65°、60°。默认 70°，[示例板缝](../research/B094-p25.png) 为 20 mm，墙装不共用中压。
4. 花园地面采用 KSENG 55102，横放 20°，两道折弯支脚与四处背框连接。三款组件后框长孔的横向中心距都为 1,400 mm，行距依型号为 1,090、1,095 或 1,094 mm。与支架示例的 1,093 mm 有 1–3 mm 差异，游戏不能判定适配性。
5. 平屋顶用同一支架，增加屋顶进入流程与升降架。
6. 瓦坡屋顶参考 KSENG R059 55100。竖放随坡 20°–45°，每档 5°。仅对两条导轨齐平、间距 22 mm 的相邻板生成共享中压。每条板缝两只中压，两侧外端各两只边压。螺头位于缝中央或外侧，压翼覆盖金属框约 9 mm。四板示例每根轨道四个挂钩，中间有连接片，整组四只边压、六只中压。单块独立板保留四只边压。


## 完工之后

**连续运行**。按 S 开始推演。顶部是开局至今的累计值，左侧是当前功率与当日小计。天气、价格、家电平均功率、故障与备用供电是游戏假设。App 断连、WLAN 信号弱和 API 限流会影响远程查询，主画面、服务页和逐板页仍显示本地模拟值。可以保留提醒继续看发电、调整家电或快进。

| 目的 | 操作 |
|---|---|
| 时间 | K 暂停或继续，N 切换倍速。J 前进一小时，Page Down 一天，O 一个月，Page Up 最多 90 天。通信异常不打断快进。 |
| 住宅 | H 透视，F 在可用楼层间切换，A 打开时间表。点击设备或按 1–6 在定时、强开、关闭之间切换。 |
| 自动事件 | 右上角 Automatik 默认开启。关闭后不会出现新事件，当前提醒仍可处理。重新开启后继续安排事件。开关和诊断进度随存档保留。 |
| 处理故障 | M 打开服务 App。没有事件时可手动模拟 WLAN、App、API 或停电。通信异常时可按 D 诊断，E 恢复。遮挡或过热也用 E 处理。 |
| 停电 | 高倍速下遇到须处理的供电故障会暂停一次，按 K 继续。自动停电最多持续 6 个模拟小时，手动停电会等玩家按 E 叫修。叫修可将等待缩短到最多 90 个模拟分钟。储能方案可用 B 模拟备用供电。时长仅为游戏设定。 |
| 逐板对照 | T 打开当前瓦数和从模拟开始累计的发电量。Enter 回菜单重新设计。 |

事件相隔约一至三个月。轻微积雪在冬夜出现，早晨开始融化，发电折减最高 15%，消融后按当时天气与光照恢复。这次冰雹事件无损伤。具体天气影响只在游戏设定中成立。

通信情景参考了光伏论坛的[断网后本地记录案例](https://www.photovoltaikforum.com/thread/228451-anker-solix-2-solarbank/?pageNo=780)和[云端读数滞后案例](https://www.photovoltaikforum.com/thread/207101-anker-solix-balkonkraftwerk-speicher/?pageNo=323)，以及 [Anker SOLIX 的离线连接说明](https://support.ankersolix.com/de/s/article/L%C3%B6sungen-f%C3%BCr-Verbindungsprobleme-bei-Offline-Status-Solutions-for-offline-connection-issues)与 [SolarEdge 监控接口的 HTTP 429 限流说明](https://knowledge-center.solaredge.com/sites/kc/files/se_monitoring_api.pdf#page=9)。游戏用通用情景演示，实际设备支持的操作和掉线表现因型号及网络环境而异。

### 代表日与型号对照

完工结算另有代表日播放。这一页可以前后调时间，不会改变连续运行的累计值。K 只控制时间，P 会暂停整个游戏。

| 操作 | 按键 |
|---|---|
| 切换视图 | M 或 Tab 在手机和场景之间切换。场景显示各组件当前功率，V 切换外部和第一人称视角。 |
| 选择月份、时刻 | Page Up / Page Down 切换代表月。J / L 每次前后跳 15 分钟，按住左 Shift 为一小时。手动调时会暂停播放。 |
| 循环区间 | I 设置起点，调到另一个时刻后按 O 设置终点并开始循环。支持跨午夜。起止相同代表 24 小时。H 恢复全天，N 循环切换 28、7、2、0.5 秒对应一个游戏小时。 |
| 比较组件 | T 切换产品表，C 在有储能的手机或对照页切换策略。比较只影响查看，不会改变此前结算或再发金币。 |

例如选择六月，用 J / L 定位到 18:45，按 I，再移到 09:15 并按 O。此时按 M 可看黄昏、夜间和次日清晨的逐板读数。场景中的太阳方向由站点、代表月和本地钟表时间驱动。播放时隐藏静态 HDR 日景，改用大气天空、动态太阳、夜间冷色补光和暖色庭院灯。[曝光设置](https://dev.epicgames.com/documentation/en-us/unreal-engine/auto-exposure-in-unreal-engine)会随时间改变，以减少快速跳转到夜间时的黑屏。月光与周围灯光仅用于画面表现。

表格同时比较 Jolywood 500、AIKO 480、Ulica 450 和 RENEPV 250。采用相同地点、组件数量与每个位置的朝向和倾角、当前设备限额、设备、储能策略及家庭用电量。显示当前整机 W、选段 kWh、全年 kWh、每 kWp 年产量、自用电量与模拟节费。共用同一种硅组件模型，只调整额定功率，没有厂商实测的独立效率曲线。比较不等于等面积比较，不核对尺寸适配、设备兼容性或售价。

## 奖励和存档

两种模式共用金币和商店，分别记录每个场地已经发放的奖励。自由模式不会替闯关模式开放新关卡。首页打开 Münzen einlösen，点击商品，再点击底部兑换键。键盘可用方向键切换，Enter 确认。在设备选择页按 B 也能进入兑换。金币用于购买工具和 Solarpark。主菜单按 P 可用 250 枚金币解锁园区。逆变器和储能直接开放，受预算、场地及接入能力限制。栅栏用柔性板，其余场地用框式组件。

**每模拟节省 1 整欧元，获得 1 金币。** 以处理完故障时选择的储能策略计算正常年份的自用电费节省，按模式和场地记录已发金额。复玩只补超过本关历史最高整欧元值的部分。购买装备、在同关切换地区或刷新操作分数都不会重置该纪录。例如首次年自用 1,000 kWh，节费估算 379.70 欧元，发放 379 金币。复玩提高到 1,200 kWh，整欧元纪录升到 455，补发 76 金币。园区按单个样板区的模拟家庭自用量结算金币，另开 12 个月经营模拟计算售电积分，两者独立。

闯关最高分、已发金额、余额、已购道具和地区保存在项目本地 `Saved/SaveGames/SolarwerkCareer1.sav`。施工阶段需要先完成并网。进入持续运行后，按 F9 打开十个本地档位。用 1–9 或 0 选档，F2 改名。主菜单按 Shift+F9 可直接读取最近的存档。载入时保留已累计的电量和费用，限时天气试算会结束，天气恢复自动。遇到无法读取的存档时会提示并禁止覆盖。

## 模拟口径

- 组件有 Jolywood 500 Wp、AIKO 480 Wp、Ulica 450 Wp 和 250 Wp 柔性板。HMS-800-2WB 模拟两个输入，HMS-1600-4WB 模拟四个输入。游戏内小阵列的交流输出上限为 800 W，超过四块时使用更大档位。Anker Solarbank 3 / 4 Pro 分别按 2.688 / 5.024 kWh，EcoFlow STREAM Ultra 和 Zendure SolarFlow 800 Pro 2 按 1.92 kWh，HiBattery 4020 X 和 AC 按 4.02 kWh。AC 版本在模型中搭配独立逆变器。
- 故障阶段默认每 7 秒为模拟 1 小时，使用六月代表日的每小时平均交流功率和负载。此阶段从空储能开始，简化表现遮挡、掉线、温度和保护停机。演示时长和故障持续时间不影响年结算。
- [SolarClimate.h](Source/Solarwerk/SolarClimate.h) 由网页版 [energy.js](../src/energy.js) 的 DWD 数据生成。[SolarEnergy.h](Source/Solarwerk/SolarEnergy.h) 在本地计算各月发电量和年自用量，运行时不需要网络、Node.js 或网页版。默认正南、无长期遮挡、普通天气、年用电量 3,200 kWh。混合朝向时逐板计算，每类天气和时刻先汇总同时发电量，再执行一次整机的交流功率限制。按设备选用直供、自用或预留策略。年模型按各月代表日求周期储能状态，充放电单程效率 95%，自用模式保留 10%，预留模式保留 80%。
- [SolarDaylight.h](Source/Solarwerk/SolarDaylight.h) 和 [SolarReview.h](Source/Solarwerk/SolarReview.h) 在日出、日落之间按约一分钟取样，夜间输出归零。单板显示共同限流前的模型功率及选段电量。设备显示限流后的交流输出，另列被限制的功率。时间段电量对显示曲线逐段积分。实时曲线和年度按小时计算的模型存在采样差异，家庭负载与储能指示使用相邻小时数据插值。改变速度、时间和比较产品不会修改闯关纪录。
- 年节费和减排只计实际供给模拟家庭负载的自用电量，每 kWh 乘 0.3797 欧元或 0.344 kg CO₂。上网电量和储能损耗不计。结算时以未显示取整的电量计算，再截取整欧元。电费与减碳是游戏比较值，不能视作实际账单、现场测量或发电承诺。

### 建筑与材质

- 本版调整住宅的窗格、帘布、窗台、入口、侧墙、屋檐和街道。邻宅的木质百叶及砖砌过梁参考 [EHRET 住宅案例](https://www.ehret.com/referenz/wohnhaus-2/) 和 [Röben 单户住宅案例](https://www.roeben.com/de/referenzen/einfamilienhaus-wiesmoor-hellrot-bunt-flandernplus-basalt)。

- 立面参考 [WeberHaus 的德国独栋住宅](https://www.weberhaus.de/haeuser/hausfinder/hausdetailansicht/schlichtes-einfamilienhaus-62/)。主屋和邻居采用浅色抹灰或红砖、深窗框、卷帘、窗台和带雨棚的木门。屋面以 [BRAAS Frankfurter Pfanne](https://www.bmigroup.com/de/p/frankfurter-pfanne-ungelocht-2566517269/) 的双波轮廓、300 mm 铺设宽度和约 33 cm 的排距为参考，按屋面尺寸取整排布。烟囱带压顶与泛水边，天窗参考 [VELUX 屋面外框](https://www.velux.de/fachkunden/handwerker/einbauprodukte)和[平屋顶窗](https://www.velux.de/produkte/flachdachfenster)。形状均为游戏中的几何近似。
- [SourceArt](SourceArt) 使用七张 [Poly Haven CC0](https://polyhaven.com/license) 原图，均已与[官方文件目录](https://polyhaven.com/our-api)的 MD5 对照。草地、墙面和混凝土分别对应 [Leafy Grass](https://polyhaven.com/a/leafy_grass)、[Beige Wall 002](https://polyhaven.com/a/beige_wall_002)、[Concrete Floor 01](https://polyhaven.com/a/concrete_floor_01) 的 1K 漫反射图。其余四个文件的来源见表。
- 另有五张同许可的[衍生贴图](../research/architecture.md)。叶枝图集及透明遮罩来自[阔叶树](https://polyhaven.com/a/tree_small_02)和[冷杉](https://polyhaven.com/a/fir_tree_01)，另三张来自[树皮](https://polyhaven.com/a/trident_maple_bark)、[砖墙](https://polyhaven.com/a/red_brick_03)和[风化抹灰](https://polyhaven.com/a/red_plaster_weathered)。风化抹灰只给瓦面增加颗粒与色差。

| 工程文件 | 原素材 | 图层 |
|---|---|---|
| wood.jpg | [Wood Table 001](https://polyhaven.com/a/wood_table_001) | 1K 漫反射 |
| grit.jpg | [Coast Sand Rocks 02](https://polyhaven.com/a/coast_sand_rocks_02) | 1K 漫反射 |
| stucco.jpg | [Rough Plaster 03](https://polyhaven.com/a/rough_plaster_03) | 1K OpenGL 法线 |
| trident_maple_bark | [Trident Maple Bark](https://polyhaven.com/a/trident_maple_bark) | 树皮颜色、法线、粗糙度 |
| sky.hdr | [Kloppenheim 06](https://polyhaven.com/a/kloppenheim_06) | 2K HDR 全景 |

- 抹灰材质 `M_Stucco` 按三个投影方向分别采样法线，校正 OpenGL 贴图的纵向分量。借助[顶点插值](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MaterialExpressionVertexInterpolator?application_version=5.6)将几何法线与表面凹凸组合。贴图导入未完成时会尝试使用旧材质 `M_Plaster`。
- 草地混合不同尺度，砖墙和瓦面用世界坐标投影。导入时按 [UE 贴图尺寸设置](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/TexturePowerOfTwoSetting?application_version=5.6)处理平铺边缘，并在[生成远景层级](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/Texture2D?application_version=5.6)时保留树叶遮罩的覆盖率。枝叶用双面遮罩，缺材质时回退到几何树枝。昼夜回放时部分窗户随黄昏亮起。完工后收起临时护栏、升降架和施工用具。
- 铝框、密封条、栅线、电池片、背板、棘轮扳手、挂钩和压块采用几何近似，区分表面粗糙度和金属度。AIKO 和全黑组件使用近黑色的框、密封层与反光表层，AIKO 无正面亮色中心线，其他全黑组件仅保留暗色细纹。未导入厂商 CAD 或光学玻璃材质。行走范围与互动采用游戏坐标限制，未实现刚体跌落、真实施工力学或电路。配乐可在游戏中暂停。

### 气象来源和单位

德国气象局 DWD Climate Data Center 2005–2024 年的[逐小时辐照资料](https://opendata.dwd.de/climate_environment/CDC/observations_germany/climate/hourly/solar/)和[月度气温资料](https://opendata.dwd.de/climate_environment/CDC/observations_germany/climate/monthly/kl/historical/)已按站点汇总。辐照输入为 W/m²，气温为 °C。原生版内置模型计算出的每月发电量和全年自用量，单位均为 kWh。测站在城市周边，05404 站温度档案从 2008 年 12 月起可用。完整筛选方法、温度覆盖和估算依据见[项目能源资料](../research/energy.md)。


## 本次实测

详见[两种模式验收记录](../research/licht/验收.md)和[原生测试记录](../research/licht/native-tests.log)。录像使用 UE5 本地游戏的自动输入。卸货员面部基于本地 MetaHuman DNA，使用定制贴图和表情形变。身体用 [CMU 动作捕捉](SourceArt/Motion.md) 重定向结合动作约束。手指接触、工具拧紧和眼神等仍为程序动画。机型外壳按参考外观重建，未使用厂商 CAD。

材质导入依据 Epic 的 [MaterialEditingLibrary](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MaterialEditingLibrary?application_version=5.6)、[Material](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/Material?application_version=5.6)、[BlendMode](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/BlendMode?application_version=5.6) 和 [TextureCoordinate](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MaterialExpressionTextureCoordinate?application_version=5.6) 接口。鼠标选点与拖动参考 [APlayerController](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/APlayerController?application_version=5.6)。

## 工程参考

昼夜实现参考 Epic [UE 天空与大气](https://dev.epicgames.com/documentation/en-us/unreal-engine/sky-atmosphere-component-in-unreal-engine?application_version=5.6) 和 [UE 局部光源](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/LocalLightComponent?application_version=5.6)。

UE 接口核对依据包括 Epic 官方的 [构建目标](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-build-tool-target-reference)、[游戏模式与默认 Pawn](https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-a-game-mode-in-unreal-engine)、[实例化网格](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/Components/UInstancedStaticMeshComponent?application_version=5.5)、[天空与环境光照](https://dev.epicgames.com/documentation/en-us/unreal-engine/sky-atmosphere-component-in-unreal-engine)、[HUD](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/GameFramework/AHUD?application_version=5.5) 和 [SaveGame](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/GameFramework/USaveGame?application_version=5.5)。
