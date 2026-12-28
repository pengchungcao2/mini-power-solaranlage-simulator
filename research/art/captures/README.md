# 第三轮实机验收 · Wohnlicht

[源码 1a632ae](https://github.com/pengchungcao2/mini-power-solaranlage-simulator/commit/1a632aee1ae61209532ebe88da0595f982e12abd) · Windows · 2026-12-28 · 德语 HUD · 1920 × 1080

Win64 Development 增量编译、链接通过。没有语法修正。UE 5.9.0（61469031），MSVC 14.44.35207，复用引擎与已烘焙资源。九个项目编译单元覆盖本次改动的五个源码和头文件。默认版 10 张，两个试验预设各 3 张，原始 PNG 共 16 张。

[第三轮默认](wohnlicht) · [第一轮报告](https://github.com/pengchungcao2/mini-power-solaranlage-simulator/blob/6f8f12f58b53240d2097631f7a83539015bdd3f5/research/art/captures/README.md) · [第二轮默认](https://github.com/pengchungcao2/mini-power-solaranlage-simulator/blob/d8ef7e2a107132f9f4cb4c0b5d9303109cdcacc1/research/art/captures/wohnlicht/frames.csv) · [场景](scene.csv) · [逐帧耗时](timings.csv)

## 白天选型

**建议以 W3Weich 作为下一次白天试调的起点**。02 与 04 只有这一组的暗部 P05 都达到 45–60，饱和度也都在 60–80。02 的阴影比为 44.7%。仍有两处差距，04 中位数低于下限 6.7 级，02 白墙高于上限 1.4 个百分点。W3Knapp 两个机位的暗部都偏沉。没有一套全达标。

W3Weich 的树荫和设备背面略浅，07 的电缆和瓦缝仍然分得开，没有看到第二轮之前整片泛白的雾感。02 组件内部固定区域 [1080,1245) × [266,308) 共 6930 像素，第二轮、第三轮默认、Weich、Knapp 的亮度中位数依次为 60.6、62.4、64.4、59.6。Weich 略抬黑位，影响小于 06 三个独立视口的补光。

若继续试调，先保留 Weich 的 ShadowGamma 1.22、ShadowLocal 0.75，试 ExposureEV −0.25 配局部高光反差 0.78（现值 0.86），单独复查白墙。前者给 04 中间调留些亮度，后者尝试约束受光面。此组合未实拍，没有改写默认值。时段对照仍用第三轮默认。

## 场景读数

每格依次为 **亮度中位数 / 亮度 P05 / 平均饱和度**。点击数值打开原图。Klassik 为第一轮保存的 1.008 画面对照。W2 数据来自第二轮原片，未用 W3 的新默认值重新解释旧预设。07 用于观察瓦片、线束与设备边缘。

| 预设 | 02 设备 | 04 结算 | 07 扩建 |
| --- | ---: | ---: | --- |
| 本轮要求 | 140–160 / 45–60 / 60–80 | 140–160 / 45–60 / 60–80 | — |
| 白天参考图 | [132.1 / 62.0 / 80.1](../direction/frames/tag-s2.jpg) | [137.9 / 64.6 / 80.5](../direction/frames/tag-s4.jpg) | — |
| Klassik 1.008 历史截图 | [159.8 / 20.6 / 73.5](klassik/02-equipment.png) | [152.6 / 29.9 / 64.8](klassik/04-score.png) | [原图](klassik/07-expansion.png) |
| 第二轮默认 | [150.1 / 22.4 / 72.3](https://github.com/pengchungcao2/mini-power-solaranlage-simulator/blob/d8ef7e2a107132f9f4cb4c0b5d9303109cdcacc1/research/art/captures/wohnlicht/02-equipment.png) | [140.8 / 28.0 / 62.5](https://github.com/pengchungcao2/mini-power-solaranlage-simulator/blob/d8ef7e2a107132f9f4cb4c0b5d9303109cdcacc1/research/art/captures/wohnlicht/04-score.png) | [原图](https://github.com/pengchungcao2/mini-power-solaranlage-simulator/blob/d8ef7e2a107132f9f4cb4c0b5d9303109cdcacc1/research/art/captures/wohnlicht/07-expansion.png) |
| W2Hell | [160.5 / 25.4 / 68.4](w2hell/02-equipment.png) | [151.7 / 32.1 / 59.1](w2hell/04-score.png) | [原图](w2hell/07-expansion.png) |
| 第三轮默认 | [146.1 / 34.4 / 71.2](wohnlicht/02-equipment.png) | [135.8 / 37.6 / 61.9](wohnlicht/04-score.png) | [原图](wohnlicht/07-expansion.png) |
| W3Weich | [144.3 / 46.2 / 69.4](w3weich/02-equipment.png) | [133.3 / 46.2 / 61.1](w3weich/04-score.png) | [原图](w3weich/07-expansion.png) |
| W3Knapp | [145.3 / 26.3 / 73.0](w3knapp/02-equipment.png) | [135.7 / 30.4 / 63.3](w3knapp/04-score.png) | [原图](w3knapp/07-expansion.png) |

## 白墙取样 · 02

| 预设 | 受光面 | 阴影面 | 阴影 / 受光 |
| --- | ---: | ---: | ---: |
| 本轮要求 | 85–90% | — | 40–50% |
| Klassik 1.008 历史截图 | 93.8% | 38.0% | 40.5% |
| 第二轮默认 | 92.3% | 38.0% | 41.1% |
| W2Hell | 93.5% | 41.4% | 44.2% |
| 第三轮默认 | 91.7% | 39.2% | 42.7% |
| W3Weich | 91.4% | 40.9% | 44.7% |
| W3Knapp | 91.7% | 37.4% | 40.8% |

以左上为原点，坐标区间不含右端点。受光面选 [944,1004) × [510,570)，背光面选 [796,817) × [478,520)。百分比为区域平均 Y′ 除以 255。离线图主体为砖墙，固定坐标不能用来比较白墙。

## 06 三方案对比与 08 手机

[06 实机](wohnlicht/06-comparison.png) · [06 参考](../direction/frames/tag-s6.jpg) · [08 实机](wohnlicht/08-phone.png) · [区域读数](roof.csv) · [文字抽样](labels.csv) · [取样脚本](Measure-Panel.ps1)

**默认 06** 主要文字可读，未见白底白字。标题 15.84∶1，暂停按钮 7.03∶1。A、B、C 三列功率小字分别为 4.34、3.21、3.56∶1，橙色最弱。建议加深橙、绿小字，给浅蓝选中块增加边界。下沿橙色说明仍可辨认。

**默认 08** 三个故障选项均为浅蓝底深字，11.60∶1。蓝色圆形序号为 4.85∶1。Gateway offline 为 6.07∶1，最小化为 6.67∶1。红色告警有明确用途，未见突兀的旧深色块。此帧没有覆盖设备告警点和悬停态。

**Klassik 兼容性有回归**。额外实拍 06，标题仍用 #F4FBFF，卡片为 #FFFFFF，对比度仅 1.04∶1。建议给浅色卡片配套固定的深色正文和副字，或为 Klassik 保留深色背景。没有修改 UI。

**屋顶确实偏白**。第三轮 A/B/C 屋瓦均比参考亮约 30 级，平均饱和度低约 61 级。组件也比参考亮约 22 级，样本没有白剪切。在临时 ini 只将 SkyGain 从 1.75 降至 1.10 后，瓦片中位 160.5 → 141.9，组件 104.2 → 91.2。建议下一次只将三分栏 LabFill 的乘数先限在 1.10，正午 30625 → 19250，主场景保持 1.75。若仍偏白再试 0.95。此次对照改变整套天空补光，单改 LabFill 的读数仍需实拍验证。离线图材质不同，继续压曝光无法单独补足陶瓦色度。

| 样本 | 瓦片中位 / P95 / 饱和度 | 组件中位 / P95 / 饱和度 | 任一通道达到 255 的像素数 |
| --- | ---: | ---: | ---: |
| 参考图 | 130.6 / 148.2 / 128.9 | 82.5 / 91.8 / 93.2 | 0 |
| 第二轮默认 A | 162.4 / 171.3 / 67.8 | 84.4 / 88.6 / 120.6 | 0 |
| 第二轮默认 B | 162.4 / 171.3 / 67.8 | 84.4 / 88.6 / 120.6 | 0 |
| 第二轮默认 C | 162.4 / 171.3 / 67.8 | 84.4 / 88.6 / 120.5 | 0 |
| 第三轮默认 A | 160.5 / 169.1 / 68.4 | 104.2 / 106.4 / 96.7 | 0 |
| 第三轮默认 B | 160.5 / 169.1 / 68.4 | 104.2 / 106.5 / 96.7 | 0 |
| 第三轮默认 C | 160.5 / 169.1 / 68.4 | 104.2 / 106.5 / 96.7 | 0 |
| 仅试测 SkyGain 1.10 A | 141.9 / 149.9 / 75.5 | 91.2 / 94.7 / 102.5 | 0 |
| 仅试测 SkyGain 1.10 B | 141.9 / 149.9 / 75.5 | 91.2 / 94.7 / 102.4 | 0 |
| 仅试测 SkyGain 1.10 C | 141.9 / 149.9 / 75.5 | 91.2 / 94.7 / 102.4 | 0 |

屋顶按材质取样，三列使用相同相对坐标，去掉烟囱、标识和边框。参考图房屋几何不同，另在同类材质内部取样。文字为固定框内主背景与重复出现的高对比实色像素的 sRGB 相对亮度比，结合原图目视，不能代表全部状态。另测两张临时 06，仅保存数据，不替换历史 Klassik 机位。

## 调色工具与兼容性

原生 C++ 预览端成功编译、链接，面板生成器原版失败。因此从本次源码直接构建完整工具仍会失败。

- `python -B tools/local-preview/native.py runtime <out> --build <project> --engine <engine>` 使用同版 Win64 对象和 UE 5.9。第一次链接时 SolarArt.cpp.obj 还在编译，出现 LNK1104。等全部对象写完后，原脚本重新编译并链接成功，MSVC 诊断为空。
- `python -B tools/local-preview/native.py companion <out>` 在生成 Fields.cs 前停止。原始错误摘录如下。

```text
    assert abs(index - round(index)) < 1e-4, key
           ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
AssertionError: SunGain
```

原步长 0.05 从 0 无法取到 SunGain 0.72，从 0.135 无法取到 SunWidth 1.60。两个新字段都符合步长。只在临时副本将前两者的步长细化为 0.01 与 0.005，保持所有默认值不变，面板编译成功，19 和 21 字段各自的 SelfTest 均通过。未做 F12、共享内存和游戏联动实测。

旧 19 字段单组和 A/B 测试 JSON 在 21 字段版本中均会报“JSON 格式错误、参数不全或存在重复项。”。仅给测试文件补 ShadowGamma=1、ShadowLocal=1 后导入成功，逐项核对原 19 个值不变。建议显式兼容旧结构，继续拒绝重复键和不完整的新结构。没有改动用户预设。

游戏 ini 是另一条路径。W2 已明确填入两项 1.00。Klassik、W1、W2Hell、W2Tief、W2Dunst 都会继承 1.12 / 0.86，若要保留历史画面，需要给这些节也显式设置两个 1.00。本次未改白天参数、界面或工具。

## 帧时间与曝光

每张截图请求前取 60 个连续 Tick 的实际间隔，保留长帧，排除 PNG 写盘。单位为 ms。各链接含机位、FOV、太阳角度、曝光探针、哈希和单项帧时间。

| 预设 | 画面 | 样本 | 中位数 | P95 | 最大间隔 | 最大 EV | clipped |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| [第三轮默认](wohnlicht/frames.csv) | 01–10 | 600 | 53.46 | 69.04 | 703.12 | 11.86 | 0 |
| [W3Weich](w3weich/frames.csv) | 02、04、07 | 180 | 46.30 | 65.19 | 68.69 | 11.166 | 0 |
| [W3Knapp](w3knapp/frames.csv) | 02、04、07 | 180 | 54.32 | 67.47 | 83.38 | 11.26 | 0 |

06 三方案对比的 P95 为 166.911 ms，最大间隔 703.118 ms。默认组和试验组机位数不同，不宜按组直接比较性能。显卡为 RTX 5070 Laptop GPU，D3D12，离屏测试，4 核限制。测试期间存在其他本地工作负载。

16 张图均检查了 PNG 解码、尺寸、CRC、SHA-256、材质缺失、相机和太阳参数。曝光探针检查主视口预曝光是否越过 −4 至 +16 EV，不覆盖三方案的独立分栏，也不能排除局部高光发白。16 次输出齐全后，Slate 销毁 3 秒内未自然退出，由测试脚本结束对应的独立子进程。

## 复测方法

- 不带风格参数为 Wohnlicht。试验组分别带 `-SolarStyle=W3Weich`、`-SolarStyle=W3Knapp`。通过临时 UserDir 提供目标提交中的预设配置，使用本地诊断入口记录帧时间和进入电表、设置页。未改动 HUD 逻辑。
- 采用 0–255 的 sRGB 码值，Y′ = 0.2126 R + 0.7152 G + 0.0722 B。按 0.01 分桶取最近秩分位数。HSV 饱和度按每像素 255 × (最大通道 − 最小通道) / 最大通道取平均，黑色为 0。红蓝比为平均红除以平均蓝。
- 02 取 x ≥ 704、y < 904，去掉 x ≥ 1320 且 y ≥ 630 的右下区域。04 取 [1088,1612) × [448,960)，对 HUD 版按该主题的四种彩纸色向外扩 2 像素排除。目标图按 0.75 等比映射坐标。
- [测量脚本](Measure-Scene.ps1) 在 Windows 的 PowerShell 7 中接收 `-Files` 路径数组。场景列已排除界面，Full 前缀列含整幅画面。
