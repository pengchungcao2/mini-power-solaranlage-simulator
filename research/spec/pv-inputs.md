# Windows 逐路光伏输入数据

核对日 2026-12-28。范围由 [inputs.csv](inputs.csv) 的“Windows单元或试验台”非空行确定。应用表为 [pv-inputs.csv](pv-inputs.csv) 和 [pv-panels.csv](pv-panels.csv)，分别覆盖 41 个设备 ID 的 47 种配置、Windows 实际使用的 4 款组件。原盘点表仍记录当时目录状态。

## 证据和缺项

输入表每行给出型号、资料版号或文档标识、页码或定位栏目、核对日期和厂家原文链接。部分原厂 PDF 由经销商托管。没有印刷版号的文件保留文档标识，发布日期待确认。补充链接用于交叉核对单路口径、接线限制等。`—` 表示无第二链接。设备资料页的核对日期不代表产品发布日期。

以下按 41 个主配置统计。一个值被核对过，仍可能因缺少拓扑而不能按路计算。

| 参数 | 已核 | 待确认 |
|---|---:|---:|
| 独立 MPPT 数 | 39 | 2 |
| 最大输入电压 | 39 | 2 |
| 启动电压 | 20 | 21 |
| MPPT 区间上下限 | 29 | 12 |
| 每路工作电流上限 | 38 | 3 |
| 每路短路电流上限 | 32 | 9 |
| 每路可用直流功率 | 19 | 22 |

最高电压、MPPT 区间、工作电流、短路电流和功率五项同时有值的 8 个主配置为 `sb4pro`、`hb4020x`、`streamultra`、`sxt500`、`sxt500pro`、`pvhub1200`、`conowcbe2000pro`、`solakonone`。还要结合具体组件、温度和接法判定。严禁把表里有一项合格解释成整套接线合格。

- `v_max_v` 用于最冷时的开路电压。`mppt_min_v` / `mppt_max_v` 取原文明确的 MPPT 区间。普通工作区间留在 `operating_min_v` / `operating_max_v`。启动电压、满载区间和工作区间不能互相代填。
- `i_max_a` 是每个 MPPT 的工作电流上限，`isc_max_a` 是允许的阵列短路电流。`port_max_a` 表示物理端子另列的限制。厂表只有设备总量、各版本有冲突或没有明确口径时，表内保留“待确认”并在备注记录原值。名义允许公差不加到工作限流值上。
- `p_max_w` 取厂家明列的单路直流可用功率。组件建议 Wp、全机装机功率、交流额定功率均不能代替它。华为、Hoymiles 等机型只列推荐装机功率时，不能平均分配给 MPPT。整机累计功率另受设备限制。
- `strict_v`、`strict_isc` 为 1 时，接线要求使用严格小于，等于阈值也不允许。`forbid_series` 和 `forbid_parallel` 标记手册中查到的明确禁令。0 表示此表未记录相应禁令，不能据此认定任意接法都受支持。

## 设备和模式

每行描述一组厂家给出相同额定参数的 MPPT。`mppt_count` 为该配置包含的独立通道数，`ports_per_mppt` 以接入端子对或原厂标明的输入串数计，外接 Y 线不增加独立通道。`mode=0` 对应 Windows 型号的基础配置。只有指定了对应运行模式或核实了硬件版号时才查其他行。

| ID | 主配置 | 其他配置或接线约束 |
|---|---|---|
| `sxt500` / `sxt500pro` | 4 × 625 W，单路 22 A / 25 A | 数据表的 3 × 800 W 在模式 1。官网 FAQ 的 2 个已占用通道各 800 W 在模式 2。电流栏注明四路，其他模式暂留待确认。 |
| `pvhub1200` | 旧款 2 × 400 W，取 2023 手册和认证报告所附厂家铭牌 | 模式 1 记录 ZD-CPSC-EN-V002 的 2 × 500 W，独立核对版号。 |
| `hp2000ultra` | 并网每路 26 A | 模式 1 离网每路 20 A，均为每路 1000 W。 |
| `sb1` / `maxxicharge5v2` | 独立 MPPT 数待确认 | 两个 MC4 输入或最多三串不足以证明 MPPT 数。保留原始开路和端子限制，禁止按口数拆总电流。 |
| `sbmax` | 3 个独立 MPPT | 只允许串联。官方 FAQ 对全部输入合计限 10 kW。 |
| `sun5map0` 至 `sun12map0` | 2 路各 16 A / 22 A | [华为 EDOC1100366776 第 14 版](https://info.support.huawei.com/Energy/info/zh_CN/all/docView/EDOC1100366776) 第 91–92 页对标准 MAP0 明确了每路短路电流与 160–1000 V MPPT 区间。 |
| `sun15mb0` | 两路各 2 个输入 | 单端子工作上限 20 A，每路合计 30 A，短路上限 40 A。 |
| `hallhyper2000` | PV1+2 共享一路，PV3+4 共享另一路 | 每组合计按接线说明限 20 A。额定参数行给出的 20.5 A 不放宽接线限制。 |

验收例要区分假设组件与实际组件。以 Jolywood 500 W、最低电池片温度 −10 °C 和 SunEnergyXT 四路模式为例，两块并联的 STC 短路电流 31.56 A 超过 25 A，且 1000 W 对 625 W 的额定功率超配削减比例为 37.5%。同样两块串联，冷态开路电压为 2 × 39.03 × (1 + 0.0025 × 35) ≈ 84.89 V，低于 100 V 极限，而 STC 工作电压 67.00 V 高于 60 V MPPT 上限。后者应按工作窗口检查。不能为套用假设示例修改产品电压上限。额定削减比例也不能直接当作年度损失。

## 组件

索引 0–3 对应 Jolywood、AIKO、Ulica、RENEPV，以单块正面 STC 档位取值。三项温度系数顺序为 Voc、Pmax、Isc，单位均为 %/K。`SolarStringCheck.h` 内部已乘 0.01。四份数据表均未提供 Vmp 温度系数。不得将 Voc 温度系数标作厂家 Vmp 系数。补充版号和原始温度字段见 [panels.md](panels.md)。

只有 Jolywood 的 45 °C 可以直接用于本表的 NOCT 字段。AIKO 列电性能和环境温度。Ulica 原表给 43 ±2 °C，但 NOCT 栏脚注为 1000 W/m²，待核实与 800 W/m² 模型的对应关系。RENEPV 给出的是 NMOT 44 ±2 °C。三者暂留待确认。

## 生成和校验

在仓库根目录运行 Node.js。脚本无第三方依赖，独立于 Unreal。默认只检查，传入 `--write` 才重写 [SolarPVData.h](../../UE5/Source/Solarwerk/SolarPVData.h)。

```powershell
node research/spec/generate-pv-data.cjs --write
node research/spec/generate-pv-data.cjs --check
```

脚本比较 Windows ID 集合、配置主键、组件索引和功率、电压顺序、电流边界、缺项与生成文件一致性。CSV 中的“待确认”只在数值字段生成时变为 0，C++ 端按 Unknown 处理。越界的设备、通道、模式、组件查询返回空结构。拓扑未知时 `trackers` 返回 0，`input` 不为未知接线生成独立通道。

`solar::pvdata::input(id, tracker, mode)` 的通道从 0 开始。同一跟踪器的多个物理端子先分别检查单口限制，再合计电流并检查跟踪器。调用方还需使用 `strictV`、`strictIsc`、`portLimit`、`forbidSeries` 和 `forbidParallel` 处理基础 `Input` 结构未表示的约束。不得将 `lookup` 中拓扑未明的原始值当成每路参数。
