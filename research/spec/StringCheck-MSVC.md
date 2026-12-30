# 每路输入检查 · Windows 单测

2026-12-28 在 Windows x64 验证 [07eb06f](https://github.com/pengchungcao2/mini-power-solaranlage-simulator/commit/07eb06f2f3d675ae4332bc306a64acfea55f668d)。原始头文件与测试均未改动。MSVC 19.44.35230，链接器 14.44.35230.0，Windows SDK 10.0.22621.0。

**编译、链接和执行通过。警告 0，退出码 0。** 标准输出为 `StringCheckTests passed`。启用断言，未定义 NDEBUG。仅运行此单测，未执行完整 TestModel.cmd。

在 x64 Developer PowerShell 中将当前目录设为仓库根目录，编译产物写入新的临时目录。

```powershell
$src = (Resolve-Path UE5/Tests/StringCheckTests.cpp).Path
$out = New-Item -ItemType Directory -Path (Join-Path $env:TEMP ([guid]::NewGuid().ToString('N')))
Push-Location $out.FullName
try {
    cl.exe /EHsc /std:c++20 /utf-8 /permissive- /W4 /WX /O2 $src /Fe:SolarStringCheckTests.exe
    if ($LASTEXITCODE) { throw 'MSVC failed' }
    ./SolarStringCheckTests.exe
    if ($LASTEXITCODE) { throw 'StringCheck failed' }
} finally {
    Pop-Location
}
```

## 更新后的单测

2026-12-28 在相同的 MSVC 与 SDK 环境重新编译并运行 [b8ecacc](https://github.com/pengchungcao2/mini-power-solaranlage-simulator/commit/b8ecaccb47dc32eedbbbe2638e370c3496d5b7c9) 的原始测试。/W4 /WX，警告 0，退出 0，输出 `StringCheckTests passed`。这次覆盖了下面两项旧问题的修复。缺 αIsc 时短路检查保留 Unknown，汇总优先级改为 Unsafe、Unknown、Limited、Ok。Vmp 温度近似和启动电压仍需在接入时区分。

## 测试范围

[StringCheckTests.cpp](../../UE5/Tests/StringCheckTests.cpp) 使用说明性的组件和输入数据，覆盖串并联、过压、限流、短路、削峰、未知项、非法布局、温度和衰减。示例不是 SunEnergyXT 的规格表。通过单元测试不代表实机设备、年发电量或界面已完成接入。

## 07eb06f 的发现和后续复核

- [SolarStringCheck.h](../../UE5/Source/Solarwerk/SolarStringCheck.h) 用 Voc 温度系数近似 Vmp 温度系数。应把该近似单独标明，不能当作实测 Vmp 曲线。
- 如果有 Isc 和 NOCT 但没填 Isc 温度系数，该版会按零修正计算。缺启动电压时也可能仅用 MPPT 下限得出结果。接入时要区分缺失和实测零值，并保留每条规则的资料状态。
- `worst()` 会把受限排在未知前面。结果展示需同时读取 `complete()` 和逐条状态，不能用一个颜色隐藏缺参。安全项越限要独立拦截。
- 额定功率超限比例不能当作全年损失比例。应以同一气象和遮挡序列做逐路、逐时的受限和未受限对照。
