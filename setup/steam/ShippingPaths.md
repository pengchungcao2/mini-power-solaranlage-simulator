# Windows Shipping 发布前的本机路径检查

在 solar-sim-europa 根目录用 PowerShell 执行。独立检查只读，适用于游戏目录或单个 EXE。退出码 0 表示未发现指定标记，2 表示发现路径，1 表示检查未完成。

```powershell
$qa = Join-Path $HOME 'SolarwerkRuntime/Spielhaus-QA/Orbit34-Shipping'
python setup/steam/Check-ShippingPaths.py "$qa/Windows"
```

脚本检查 Windows 用户目录、转义形式和这台机器的两个 QA 目录标记，覆盖常见的 UTF-8 和 UTF-16LE 明文。报告仅记录文件名、偏移和可执行文件哈希。压缩内容、存档泄露及其他隐私字段需要另外核对。

## 重新生成候选包

使用已有的 UE 5.9.0（CL 61469031）、MSVC 14.44.35207、Windows SDK 10.0.22621.0 和 Python 3.11 以上版本。先完成标准 UBT Win64 Shipping 构建，保留该版本的中间文件、运行副本 Windows、Logs/Windows.csv 和 QA 脚本 Smoke.ps1。以下命令使用新的隔离目录。

```powershell
$qa = Join-Path $HOME 'SolarwerkRuntime/Spielhaus-QA/Orbit34-Shipping'
$name = 'NoProfile-' + (Get-Date -Format yyyyMMdd-HHmmss)
python setup/steam/Build-ShippingNoProfile.py $qa $name
if ($LASTEXITCODE) { throw '检查编译或链接日志' }
& ./setup/steam/Stage-ShippingNoProfile.ps1 -QaRoot $qa -Name $name -Smoke
```

候选包位于 `$qa/Work/$name/Windows`。只将这一层作为候选游戏内容。Logs 存放清单、检测结果和实机测试记录。Objects 包含调试信息、编译源和本地路径，TestData 包含测试副本及截图。两者都只留在本地。

## 实现与限制

UE 在项目构建中会重新编译 BuildSettings 和 Projects。路径映射来自 `Engine/Source/Programs/UnrealBuildTool/Configuration/UEBuildModuleCPP.cs` 的 UE_VFS_PATHS。它在本机堆栈诊断中将虚拟路径转换成开发机路径。原版的 BUILD_USER、BUILD_USERDOMAINNAME、BUILD_MACHINENAME 已经为空。另一个命中来自 Projects 的 PluginManager.cpp。仅去掉 /FC 在此版本仍会留下绝对路径。

这里复用 UBT 产生的编译和链接参数，在隔离目录里用 [MSVC 强制包含](https://learn.microsoft.com/en-us/cpp/build/reference/fi-name-forced-include-file?view=msvc-170) 排除本机引擎根目录映射，保留 SDK 和编译器映射。编译 Projects 时用 [#line](https://learn.microsoft.com/en-us/cpp/preprocessor/hash-line-directive-c-cpp?view=msvc-170) 保留对应原始行号和相对文件名。诊断信息因此不再自动指向该电脑的 UE 安装目录。

这是单独的 MSVC 链接步骤。引擎文件、游戏源码、UBT 原始输出和全局环境均不修改。引擎或工具链升级、响应文件格式变化、游戏源码更新后，均应重新核实构建和候选包。此处未涉及签名、上传或公开发售。

