# Mini Power · Solaranlage Simulator 2027

**版本 1.014**　[下载游戏与历史版本](https://github.com/pengchungcao2/mini-power-solaranlage-simulator/releases) · [更新记录](CHANGELOG.md) · [操作指南](setup/SPIELSTART.txt) · [Mini Power 官网](https://miniminipower.com/)

这是 Mini Power 的光伏安装与家庭储能模拟游戏。玩家可以按自己的住宅规划光伏系统，动手安装，再用相同的天气和用电条件比较不同设备组合，了解哪些投入可能省电、什么时候可能回本。项目含 Windows 三维版和可离线打开的网页版。

[分钟模拟与结账核对](research/spec/minute-validation-1012.md) · [新增机型的测量来源](research/spec/lab-comparison-1011.md) · [德国住宅用电数据复核（德语）](research/spec/load-validation-1011.md)

## Windows 版首次使用

首次启动可先选语言、按 F10 设置画面、声音、收货国家和电价，再选择是否需要逐页提示。箭头指向实际操作位置。点击高亮入口打开功能，右方向键查看下一条，Esc 收起当前提示。主菜单按 F2 可重看介绍或切换提示。送货车到达前按空格可跳过运输动画，保留拆包和接线。

在运行界面按 U 进入周边编辑。移动树木或邻房时，对照同一时刻的功率和直射光遮挡率。散射光、反射光和逆变器限功率都会影响结果，遮挡率不能直接当作发电损失率。

## 用一套房子试几种方案

1. 选择住宅或公寓，调整屋面、天窗、烟囱、室内空间和 AC 接入点。
2. 摆放光伏板，选择支架、微逆或储能，检查电表兼容性、线长和材料费用。
3. 在游戏中收货、拆包、安装与接线。保存方案，查看每块板在不同时间的表现。
4. 比较增配一块板、优化器或附加电池前后的发电量、自用量、用电开支和预计回本时间。也可以解锁历史机型和大型光伏园区。
5. 有实际需求时，导出德语材料清单，自行打开 [Mini Power 询价页](https://miniminipower.com/pages/angebotsanfrage#solarwerk) 或准备邮件。跳转不会自动发送存档或下单。

游戏中的收益和发电量为模拟值。单独标注的电表及 OpenDTU 读数来自用户选择的数据源。发电模型应用一次 0.945 校准系数。站点、遮挡、用电时段和设备参数都会影响结果。涉及电气接入时须由专业人员核实。游戏中的确认流程没有现实签字或审批效力。

### 在 Windows 版调整已装组件

进入 **Optimieren → Modul versetzen**，选择已有组件，可以移动位置、改地点和房屋朝向、调整当前安装面的倾角，确认前先看预计年发电量变化。平屋顶和花园支架还可以单独调组件朝向。倾角每步 5°，按住 Shift 每步 1°。平屋顶和花园支架允许 10°–45°，阳台允许 60°–90°，坡屋顶支架相对屋面最多上调或下调 15°，最低 10°。这只是模拟范围，不能证明实物支架能按该角度安全固定。

有双面率资料且背面有空间时，可开关 **Rückseitenertrag**，保持其他参数相同再比较。实际增量受安装距离、周围墙面、地面和限功率影响，详见[实测复盘和局限](research/spec/measurement-calibration.md#背面发电遮挡与多朝向复核)。

1.012 可读取原有存档。自定义支架角度和背面开关使用原有角度字段的扩展编码，写入这些设置后需用新版读取。换机请把同名地点和历史日账伴随文件一起复制。要回到旧版，请先保留一份原存档。

### Windows 版怎样用自己的数据比较

- 在推荐页输入年用电量、逐个选家电，或导入[一整年的家庭用电记录](setup/Beispiele/Mini-Power-Lastprofil-DE.txt)。支持 1、5、10、15、20、30 和 60 分钟间隔。用每段 Wh、kWh 或明确标注的平均 W。只有电网购电量时，无法分离已有光伏的自用电。
- 推荐和从推荐打开的规划预览使用同一份用电曲线和合同参数。进入运行模式后按屋内家电和日程结算。读档不会恢复导入的私人数据。
- 自由比较页点 A、B、C 的机型名。左选位置，右选机型，点「Übernehmen」。首页「Geräteauswahl」在「Münzen einlösen」上方，也可以按 K 打开。点击产品图切换，默认勾选 12 款，可勾选全部已解锁机型。按 Enter 保存，按 Esc 取消。推荐和比较会检查板数、输入和解锁条件。已安装的系统仍保留为比较基准。可用游戏币解锁「Weitere Marken」和「Ruhmeshalle」。[新增机型、实测来源与假设](research/spec/lab-comparison-1011.md)。
- 点「OpenDTU」可选[示例 JSON](setup/Beispiele/OpenDTU-Beispiel.json)或输入可信家庭网络内的私有 IPv4 地址，手动请求一次 [OpenDTU 状态接口](https://github.com/tbnobody/OpenDTU-docs/blob/master/docs/firmware/web_api.md)。无扫描、无写入、无登录。只在天气和时刻相近时对照相同安装的交流输出。含储能的交流净功率还受充放电影响。
- 在运行总览按 **R**，到 `Windows/Solarwerk/Saved/Berichte` 取 PDF、CSV 和 PNG。PNG 便于分享，省略地点和作息。报告和表格含更多明细，分享前请自行核对。

### Solarbank Max 与 Max AC

- 新装时，给 8 至 20 块合适的组件选择 **Solarbank Max（AE111）**。游戏按组串分配光伏输入。8 块使用两串，9 至 20 块使用三串。
- 已有兼容微逆时，在 **Nachrüsten** 里选择 **Solarbank Max AC（A17E2）**。微逆和光伏线路保留，电池从交流侧获取余电。
- 两款基础容量均为 7 kWh。按安装位置选择 0 至 5 块 BP7000，最高 42 kWh。AE111 的专用壁挂底座最多承载 3 块附加电池。A17E2 采用落地或合适的承托底座。游戏中的支撑架和连接动画为示意，实际选型以 [AE111 手册](https://support.ankersolix.com/s/articlemanual?pn=AE111) 和 [A17E2 手册](https://support.ankersolix.com/s/articlemanual?pn=A17E2) 为准。

## 获取游戏

[1.011](https://github.com/pengchungcao2/mini-power-solaranlage-simulator/releases/tag/1.011) 仅发布 Windows x64 版，附件为 `Mini-Power-1.011-Windows.zip` 和 `SHA256SUMS.txt`。下载 Windows 压缩包后完整解压，运行 `Windows/Solarwerk.exe`。如需离线网页版，请使用 [1.008](https://github.com/pengchungcao2/mini-power-solaranlage-simulator/releases/tag/1.008) 的 HTML。源码压缩包不含已编译的 Windows 程序。切换版本前备份 `Windows/Solarwerk/Saved/SaveGames`，网页版在原浏览器导出存档。

1.011 的附件可在下载目录执行 `Get-FileHash .\Mini-Power-1.011-Windows.zip -Algorithm SHA256`，与 `SHA256SUMS.txt` 中的值核对。包含离线 HTML 的整套备份核验脚本适用于此前的双平台发布包。

游戏界面提供德语、英语、丹麦语、西班牙语、法语、匈牙利语、意大利语、荷兰语、波兰语、葡萄牙语（葡萄牙）、罗马尼亚语和乌克兰语。产品名称、型号及玩家输入保留原文。Windows 从主页或 F10 切换，网页版从主页或设置切换。技术报告和询价 PDF 仍使用德语。

## 气象数据与年度模拟

游戏内“地点”可选德国十城和欧洲二十城。柏林、汉堡、慕尼黑同时出现在两个列表，合计 27 个独立城市。输入经纬度后先匹配 5 公里内的预设城市，其他位置取 46 × 37 个 1° 格点或九个外围区域的参考点。格网范围为 11°W 至 35°E、34°N 至 71°N，按西北至东南顺序编号，覆盖矩形内的海面和非欧盟地区。时区与夏令时按参考点近似。

自动天气使用 [NASA POWER 日数据](https://power.larc.nasa.gov/docs/services/api/temporal/daily/) 的 2021–2025 同日平均。每天记录水平面总辐照、散射辐照、气温和降水，按太阳轨迹估计日内分布。2 月 29 日沿用 2 月 28 日。阴雨雪是日数据推算的场景表现，无法还原某天哪一分钟下雨。太阳能板方位、倾角、遮挡、设备限功率和电池可用空间会分别影响产电和自用。

数据表已随源码提供，正常构建无须联网。更新原始数据按以下顺序运行。前两步可加 `--offline` 复用本地缓存，第二步另加 `--check` 可只核验。生成器会验证城市表、格点顺序、数据单位、缺测值和日期，散射量不会高于总量。

```powershell
python tools/weather-region.py
python tools/weather-normal.py
node tools/weather-climate.mjs
node UE5/Tests/SyncEnergy.mjs --climate
node UE5/Tests/SyncEnergy.mjs --check
```

[城市对照](UE5/Tests/CityPair.cpp)用相同的屋顶、设备和负载运行两个完整年度。[跨端对照](UE5/Tests/WeatherParity.cpp)的标准输出传给 `node UE5/Tests/WeatherParity.mjs` 可核验每日 AC 和可供充电的余量。仅供本机开发的[调参工具](tools/local-preview/README.md)与普通玩家包分开构建。

## 从源码重建

| 目录 | 内容 |
| --- | --- |
| [UE5](UE5/) | Unreal Engine 原生游戏、几何与物理模拟、材质、音频、原始资源、自动化测试 |
| [src](src/) · [public](public/) | 浏览器模拟、界面、翻译、三维场景和静态资源 |
| [web-trial-20261225](web-trial-20261225/) | 离线网页版打包和兼容模式 |
| [tests](tests/) · [research](research/) | 回归测试与构建、回归所需的输入样本 |
| [setup](setup/) | 用户指南、兼容启动脚本及独立的 Steam 准备资料 |
| [tools](tools/) | 版号检查、递增、备份验证和 GitHub 同步工具 |

在项目根目录执行以下命令。已验证的开发环境为 Windows x64、Node.js 24 和 npm。浏览器测试另需本机 Chrome。

```powershell
npm ci
node web-trial-20261225/build.mjs
node --test --test-concurrency=2 tests/*.mjs
```

生成的单文件位于 `web-trial-20261225/Mini-Power-Solaranlage-Simulator-2027-Web.html`。需要实验室版时在构建命令后加 `--labor`。开发预览可使用 `npm run build` 和 `npm start`。

Windows 工程使用 Unreal Engine 5.9、Visual Studio 2022 C++ 工具链和 Windows SDK。将工程放在可写的短路径下，运行 `UE5/Play.cmd`，或把 UE 安装根目录作为首个参数传入。安装包使用 Win64 Development。Steam 的 Shipping 工程单独构建，不能将含调试信息的本地试玩包直接发布到 Steam。

## 版本与使用边界

[VERSION](VERSION) 是对外版号。首版 1.000，后续为 1.001、1.002，依此递增。每次完整交付对应一个不可复用的 Git 标签和一条 GitHub Release。

在 Windows 上双击 [verify-backup.cmd](tools/verify-backup.cmd)，即可核对当前版本的本地备份和 GitHub 附件。默认读取 `%USERPROFILE%\SolarwerkRuntime\Kraftwerk\Dreifach\Backups\<版号>`，也可以把版本备份目录拖到脚本上。需要通过 HTTPS 克隆本仓库，并备好 Git、Node.js、PowerShell 7 和已登录的 GitHub CLI。

命令行使用 `node tools/sync-release.mjs "<当前版本备份目录>" --verify`。核验只读检查源码备份、版本标签、安装包、网页版和 GitHub 附件，不补写缺失文件或上传内容。

本仓库已公开。经授权对外发布时，完成[交付检查](AGENTS.md)后，在同步命令末尾追加 `--public=<实际版号>`。省略该参数只允许向私有仓库同步。请勿上传个人存档、账号凭据、客户资料、引擎安装文件或中间产物。使用第三方素材须遵循[授权说明](THIRD-PARTY.txt)。Steam 发行另行检查授权、平台政策及审核状态。
