# 工人和第一人称动作

游戏使用五段卡内基梅隆大学真人光学动捕。画面中的光伏板、配重石、托盘车及梯子由游戏提供，演员原本操作的是箱子、重物和实验室梯子。双脚落点、手指、手套握姿、握把、肘膝关节长度和攀梯接触由游戏按实际尺寸求解。下梯沿同一组动作反向采样。普通行走只取头部起伏。

## 来源与使用范围

[CMU Graphics Lab Motion Capture Database](https://mocap.cs.cmu.edu/) 允许在商业产品中使用这些记录，禁止直接转售动捕数据，转换格式后仍受此限。CMU [采集说明](https://mocap.cs.cmu.edu/info.php)和[常见问题](https://mocap.cs.cmu.edu/faqs.php)说明了 Vicon 系统和长度换算。手指、拇指通道没有实测值，脚尖和手部通道也可能有噪声。

取用 [Bruce Hahne 2010 年 MotionBuilder BVH 转换版](https://github.com/una-dinosauria/cmu-mocap/blob/09a07f54f3bbb58797325f009282d0b2048a2871/READMEFIRST.txt)，由 [una-dinosauria 镜像](https://github.com/una-dinosauria/cmu-mocap/tree/09a07f54f3bbb58797325f009282d0b2048a2871)提供。转换者未附加用途限制。游戏仅内嵌重定向所用的曲线，源 BVH 保存在临时缓存，不随游戏分发。

> The data used in this project was obtained from mocap.cs.cmu.edu. The database was created with funding from NSF EIA-0196217.

## 采样和重定向

帧号按 120 Hz 源记录计，从 1 开始。转换版插入的第 0 帧 T 姿势不参与采样。表内分段为本项目选取的关键事件。

| CMU 动作 | 源帧 | 在游戏里的作用 |
|---|---|---|
| [143_39 倒走](https://mocap.cs.cmu.edu/search.php?subjectnumber=143) | 251、287、323、360、398 | 托盘车操作员后退四步。髋部位移、骨盆与胸廓旋转、膝盖弯曲平面和四条独立的足踝轨迹 |
| [81_07 拉重物](https://mocap.cs.cmu.edu/search.php?subjectnumber=81) | 680、875、1090 | 负重时的躯干前后倾斜、侧向转移、胸廓转动及双肘变化。手腕固定到车把 |
| [14_34 爬梯](https://mocap.cs.cmu.edu/search.php?maincat=5&subcat=1) | 头部 446、558、678。左腕 455–538，右腕 590–664 | 视点移动、两手交替伸出和肘部走向。按真实梯距和坡度换握横档、侧轨和顶端立柱 |
| [143_11 走近并拿箱](https://mocap.cs.cmu.edu/search.php?subjectnumber=143) | 伸手 211–257，抬起 258–311，搬运 364、398、429 | 双手接近和收拢、抬升、负重行走中手腕相对头部的位移与高度差。组件和石块各自使用单一刚体变换 |
| [143_32 行走](https://mocap.cs.cmu.edu/search.php?subjectnumber=143) | 81、116、151、186、221 | 徒步时按实际行进距离采样视点高度，停止时消退 |

`Tools/MakeMotion.py` 按 BVH 的 Z、Y、X 内旋顺序逐层计算关节位置，长度乘以 `2.54 / 0.45` 得到厘米。周期动作按触地或换手时点分段，去除整体位移、首尾偏移和均值。对称滤波平滑标记抖动。单次伸手、摆脚保留相对直线路径的偏移，起止点精确落到新目标。

`Source/Solarwerk/SolarMotion.h` 对生成曲线作三次插值。循环首尾共享切线，单次动作限制在相邻采样值之间。`SolarFreight.inl` 结合路线、鞋底花纹采样点和地面高度重建支撑脚，再解算髋、膝与双臂。`SolarRuntime.cpp` 同步视点、手持物与攀梯位置。`SolarHandwork.inl` 在上述目标上安排松手、避让和握紧时机。

## 复现

从 `UE5` 目录使用 Python 3.9 或以上版本。无需第三方库或 Unreal 编辑器。

```powershell
python Tools/MakeMotion.py --fetch --check
```

仅下载缺失的五个文件至系统临时目录的 `Solarwerk-CMU` 子目录。脚本固定镜像版本，对每个文件核验 SHA-256，校验失败时不覆盖缓存。离线时去掉 `--fetch`，可用 `--cache <目录>` 指定已有的五个 BVH 文件。去掉 `--check` 会重新生成 `Source/Solarwerk/SolarMotionData.h`。

在启用了 MSVC 的 PowerShell 中可独立验证循环连续性、反向索引以及手脚与提举曲线的端点和进度。

```powershell
cl /nologo /EHsc /std:c++20 /utf-8 /permissive- /W4 /WX /O1 Tests/MotionTests.cpp "/Fo$env:TEMP\SolarMotionTests.obj" "/Fe$env:TEMP\SolarMotionTests.exe"
if ($LASTEXITCODE -eq 0) { & "$env:TEMP\SolarMotionTests.exe" }
```

这项测试只覆盖采样器。更换手套、靴子或梯子后，还应在游戏中检查转坡落脚、转弯时两腿的相对位置、最后两次换握、组件夹边与石块下缘。
