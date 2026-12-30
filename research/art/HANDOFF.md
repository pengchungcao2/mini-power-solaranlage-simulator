# 1.008 技术交接

基于 bd48c5e。仅供 codex/tech-base 评审，保留原版本号和存档格式。没有修改美术资产、界面布局或个人存档。所有存档测试都使用新建的临时目录。

[原生测试摘要](TESTS.txt) · [基线图及机位](baseline/frames.csv) · [三栏视角](baseline/comparison-cameras.csv)

## 1 · Huawei MAP0

在 Windows x64、MSVC 14.44、C++20 下，以 UE5/Tests/TestModel.cmd 中 ArchiveTests 的源文件组合构建，开启断言。运行 SolarArchiveTests.exe --map-loop。每轮执行原来的 28 组存取、再保存逐字节相等、拒绝错误功率、升级和重载检查，再让一个允许读、写、删除共享的只读句柄持有上一代 .bak，写入下一代，核对备份字节等于写入前的主档。

- 对照组仅持有主档、同内容再存，10 轮通过。旧轮换路径在持有备份时两次独立运行均报 Assertion failed: loaded.store(path)。文件内容一致无法证明替换操作成功。
- 旧路径对已打开的备份使用普通 rename，Windows 会拒绝替换。新路径先要求原文件允许 DELETE 访问，再使用 FileRenameInfoEx 和 POSIX 替换语义，让兼容读者继续读取旧文件。保留拒绝删除共享、只读主档、并发锁、过期选择及回滚检查。无重试，无放宽断言。
- 修改后 10 轮共 280 组，另跑完整 ArchiveTests 通过。原 1.008 故障没有系统错误码或文件句柄跟踪，无法单凭哈希认定当时也是同一外部读者。仍需在不支持扩展重命名的文件系统上验证兼容性。

## 2 · 手动换口

用 MSVC /std:c++20 /utf-8 /EHsc /permissive- /W4 /WX /Od /Gy /Gw /DUE_BUILD_DEVELOPMENT=1 编译 UE5/Tests/JacketTests.cpp，链接 /OPT:REF，运行 JacketTests.exe --manual-446。复用原有 examine 对实体线束和安装件的检查。瓦屋顶，设备 4，板型 0，遍历每块板和每个相对换口步长，含原位对照。

|板数|运行|失败|
|---|---:|---:|
|9|81|0|
|10|100|0|
|11|121|0|
|12|144|0|

446/446 接受，失败组为空。9,576 条支线、3,568 条主线无碰撞，22,720 个端点无断点，缺失安装件为 0。未改走线代码。历史 14 组均已覆盖，以下为零基 (panel, by)。

- 11 块板 (0,7) (0,10) (1,10) (2,4) (3,1) (8,1) (9,6) (10,5)
- 12 块板 (0,2) (4,10) (7,1) (9,9) (10,3) (11,11)

## 3 · 中文说明

原有 21 个不同的失效相对目标，共 22 处引用。去掉仓库未收录的早期下载、录像和图片入口，保留操作说明，技术说明链接到对应实现和测试。按 Git 跟踪文件检查剩余相对路径。Windows 界面列出 12 种语言，技术及报价 PDF 仍为德语。node tools/version.mjs check 返回 1.008。

## 4 · 风格预设

在 UE5/Config/DefaultGame.ini 添加 [SolarStyle.名称]，以 -SolarStyle=名称 启动。Default 或省略参数保留现值，Baseline 是等值示例。未知名称记录警告。新字段按需覆盖，未填写时使用现有值。现有本机调色工具的源码替换入口已同步。参数只参与画面处理，未调整光伏计算。

|键|含义|
|---|---|
|SunGain / SkyGain / SunWidth / ContactCm|阳光和天光倍率、光源角度、接触阴影厘米数|
|FogGain / FogReach / VolumeGain|雾浓度、起始距离、体积散射倍率|
|ExposureEV / WhiteK / SatGain / ContrastGain|曝光补偿、色温、饱和度、对比度|
|BloomGain / VignetteGain / AoGain / GiGain|泛光、暗角、环境光遮蔽、间接光倍率|
|RoughnessGain / FovOffset / FocusM / Aperture|设备表面粗糙度、视角偏移、对焦距离、光圈。场景范围和原值见 SolarLookFields.inl|
|HudInk / HudPanel / HudSub / HudEdge / HudTeal / HudSnow / HudSoft / HudCoinGold / HudGold / HudMint / HudDim|六位 sRGB 十六进制，不含 #，沿用各自透明度|
|HudCut / HudFontScale|面板切角系数 0.74，字体缩放 0.636。保持设备示意图及圆形控件几何|
|HudFace0 / HudFace1 / HudFace2|正文、粗体、展示字体。索引 0、1、2 对应内置 Manrope SemiBold、Manrope ExtraBold、Barlow Condensed Bold Italic|
|NoticeSeconds / BannerSeconds|普通提示停留 2.25 秒，结算横幅 2.35 秒。其余独立控件和玩法计时未改|

## 5 · 截图

tools/Capture-Baseline.ps1 默认使用 UE 5.9 编辑器的游戏模式，也可将 -Editor 指向已构建的 Development 游戏程序。每个画面在独立进程中离屏渲染，保留所需游戏 HUD，不显示编辑器或桌面。脚本要求全部 7 帧均为 1920×1080，拒绝覆盖已有基线。frames.csv 记录世界坐标厘米、相机俯仰与偏航、水平 FOV、从场景指向太阳的高度角和 UE 世界偏航角，角度均为度。清晨采用模拟时间 2027-06-15 06:24。对比画面另由 comparison-cameras.csv 记录三列的实际渲染相机。

### 实机复核与边界

- 使用本机 1.008 的 Win64 Development 构建缓存、既有烹饪资源和 UE 5.9.0-61469031，隔离重编、链接运行模块。没有完成干净的 Editor 全量构建。运行时未读写个人游戏目录。未生成发行包。
- 逐张预览 [主菜单](baseline/01-menu.png)、[设备选择](baseline/02-equipment.png)、[爬梯](baseline/03-ladder.png)、[结算](baseline/04-score.png)、[清晨](baseline/05-morning.png)、[三方案](baseline/06-comparison.png)、[扩容](baseline/07-expansion.png)。七张均检查 PNG 签名、尺寸及结束块。首轮三栏预览在渲染资源就绪前被冻结，现已在预热期间重新采样，单独复拍该帧。对比使用模拟正午，三列使用相同机位。
- 原 1.008 Windows 程序与 Default 的菜单相机均为 (-865, 401, 1076.98) cm，水平 FOV 63°。全图 6,220,800 个 RGB 通道的平均绝对差为 0.1802/255，同分支两次渲染为 0.1683/255。在隔离 Game.ini 加载 -SolarStyle=Baseline 也完成实拍，同 Default 平均绝对差 0.1967/255。未证明逐像素相同，其余六帧未与旧程序做逐帧差分。
- 该机原版和新版本离屏渲染都在 Slate 关闭阶段停滞。脚本确认完成标记并等待 10 秒，若已注销 Slate 用户仍未退出，则警告并结束本次启动的子进程。不能将截图成功视为自然退出通过。已有基线时请在新的干净输出目录复测，避免覆盖已批准画面。
- 仅对已接入的共用 HUD 参数提供覆盖。图标、局部绘制色、个别固定半径及独立动效仍在各控件中，未自行调整。后续新字体或新增美术资产需要另行提供。

## 6 · Steam Shipping

见 [Shipping 技术清单](SHIPPING.md)。只做源码和已有说明复核，未执行打包或上传。
