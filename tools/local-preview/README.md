# 私用画面预览

用私用启动器打开游戏，按 F12 展开或收起面板。调节 B，切回 A 对照，或把当前画面设为 A。关闭面板继续游戏，重启应用恢复默认参数。点击保存后可手动读回。调整只作用于显示，不会修改天气数据表、设备额定功率、价格或游戏规则。

- Windows 用 Mini-Power-Director.exe 启动，支持 Alt+A / Alt+B、Ctrl+S 保存两组、Ctrl+O 导入到 B、Ctrl+Shift+S 另存可见组。定格画面默认开启，取消勾选可观看动态效果。体积光需中档及以上画质，场景中有设备时才能看到设备表面变化。预设保存在 %LOCALAPPDATA%/MiniPower/Director/<Version>/comparison.json。
- [网页版](web.md)也可按 Alt+Shift+P，浏览器若保留 F12 请用此组合。动态场景先暂停再做静态比较。两个渲染引擎各自校验自己的预设，JSON 不通用。

工具入口只在本机单独生成。普通玩家包没有面板、F12 监听或通信通道。请勿把整份开发目录当作普通发行包。谁持有单独生成的私用版文件，谁就可以调节该副本。

Windows 面板可以读取同版本的完整 19、21 或 22 项预设。旧版缺少的 `ShadowGamma`、`ShadowLocal`、`HighlightLocal` 各补为中性值 1。旧版的 `SunGain=0.72` 和 `SunWidth=1.60` 原样保留，直到手动调节。A、B 必须采用同一套字段。读取不会改写文件，手动保存时写出完整 22 项。

## Windows 本机构建

在完成常规 Win64 Development 构建后，使用相同版本的 x64 VS 2022 开发环境和 Windows SDK。将 .NET Framework 4.8 的 64 位编译器加入本次会话的 PATH。下列三个变量分别表示临时开发输出目录、与源码相同的短路径 UE 工程和 Unreal Engine 安装根目录。

```powershell
$env:PATH="$env:WINDIR/Microsoft.NET/Framework64/v4.0.30319;"+$env:PATH
python tools/local-preview/native.py companion $output
python tools/local-preview/native.py runtime $output --build $project --engine $engine
```

为预览创建独立目录并放入无玩家存档的 Windows 包，保留其 Windows 子目录。将生成的 Solarwerk.exe 仅放在副本的 Windows/Solarwerk/Binaries/Win64 中。把 Mini-Power-Director.exe 放在 Windows 目录同级，直接运行该启动器。不要复制已有的 Saved/SaveGames，不要替换正式游戏。传入 `--verify` 仅用于无人值守的离线测试，会在测试副本下生成对照截图和 Director-test.txt。

启动器为本次进程创建随机命名的共享内存，仅交换有限数值和窗口状态。无网络端口。UI 消失或失去心跳时不再定格。普通版不编译此处的注入文件。
