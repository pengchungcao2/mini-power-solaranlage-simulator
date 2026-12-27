# Mini Power Solaranlage Simulator 2027

## 当前版本

- [快速操作指南](setup/SPIELSTART.txt)适用于新打包的 Windows 和离线网页版。网页测试包在项目目录运行 `node web-trial-20261225/build.mjs --labor` 后生成，打开 `web-trial-20261225/Labor.html`。保留现有试玩包时先备份该 HTML。存档保存在当前浏览器中，需要换位置时先导出。
- 房屋编辑的 Grundriss → AC 用来指定接入点。完成建房和安装后用 Spielstände 管理十个命名档，在主菜单可快速读档。Anlage erweitern 中选好设备或摆好组件后，点 Vergleichen 比较扩容前后。按实际报价显示追加费用和模拟回本时间，退出回到原报价。
- 从 Shop 兑换 Solarpark，完成样板区后进入经营。每个光伏区有 600 块板，可追加 215 kWh 储能柜和 2,032 kWh 集装箱。收益使用园区游戏积分。月底结算，可跨年继续。游戏中的储能和逆变器不靠成就解锁。

## 早期版本下载与录像

[早期网页版](Solarwerk-Europa.html)　[下载 Windows 版](Mini-Power-Solaranlage-Simulator-2027-Karriere-Win64.zip)　[UE5 六关完整回放](research/karriere/index.html)　[六关实测记录](research/karriere/验收.md)　[此前的自由模式录像](research/neustart/index.html)

Windows 独立试玩包 Mini-Power-Solaranlage-Simulator-2027-Karriere-Win64.zip 解压后双击 Solarwerk.exe，保留随附文件夹。主菜单上下选择、左右切换、Enter 确认。第一行按右切到 Karriere，通关后按 Enter 进入下一关的选单。操作见包内的 SPIELSTART.txt。

界面为德语。两版各自独立，存档不互通。全程只花游戏币，未连接店铺。浏览器可以离线打开 HTML。虚幻源码工程需安装 UE 5.9，详见[虚幻版按键与编译](UE5/README.md)。

## 网页版快速体验

1. 首页选 **Freies Spiel** 自由模式，或选 **Karriere** 从栅栏柔性板开始闯关。规划房型、安装位置、檐高、朝向、地区与预算。四种住宅为 Einfamilienhaus、Etagenwohnung、Doppelhaus、Bungalow。公寓只用阳台，Bungalow 的屋顶采用平屋顶。拖动指南针改变朝向，预算滑杆从 200 到 10,000 游戏欧元。**Umfeld ausblenden** 隐藏预置街区，**Straßenansicht** 看街景。
2. 点 **Module auswählen**，选型号、数量、可用面积与倾角，确认年用电量和电价。点 **Frei anordnen** 排布。可以自己加树、邻居住宅、烟囱和天窗。选 **Technik und Leitungen** 进入设备规划。
3. 在 **Nur Wechselrichter** 和 **Mit Speicher** 中选设备，拖动或选择三维表面。**Kürzere Wege** 试算同一表面的短路线，**Flächen vergleichen** 比较不同表面。为各板选择输入，手动走线或用自动规划。确认线路后核对采购清单。
4. 逐项核对组件、安装件、设备和线缆。点 **Plan ändern** 回去调整，或选中核对框，再点 **Im Spiel kaufen** 扣除游戏预算。打开模拟手机阅读货运消息，确认送货。货车到场后，等尾板降下，工人把托盘送进院子。分别拆开四组材料，再点 **Montage starten**。
5. 依次完成准备、取料、紧固、设备安装和接线。通过模拟检查后看得分与庆祝效果，进游戏手机可练习处理故障。**Tagesverlauf & Vergleich** 查看昼夜发电，**12 Monate** 看月报，**Solar-App** 打开模拟手机。

   要让时间持续向前，选 **Dauerbetrieb**。进入透视房间或家电表切换负载。总电量和估算节省自本次模拟起累计。停电时可查看当前负载下的估算续航并在手机报修。每隔约一至三个月有一次事件。薄雪造成的轻微减产逐步归零，冰雹在本次情景中没有造成损伤。所有数字都是估算，无法读取真实家里的电表。
6. 组件、逆变器和储能从开始就可选，选择范围取决于场地、预算和接入条件。金币用于兑换安装工具和 Solarpark。4020 AC 在游戏中配独立的 HMS。

## 用照片看细节

排布、布景和自由模式结算时，点相机按钮。**Haus** 看立面，**Anlage** 看组件，**Grundstück** 看整块场地。可拖动镜头、改月份和时间。镜头停下后会补上短距离接触阴影，主宅正窗可映出门前景物。点下载箭头导出没有操作界面的 PNG。退出相机不改变安装。

[40 块屋顶](research/neustart/web/pitch-large-score.jpg)　[二楼储能](research/neustart/web/pitch-mobile-indoor-inside.jpg)　[室内家电](research/neustart/web/desktop-room.jpg)　[停电](research/neustart/web/desktop-outage.jpg)

## 看太阳移动和每块板的发电变化

- 在首页选择 **Sonnenlauf ansehen** 直接查看当前场景，不影响自由模式和闯关存档。初始预览设在慕尼黑的晴天中午。坡屋顶是四块 AIKO 480 Wp，第一块模拟 12% 固定遮挡损失，其余无遮挡。自由排布仍可选其他型号。
- [AIKO NEOSTAR 3S+54](https://aikosolar.com/de/products/neostar-pro-3splus54-dual-glass/) 的正面参考了产品图。AIKO、Jolywood 和 Ulica 的正背面都已去掉额外的浅色中带，保留玻璃高光和暗色细节。相邻板之间仍有实际接缝和中压。[查看三个角度的对照图](research/qa2026/full-black-after.jpg)。
- 播放或在曲线上拖动时间。可选月份、天气、早晨、傍晚和跨夜。**Über Nacht** 从 18 点播到第二天 8 点，起止时间相同表示 24 小时。可调每秒推进的模拟分钟数，左上显示逐板功率和本时段的产量。
- 自己安装完成后选 **Tagesverlauf & Vergleich**。板上和清单里的 W 是扣除模型损耗、逆变器限功率之前的瞬时可用功率，kWh 是选定时段的电量。绿色数字是逆变器限功率后的总输出。夜间组件发电为零，电池供电另看 Solar-App。
- **Vergleichen** 让两款组件在同一板位、同一天气和相同朝向下比较。可改型号和参考板位。比较框计算单板在限功率前的表现，场景上的数字仍代表已安装组件。对比不更换存档里的板，也不能据此认定机械或电气兼容。
- 选 **Typischer Tag** 时，先在各类天气下分别应用限功率，再加权平均。平均输出可能小于上限，同时仍有削减量。时间轴和月报分别按分钟曲线与小时数据估算，交流电量可能略有差异。在自由模式，自己添加的景物会随太阳位置影响单板的直射光。固定损失另外计算。几何计算采用抽样，画面与数值的遮挡边界可能略有差异。详见[遮挡算法](research/shadows.md)和[发电估算依据](research/energy.md)。

## 亲手安装

- **Steildach** 先放屋钩，再架导轨、锁定连接件、沿下轨预布线，之后逐块吊装、对位和紧固。四板同排的示例有 8 个屋钩、4 段型材、8 个适配件、2 处拼接和 4 组线束。已安装的同排支架可以直接复用。
- **Flachdach、Terrasse** 先放左右两侧支架，再用双手逐块放上配重。吊装对齐后在背面查看四个框架安装孔并紧固。游戏用四块配重演示动作，数量和重量不能作为实际设计依据。栏杆阳台 **Balkon** 仍用挂钩，墙装 **Hauswand** 使用 B094。
- 默认近景。点金色箭头或短按 E 放下当前零件。**Übersicht** 看整体，**Detail** 回到局部。重复工序可在第一件完成后选择 **Rest mit Team** 让队友继续当前工序。
- [屋钩](research/realismus/pitch-prep-0.jpg) · [边压](research/realismus/pitch-end.jpg) · [中压](research/realismus/pitch-mid.jpg) · [墙面背框](research/realismus/wall-mobile-fix.jpg) · [发电](research/realismus/pitch-energy.jpg) · [月报](research/realismus/pitch-report.jpg)

## 操作和限制

- 鼠标或手指直接拖板。在排布页点数字选板，用加减号增减，选择框换型号，X、Y 按厘米输入。方向键每次 5 厘米。Rasten 切换吸附，Zurück 撤销。平屋顶和露台可以逐板改角度。围栏和阳台沿可用横杆移动。斜屋顶使用竖向组件，不同尺寸可分开摆，需满足同排共轨条件才会共用中压。
- 选 Montage starten 后，先做模拟安全检查，再选可用位置。梯子用 W、S 或按钮。点击或短按 E 可辅助升降与紧固。手动长按紧固时在绿色区间松开。可用数字键或直接点画面中的圆点。压块选错时不能继续拧紧。先安装某排的中间一块时，尚未形成的接缝会等到邻板放好才出现。
- 浏览器版自由模式按场地面积、设备和预算限制数量，足够大的屋顶最多 40 块。大阵列按分组显示。园区与住宅使用独立档案。朝向和旋转按安装面处理，地面和平台可转向。位置优化会试算一组可行位置和端口组合，不保证数学上的最短值。每个连接按一条空间中心线计，不含回线、余量或采购整卷。详见[走线算法](research/cable.md)。
- 本作是游戏。允许在坡顶等位置试放设备，不代表厂商存在相应支架或允许这样安装。游戏不校核现场结构、风雪、消防、电缆载流、压降或并网许可。安装动画、支架、估算发电量及线路长度均不作为施工、采购或安全依据。
- Karriere 按关卡推进。结算页的 Solar-App 是游戏里的模拟面板，12 Monate 提供模型月报。浏览器按本地存储规则保存进度。早期存档会按已有步骤接续，缺少支架数据的未完成安装会从准备阶段开始，已有成绩和商店记录保留。隐私模式、不同路径或清除浏览器数据可能影响存档。
- 美术模型根据说明书和产品图近似重建，部分尺寸、表面材料、工具、建筑及动作经过简化。详见[支架资料与差异](research/mounts.md)及[发电估算依据](research/energy.md)。

## 复核

详见[网页版实测记录](research/neustart/web/README.md)和[虚幻版操作说明](UE5/README.md)。网页版源代码在 [src](src) 目录。运行 `node build.mjs` 构建，`node --test "tests/*.mjs"` 验证模型，`node tests/neustart.cjs` 检查主要交互。
