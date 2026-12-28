# Wohnlicht 与 Klassik 实机验收

Windows · 2026-12-28 · [源码 86e4049](https://github.com/pengchungcao2/mini-power-solaranlage-simulator/commit/86e4049bac3e2ff478ae4edded63d0e1e0224ce1) · 1920 × 1080 · 德语 HUD

Win64 Development 增量编译、链接通过。UE 5.9.0（61469031），MSVC 14.44.35207。复用已有的引擎对象和已烘焙资源，重新编译 9 个项目编译单元，未修改源码、界面、预设或目标图。此轮未构建 Shipping。

Wohnlicht 使用无风格参数的默认值，Klassik 使用 `-SolarStyle=Klassik`。七组相机位置、俯仰、朝向、水平 FOV、太阳角度和三方案的分栏相机参数逐项相同。17 张原始 PNG 均经解码、尺寸、CRC 和 SHA-256 检查，无重复、无缺失材质报告。

## 逐图对照

点击机位名称或对应风格查看原图。表中数字为帧时间中位数 / P95，单位为 ms。

| Wohnlicht 原图 | Wohnlicht | Klassik 原图 | Klassik | Wohnlicht 可读性与画面 |
| --- | ---: | --- | ---: | --- |
| [01-menu](wohnlicht/01-menu.png) | 55.92 / 71.47 | [对照](klassik/01-menu.png) | 43.37 / 58.69 | 白色主标题左半段落在浅墙与窗框上，主要靠字影区分。 |
| [02-equipment](wohnlicht/02-equipment.png) | 44.34 / 62.87 | [对照](klassik/02-equipment.png) | 47.35 / 58.52 | 远山有雾，近邻窗框和瓦纹仍清晰。白墙和阴影都高于目标亮度，见下方取样。 |
| [03-ladder](wohnlicht/03-ladder.png) | 63.21 / 77.61 | [对照](klassik/03-ladder.png) | 45.32 / 58.87 | 梯子右侧立柱的受光边缘和白色檐板接近，局部轮廓较弱。 |
| [04-score](wohnlicht/04-score.png) | 48.68 / 68.60 | [对照](klassik/04-score.png) | 47.57 / 56.54 | 彩纸覆盖结算卡片，截图中有碎片穿过节省金额的小数部分。 |
| [05-morning](wohnlicht/05-morning.png) | 45.32 / 57.58 | [对照](klassik/05-morning.png) | 30.37 / 50.76 | 06:24 逆光处，顶部白色按钮边缘与亮背景相融，文字仍可读。 |
| [06-comparison](wohnlicht/06-comparison.png) | 51.92 / 118.12 | [对照](klassik/06-comparison.png) | 49.80 / 185.91 | **文字难以辨认。** 深色底上出现深色标题、时钟、设备选择项和功率数字。Klassik 同一位置可读。 |
| [07-expansion](wohnlicht/07-expansion.png) | 45.99 / 59.15 | [对照](klassik/07-expansion.png) | 45.57 / 53.57 | 红瓦线条透过右侧卡片，干扰重量、余款和底部说明等小字。 |
| [08-phone](wohnlicht/08-phone.png) | 43.07 / 55.59 | — | — | **文字难以辨认。** Gateway offline 下的三个深色选项只能清楚看见编号。 |
| [09-meter](wohnlicht/09-meter.png) | 42.38 / 48.72 | — | — | Smart Meter 读数确认页的图示、读数、答案清楚，右上角当前步骤「04 Wert prüfen」的浅蓝字较淡。 |
| [10-settings](wohnlicht/10-settings.png) | 53.79 / 67.12 | — | — | 音量、画质和语言项可读，Esc 和底部说明相对偏淡。 |

优先检查 [SolarTestBench.cpp](../../../UE5/Source/Solarwerk/SolarTestBench.cpp) 的深色底与标题、读数所用的 Snow，以及 [SolarPhonePanel.inl](../../../UE5/Source/Solarwerk/SolarPhonePanel.inl) 的 Deep 按钮底与 Snow 文字。

## 帧时间与曝光

按七个共同机位各 60 帧合并统计，每种风格 420 帧。三张额外界面图只列单项，不计入两套对照。

| 风格 | 中位数 | P95 | 最大值 | 超过 50 ms |
| --- | ---: | ---: | ---: | ---: |
| Wohnlicht | 50.217 ms | 73.803 ms | 788.898 ms | 214 / 420 |
| Klassik | 45.040 ms | 58.377 ms | 692.386 ms | 109 / 420 |

两组最大值均来自 06 三方案对比。同期日志出现 PSO 创建卡顿和预缓存未命中，保留了慢帧。单次离屏测量包含启动阶段的渲染开销，Klassik 第 7 个机位与本地诊断工具编译有短暂重叠。不能仅据此认定风格本身造成性能差异。

17 次曝光探针日志均为 `clipped=0`。主视口记录范围约 0 至 11.186 EV，配置范围为 −4 至 +16 EV。三方案只读取主视口，未对三个子画面各自测光。探针结果只说明曝光值没有触及限位。PNG 的纯白和近白占比包含 HUD，不能据此判定场景高光裁切。

02 设备页按截图左上角为原点，取受光墙面 [944,1004) × [510,570) 和阴影面 [796,817) × [478,520)。以显示空间 (0.2126 R + 0.7152 G + 0.0722 B) / 255 估算亮度，取区域均值。Wohnlicht 受光面 93.9%，阴影 45.6%，阴影为受光面 48.5%，偏冷。目标分别为 85–90% 和 35–45%。Klassik 受光面 93.8%，阴影比例 40.5%。

## 采集与证据

- RTX 5070 Laptop GPU，D3D12，`-RenderOffscreen -windowed -ForceRes -ResX=1920 -ResY=1080 -corelimit=4 -SolarExposureCheck`。每次启动使用独立的临时 UserDir，Game.ini 从目标提交的 DefaultGame.ini 提取 Klassik 配置节。
- 编译验证后，另用本地诊断版截图入口采样帧间隔，并进入电表面板和设置页。诊断入口未提交，游戏 HUD 和渲染逻辑沿用原编译结果。每张图取截图请求前最后 60 个连续 Tick 的实际间隔，含渲染等待，排除 PNG 写盘。P95 取升序第 57 个值。该数据不代表 GPU 单帧耗时或发行版性能。
- 17 次均记录截图完成并输出 PNG 和 CSV。Slate 销毁后等待 3 秒进程仍未自行退出，采集器结束了对应的测试子进程。自然退出仍待检查。
- [逐帧数据，共 1,020 行](timings.csv) · [Wohnlicht 参数和校验值](wohnlicht/frames.csv) · [Klassik 参数和校验值](klassik/frames.csv)
- 三方案分栏镜头参数见 [Wohnlicht](wohnlicht/comparison-cameras.csv) 和 [Klassik](klassik/comparison-cameras.csv)。位置单位 cm，角度单位为度。
