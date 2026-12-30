# 第三批联调与验收

[实拍图册](../Abnahme.html)　·　[画面与亮度差异](bildvergleich.md)　·　[环境盘点及帧时](../umwelt/README.md)　·　[产品和室内](../produkte/README.md)　·　[穿模](../produkte/ueberschneidung.md)　·　[电费逐日对比](../../../spec/smard/grid-charging.md)

## 12 月 29 日复测

[新版补光对照](lichtvergleich.md)　·　[布景检查](../umwelt/tree-clearance.md)　·　[设备复测](../produkte/ueberschneidung.md)　·　[代码定位](../produkte/inspection-ab.md)

通过 GitHub 按提交读取并校验源文件内容，合入 8810155 的树池、后巷和运营布景，1d71ca5 的补光端点和 0301718 的 LUNA 托臂。Git 传输未能取得三个提交对象，集成历史按源文件同步。未修改其余美术默认值。首轮和本轮超过 5 级的差异均按授权记录在集成分支。

- 重编 SolarwerkEditor，环境和补光版本通过 UnrealBuildTool。托臂、接线和试用展示改动按同一套 Win64 Development 编译参数重编 SolarArt、SolarTestBench、SolarCapture 并重新链接。UE 实拍均为 1920 × 1080。
- 本轮新增 36 张布景和默认对照、07 扩容、4 张产品、20 张近景，共 61 张复拍。图册含首轮保留项共 232 张。产品为质量 90 的 JPEG，室内、近景、环境和界面仍为 PNG。02、04 在 [Standard](../umwelt/Standard/) 中。
- 两种交流耦合试用柜保留住宅微逆并独立接交流。重新运行 LabPassTests、CheckProductOverlaps、产品尺寸复算与树木几何检查。下方 67 项回归及全量编译是首轮结果，本轮按触及的功能复验。
- 布景拍摄命令见[环境说明](../umwelt/README.md)。指定 `-SolarCapture=produkte -SolarPortraitCheck` 只拍 05、40 两组。重拍原问题用 [overlap-reference.csv](../produkte/overlap-reference.csv)，重拍最新十组用 [overlap-close.csv](../produkte/overlap-close.csv)，启动前在工程根目录保存为 `overlap-close.csv`。

## 首轮交付和检查范围

在 `codex/integration-b47839d` 上，沿用本地住宅美术与能量模型的合并点 985840c，两个父提交为 3c8dfa6 和 6342a25。经 GitHub 读取 3c8dfa6 至 b47839d 的变更，合入对应源码、方向参考和第 6 节补充。由于 Git 传输不可用，b47839d 采用文件级同步，未将它登记为本地合并父节点。tree.json 由该版 MakeTrees.py 生成。未合并 main，未改 VERSION、存档结构、默认画面字段或界面色板，未打标签。

| 检查 | 结果 |
|---|---|
| UE 5.9.0 Win64 Development | SolarwerkEditor 编译、链接和元数据写入成功，另完成 17 个游戏及生成单元的全量编译。资产模块已构建。未制作 Shipping 安装包。|
| 回归 | Windows MSVC 共 67 项通过。含独立执行的网充、全年对账、两组手机测试和语言测试。覆盖逐路、AC 线路、旋转与铺满、跳过安装、旧档、部件和材质。|
| 扩展回归 | 1,738 个站点的存档、PDF、园区与 A/B/C 组合通过。60 条全年天气曲线共 21,900 天，AC/DC 与 JS 峰值绝对误差均小于 6 × 10⁻¹³。|
| 画面 | 01–10 已对照，05 清晨与两张 19:30 仍有超限项，详见[差异报告](bildvergleich.md)。保留原始实拍。|

同机编译和采集曾触发 Windows 提交内存不足，报 C3859、C1076。改成串行构建后通过。诊断代码修正了爬梯预设、智能电表第四步、夕阳表面传参、产品取景距离和穿模近景角度。原美术提交中的产品表面和树木形状未经另行修改。

## 逐路与 AC 验收

进入布线，SunEnergyXT 500 配四块 Jolywood 500，按 J 切换第一路接法的试算，未参与的组件保持单路。试算不写回连接和存档。下列年损失为游戏输入模型的模拟值。

| 画面 | 引擎校验结果 |
|---|---|
| [正常](Normal.png) | 第一路 1 块，模拟损失 0 |
| [受限](Series.png) | 第一路串联 2 块，Vmp 72.86 V，高于 60 V 工作上限 |
| [不安全](Parallel.png) | 第一路并联 2 块，超出通道电流限制，不能继续 |
| [超过 10%](Loss.png) | 串联用例的全年损失约 1,035 kWh，49.832% |
| [Zendure 8 m](Zendure8.png) | 提示店内没有对应成品线，路径可用，无加购 |
| [Anker 12 m](Anker12.png) | 选用 15 m 线，报价增加 37.90 欧元。截图中提示加购，金额取自报价记录 |
| [Anker 16 m](Anker16.png) | 禁止确认，至少缩短 1 m |
| [电池温度](10-settings.png) | 设置页底部的 T 键或点击开关，仅当前会话 |

## 交互回归入口

- 组件规划时按 T 旋转当前组件 90°，M 尝试铺满当前表面，Y 切换正交 2D 和透视 3D。保留现有控件入口。铺满会避开障碍，受设备、接线、组件数量与表面约束。若四路的 SunEnergyXT 搭配 Jolywood，面积虽可容纳八块，也只放四块。混合表面、园区和已进入安装的状态不强行重排。
- 安装阶段按 X 可跳至完成并播放一次烟花。重复的演示镜头去重，已付费用和首次奖励仍按原流程记账。运营页进入 Optimieren 查看改前改后两列。
- Solar-App 的 Speicher 页打开 Netzladen vergleichen 可查看同一户的三种全年结果。智能策略按日比较，只有扣除 AC 往返损耗后仍有正收益才额外网充。定时按用户给定窗口执行。比较不改实况账单。
- AC 与逐路检测文字及相关功能共补充 95 条语言键。德语和已有的英语、丹麦语、西班牙语、法语、匈牙利语、意大利语、荷兰语、波兰语、葡萄牙语、罗马尼亚语、乌克兰语均纳入回归。未逐语言拍摄每一种屏幕尺寸。

## 复拍

用项目的 UnrealEditor-Cmd 离屏游戏模式，参数为 `-game -unattended -corelimit=4 -nosound -RenderOffscreen -windowed -ForceRes -ResX=1920 -ResY=1080`。以 `-SolarCapture=` 选择 `pruefung`、`abnahme`、`umwelt`、`produkte`、`innen` 或 `ueberschneidung`。每次使用独立的临时 UserDir。树景另加相应的 `-SolarUmgebung=`，默认不设。穿模近景先放置 [overlap-close.csv](../produkte/overlap-close.csv) 到临时工程根目录。09 使用 `-SolarCapture=phone -SolarSetupMeter` 独立复拍，避免沿用爬梯镜头俯角。04、05 的单独启动参数和三通道对照方法见[差异报告](bildvergleich.md)。
