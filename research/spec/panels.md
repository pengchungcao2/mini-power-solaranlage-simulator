# 第 7、8 项 · Windows 光伏组件数据审计

第 7 项以 `c313a01` 为底稿，第 8 项复核至 `07eb06f`，核对日 2026-12-28。范围为 `research/spec/planung-und-anpassen.md` 与 Windows 自由安装、结算对比实际使用的四个型号。只核对数据，未改工程或模型。

**四款组件的标称功率与原厂表一致。** 按每款 11 项共 44 格统计，厂家文件有 38 格可摘录，其中 4 格标称功率已进模型，34 格可补入型号资料。其余 6 格待确认，含双面率是否适用。Ulica 的标称工作温度有数值，但其测试脚注有疑点。这里的统计反映原文覆盖度，不代表全部数值都可直接参与计算。

## Windows 和目录的对应关系

| Windows 序号 / 导出 ID | 型号与功率档 | 长 × 宽 × 厚（mm） | 对应在售或归档商品编号 |
|---|---|---:|---|
| 0 / joly | Jolywood Black Series JW-HD108N-R2，500 Wp | 1960 × 1134 × 30 | [27101](https://miniminipower.com/products/jolywood-500w-bifaziales-glas-glas-solarmodul-jw-hd108n-full-black) |
| 1 / aiko | AIKO NEOSTAR 3S+54，AIKO-A480-MCE54Db | 1762 × 1134 × 30 | [20104](https://miniminipower.com/products/aiko-a480-mce54db-neostar-3s-plus-480w-solarmodul) |
| 2 / ulica | Ulica Black Jade UL-450M-108BDGN | 1762 × 1134 × 30 | [70100](https://miniminipower.com/products/ulica-ul-450m-96ddgn-450w-solarmodul) |
| 3 / flex | RENEPV 柔性 N-TOPCon RFMM10NH6-250 | 1159 × 1009 × 2.5 | [35100，套装内每块 250 Wp](https://miniminipower.com/products/flexible-solarmodule-renepv-450w-2x225w-n-topcon-fuer-balkonkraftwerk) |

- `src/lab-catalog.json` 标注 2026-12-25，含 107 条储能、135 条逆变器、14 条控制设备和 2 个系统，无光伏组件表。唯一含 AIKO 的链接在 HMS-1600-4T 配套 465 W 商品中，不能给本表 480 W 组件取值。
- `src/lab-shop.json` 的 Solarmodule 类共 22 条商品，22 条有 wp，18 条有 mm，含多件装和重复销售条目。这里通过四个商品页的资料区追到厂家文件。Ulica 和 RENEPV 商品网址还带旧型号或旧功率，应以 PDF 内的完整型号、档位、尺寸核对。商品网页用于定位，数值以 PDF 为准。
- `src/rules.js` 第 26–31 行保存四款型号、功率、长宽厚与类型。它的数组次序与 Windows 不同，按 ID 对齐。下文 Windows 路径均相对 `UE5/Source/Solarwerk/`。型号取自 `SolarHUD.cpp` 第 39–40、2155 行。导出标识来自 `SolarLaboratory.cpp` 第 29、115–123、329–339 行。`SolarLayout.h` 第 21、280、624、679–702、760 行使用全局 panel、额定功率与占用尺寸，当前系统内共享一个型号。

## 可以从原厂文件摘录的字段

下表均为一级厂家资料。每行的资料编号对应下节同一型号的出处、日期与页码。采用正面标准测试条件（STC），辐照度 1000 W/m²，电池片 25 °C。γ 对应 Pmax，β 对应 Voc，单位为每摄氏度的百分比。`SolarStringCheck.h::scaled` 内部已乘 0.01，调用时传原表百分数。

| 资料 | Wp | Voc（V） | Vmp（V） | Isc（A） | Imp（A） | γ（%/°C） | β（%/°C） |
|---|---:|---:|---:|---:|---:|---:|---:|
| J · Jolywood | 500 | 39.03 | 33.50 | 15.78 | 14.92 | −0.280 | −0.250 |
| A · AIKO | 480 | 40.90 | 34.50 | 14.80 | 13.92 | −0.26 | −0.22 |
| U · Ulica | 450 | 39.78 | 33.22 | 14.38 | 13.55 | −0.29 | −0.25 |
| R · RENEPV | 250 | 43.35 | 36.98 | 7.30 | 6.76 | −0.30 | −0.25 |

| 资料 | NOCT（°C） | 首年衰减上限 | 第 2 年起每年线性衰减上限 | 双面率 | 已核到的项目 |
|---|---:|---:|---:|---:|---:|
| J · Jolywood | 45 ± 2 | 1.00% | 0.40% | 80 ± 5% | 11/11 |
| A · AIKO | 待确认 | 1.00% | 0.35% | 待确认 | 9/11 |
| U · Ulica | 43 ± 2，工况待核 | 1.00% | 0.40% | 80 ± 5% | 11/11 |
| R · RENEPV | 待确认，另列 NMOT 44 ± 2 | 待确认 | 待确认 | 待确认 | 7/11 |

### 一级来源与版本

- **J**　[厂家数据表，由商品页托管](https://miniminipower.com/cdn/shop/files/jolywood-jw-hd108n-r2-500w-full-black-bifacial-datenblatt-en.pdf?v=14484149263995746269)，2024-12。第 1 页注明 JW-HD108N-R2、版本及衰减。第 2 页取正面 STC 的 500 W 一列，双面率见运行参数，NOCT 见温度系数区。另有 NMOT 电气表，不能把其中的功率替作温度。[屋面项目质保书](https://miniminipower.com/cdn/shop/files/Jolywood_JW-HD108N-R2-500W-FB_-_PV_Modul_Garantiebedingung_-_Englisch.pdf?v=7749277081057259980) 第 2 页正文为 JW-Roof Top Project-2024-V7，2025-01-13 生效，涵盖欧洲屋顶 HD108N 系列，N 型条款与表中衰减一致。非屋顶安装的适用范围另核。两份文件的 PDF 元标题均与正文有出入，以正文为准。
- **A**　[厂家德文数据表，由商品页托管](https://miniminipower.com/cdn/shop/files/aiko-a480-mce54db-480w-datenblatt-de.pdf?v=5543431930862869328)，第 2 页 V5.1、2025-08。取 AIKO-A480-MCE54Db 的 480 W STC 栏。NOCT 一栏给出 364 W 等电气值，20 °C 是环境温度，未给标称电池片温度。表中没有双面率。[README 关联的 AIKO 德国官网](https://aikosolar.com/de/products/neostar-pro-3splus54-dual-glass/) 列出的 γ、两段衰减一致。官网当前下载入口指向文件名标注 202608、V4.1 的另一版本，本次未取得该版 PDF 正文。两版不可混用。
- **U**　[厂家原站](https://www.ulicasolar.com/uploads/soft/20251114/1-2511140U22R01.pdf)与[商品页托管版本](https://miniminipower.com/cdn/shop/files/ulica-black-jade-ul-450m-108bdgn-datenblatt-en.pdf?v=6526137424553727934)均为 UL-1762-108BDGNHH-30-EN-V2.0，425–450 W。原文发布日期待确认，原站目录为 2025-11-14。第 1 页给出双面率及衰减，第 2 页取最右侧 450 W 组的 STC 栏。原文把 Voc 的英文名称误写成电流，符号和单位为 Voc、V。运行参数单列 43 ± 2 °C，NOCT 电气栏脚注却写 1000 W/m²，与需求公式的 800 W/m² 不同。可按原文存温度并保留疑点，接入公式前需确认测试口径。
- **R**　[厂家英文单页数据表，由商品页托管](https://cdn.shopify.com/s/files/1/0611/3335/7108/files/RENEPV_Flexible_Solarmodule_250W_Datenblatt_-_English.pdf?v=1786019319)，第 1 页，生产方 Ningbo Zhongyi New Energy。文件内未见版号和发布日期，商品页称 V3.0，文档版本待确认。温度栏将功率系数记为 δ，将 44 ± 2 °C 标为 NMOT，按原文另存。只有 5 年产品质保及 25 年性能质保字样，不能反推衰减。Voc 和 Isc 均标 ±3%。

## 第 8 项新增的核查

以下各行沿用上文 J、A、U、R 的一级来源、功率档和日期。三项原文温度系数均有数值。另需的 β_Vmp 在四份表中均未找到，不能用 β_Voc、γ 或 α_Isc 代替。温差 1 °C 与 1 K 的系数数值相同。

| 资料及原文所在页 | γ_Pmax（%/K） | β_Voc（%/K） | α_Isc（%/K） | β_Vmp（%/K） | NOCT（°C） |
|---|---:|---:|---:|---:|---|
| J 第 2 页 | −0.280 | −0.250 | +0.045 | 待确认 | 45 ± 2 |
| A 第 2 页 | −0.26 | −0.22 | +0.05 | 待确认 | 待确认 |
| U 第 2 页 | −0.29 | −0.25 | +0.046 | 待确认 | 43 ± 2，测试口径待核 |
| R 第 1 页 | −0.30 | −0.25 | +0.045 | 待确认 | 待确认，厂表另标 NMOT |

- `Module` 的 `voc/vmp/isc/imp` 应分别取上一表对应的 STC 电压、电流。`pmaxPerK` 只参与功率温度修正，`vocPerK` 只支持冷态开路电压，`iscPerK` 只支持短路电流温度修正。不能把 α_Isc 用于工作电流 Imp。温度工况的单组 Vmp 数值不够确定 β_Vmp。
- `check()` 当前用 `vocPerK` 估算高低温 Vmp。建议增加单独的 `vmpPerK` 与来源，未取得时把温度修正后的 MPPT 窗口标为待确认。缺 α_Isc 时目前仍会按零温升修正判定短路电流，`iscPerK` 应有独立缺失判定。温度或系数缺项不能用其他型号代填。明确的零系数与资料缺失也应拆开。
- 四款有 4 × 4 项 STC 电压、电流及 4 × 3 项温度系数，两份明确列 NOCT。故第 8 项原列 32 个值中可按文档录入 30 个，另缺 2 个 NOCT。若同时要求 β_Vmp，需再补 4 个。此处与第 7 项部分重叠，不能叠加统计。现有数值尚不足以对任一型号给出五项全部合适的完整判断。

## 影响与待核项

1. **按型号补数据的入口。** `SolarReview.h` 第 15、91–106 行对比时只更换额定功率。`SolarEnergy.h` 第 156–176、378 行已有统一温升和低照度修正。若直接再乘厂家温度项，会重复计算温损。后续须区分旧算法和按型号计算的路径，保持零修正回归。第 102、491 行缓存比较及第 374 行相同姿态复用需要识别型号、版本和板龄。
2. **电气匹配仍有缺口。** `SolarReportPlans.inl` 第 518–527 行已有 Jolywood 14.92 A 与部分 HMS 14 A 的文字提示，未接入按组件电流计算的削峰。`SolarLaboratory.cpp` 第 73 行按单块 38 V 估算。`SolarEnergy.h` 第 80–99 行按 W 限制输入。完整校核还需逐路串并联、环境最低温度、逆变器的最大电压、MPPT 范围和电流限值。β 只适用于 Voc，不能直接当 Vmp 的温度系数。双面率也不能直接当作发电增益。
3. **衰减与实测分开。** 以厂家承诺为边界，按首年扣减、之后相对额定值每年线性扣减推算。J 和 U 第 10 / 25 年分别为 95.40% / 89.40%，A 为 95.85% / 90.60%。这些是质保曲线推算值。R 无法据现有资料推算。当前只核验已关联的厂家文件，未核到同型号、同版本的二级独立测试或三级个人实测，不能据此给出实测与标称的年发电量、自用量或 20 年收益差。
