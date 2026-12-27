# Mini Power Solaranlage Simulator 2027 · 离线试玩版

[双击运行单文件网页版](Mini-Power-Solaranlage-Simulator-2027-Web.html)　[首屏](evidence/fence-career-menu.jpg)　[屋顶排布](evidence/roof-layout.jpg)　[2D 走线](evidence/2d-route.jpg)

在 Windows 上用浏览器直接打开上面的 HTML 即可。所有图形、字体、数据和游戏操作音效都在文件里面。无需安装、登录、联网或启动服务器。只使用虚拟预算和金币。

## 快速开始

- **Freies Spiel** 是自由模式。选房型和安装位置，按 **Module auswählen** 选板，按 **Frei anordnen** 排布。推荐先试 1 块板的围栏。
- **Herausforderung** 有 6 个按顺序解锁的关卡。首关 **Gartenzaun** 从围栏开始，达到 70 分可前进。
- **Münzen einlösen** 用金币兑换辅助工具和设备。初次游玩没有金币，完成项目后再来兑换。
- 初次试装可选 HMS，再挑选标有数字的位置，使用自动布线并接受建议。勾选核对清单后按 **Im Spiel kaufen**。点击模拟手机内的发货消息，选 **Zum Auspacken** 跳过送货动画，依次开四箱，然后按指引安装。
- 点击画面按钮即可游玩。首页用 ↑ ↓ 和 Enter 选择。安装时短按 E 可辅助升降或紧固，用方向键对齐。Esc 返回或打开暂停菜单。
- 画面吃力时回到首页，按 **2** 选择简化的 2D 视图。按 **3** 恢复自动图形选择。切换可能刷新页面。没有 WebGL 2 时自动使用 2D。正在运行时如丢失 3D 环境，点击 **Mit 2D-Ansicht starten** 重新打开，再进原模式按 **Fortsetzen** 接续已保存的进度。

## 电表教学

1. 在自由排布、选择或放置设备、核对清单时，点 **Zähler wechseln** 或按 **Z** 切换无线表和 LAN 表。两者都包含在套餐内。选择 Solarbank 3 或 4 后，无线表显示为 **Anker SOLIX Smart Meter Gen 2**，其他方案使用独立模拟表。
2. 采购页换表后需重新勾选核对。模拟支付后锁定选择。送货后在第三箱 **Technik + Smart Meter** 核对型号。
3. 安装完成后、发电验收前，会出现四步教学。按 **E** 或点击按钮推进，用退格键返回上一步。游戏只展示闭合表柜和专业电工交接，再模拟配对，不包含实际接线步骤。
4. 阅读供电图后，点击答案或按数字 **1**、**2**。答错会提示再试，答对后继续最后的检查。

[手机采购清单](evidence/balcony-mobile-order.jpg)　[第三箱](evidence/balcony-mobile-meter-box.jpg)　[模拟配对](evidence/balcony-mobile-meter-pair.jpg)　[读数挑战](evidence/fence-plan-meter-quiz.jpg)

## 范围

独立保留原网页版的关卡、排布、布线、采购、配送、安装、模拟发电和 Solar-App。降低贴图、远景、阴影和反射负载。2D 视图用示意图表示场景和线路，简化工具、动作、室内和周边景物。电表配对与读数属于游戏模拟。游戏不读取真实电表、不调用厂商 App，也不提供施工指导。升级前已支付的试玩版存档沿用原收据，新项目会包含电表。

试玩版使用独立本地存档，与 Windows 版和原网页互不覆盖。请用同一浏览器、同一路径继续。隐私模式、关闭本地存储、移走文件或清除站点数据可能影响存档。

## 本机验证

在本机 Chrome 无头浏览器通过 file 协议打开，断网测试。以下为项目样本，未逐关通关，也未用实体手机或独显测帧率。

| 测试 | 结果 | 记录 |
| --- | --- | --- |
| 1440 × 900 软件 WebGL 2，挑战围栏 | HMS + LAN 表，100 分，兑换后余额 34 | [数据](evidence/fence-career-result.json) |
| 390 × 844 仿真触屏，软件 WebGL 2，自由阳台 | Solarbank 4 + Gen 2，100 分，兑换后余额 133 | [数据](evidence/balcony-mobile-result.json) |
| 禁用 WebGL，自由围栏 | HMS + 无线表，100 分，兑换后余额 31 | [数据](evidence/fence-plan-result.json) |
| 4 块屋顶配 Solarbank 4，强制丢失图形上下文 | 2D 恢复支付后的原进度与收据 | [数据](evidence/smoke.json) |

三条通关测试均含采购前切换电表、付款后锁定、开箱中途刷新续玩、第三箱清单核对、退回教学上一步、故意答错和正确解答、结算、昼夜对比、月报、模拟手机及金币兑换。挑战围栏还在模拟配对界面刷新续玩。记录里的 startup 为自动化浏览器打开页面后检查到菜单时的毫秒读数，不含进入 3D 场景的时间。

维护时可在本目录用现有 Node 环境运行 `node build.mjs`。打包读取上级目录已有的网页源码、资源与项目首屏画面。用 `node smoke.cjs`、`node verify.cjs fence career`、`node verify.cjs balcony mobile` 和 `node verify.cjs fence plan` 复查。

