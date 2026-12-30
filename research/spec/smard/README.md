# Deutschland/Luxemburg · Day-Ahead 2025

**Bundesnetzagentur | SMARD.de** · [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) · 2026-12-28 从 [SMARD 下载中心](https://www.smard.de/home/downloadcenter/download-marktdaten/?downloadAttributes=%7B%22superCategoryId%22:3,%22subcategoryId%22:8,%22regionId%22:%22DE-LU%22,%22resolution%22:%22hour%22,%22fileType%22:%22CSV%22,%22from%22:1735686000000,%22to%22:1767221999999%7D) 下载。选择 Markt → Großhandelspreise → DE/LU，01.01.2025 至 31.12.2025，Stunde，CSV。按 [SMARD 数据使用说明](https://www.smard.de/home/datennutzung) 署名。该页另有 HEDWIG 正在审查批发电价许可问题的提示，正式随游戏分发前应重新核对并保留署名、来源、许可和修改说明。

[smard-de-lu-2025.csv](smard-de-lu-2025.csv) 已编入 UE5 的[网充年度比较](grid-charging.md)。

| 字段 | 说明 |
|---|---|
| start_utc | 小时起点，UTC，逐行递增 3600 秒，建议作键 |
| start_local | 同一时刻，Europe/Berlin，显式 +01:00 或 +02:00 |
| price_eur_per_mwh | DE/LU 日前批发价，欧元/MWh，保留官方小时表两位小数，包括负价。换算为欧元/kWh 除以 1000。未加电网费、税费或零售加价 |

## 数据处理

原表取 `Deutschland/Luxemburg [€/MWh] Berechnete Auflösungen`，去掉邻国等无关列，将分号分隔、小数逗号和当地日期转为 UTF-8 逗号分隔、小数点和 ISO 8601。直接使用 SMARD 全年按 Stunde 导出的价格，包括 10 月起的官方合并小时价格。没有自行插值、截负价、填零或以邻国均值补缺。未独立复算 15 分钟指数组合。

按当地自然年从 2024-12-31T23:00:00Z 到 2025-12-31T23:00:00Z，含起点、不含终点。逐行验证开始时间和原表墙钟结束标签，给重复时段按原顺序加偏移。3 月 30 日有 23 行，01:00 后是 03:00。10 月 26 日有 25 行，两个 02:00 分别为 3.19 和 2.02 €/MWh，其余 363 天每天 24 行。不能仅以无偏移的当地时间去重。

## 交叉校验

[联邦网络局 2025 年市场报告](https://www.smard.de/page/home/topic-article/444/218954/hoechste-pv-einspeisung-in-jedem-quartal) 发布于 2026-01-05。按整数价格累计后等权平均，另以十进制定点数重读输出 CSV，核对每个本地与 UTC 时间戳，二者的均价和负价计数一致。

| 核对项 | 离线数据 | 官方 |
|---|---:|---:|
| 小时数 | 8,760 | 8,760 |
| 算术平均 €/MWh | 89.3219121004566 | 89.32 |
| 严格负价小时 | 573 | 573 |
| 最低 €/MWh | −250.32 | −250.32 |
| 最高 €/MWh | 583.40 | 583.40 |

另有 82 小时恰为零，3,494 小时高于 100，40 小时高于 300 €/MWh。价格列合计 782459.95，未乘负荷，不能作为家庭电费。

- 官方原始 CSV 的 SHA-256 为 `4c214e5d0cd566f5d65d9086cd88a2b05cb16f544148b5e444d3dda3f10e6485`。
- 离线 CSV 的 SHA-256 为 `eb042d9efd7cbcf4b741c8cc19bf679aafb0175ee9660428171b58ac144c6148`，按 UTF-8 无 BOM、LF 行尾计算。
