# Mini Power 游戏交付规则

适用于本仓库。用户要求每次完成游戏更新后递增版号并同步 GitHub。使用 **pengchungcao2/mini-power-solaranlage-simulator** 私有仓库。任何时候都不得把这里的测试版本当作公开上线或 Steam 提交。

1. 以 VERSION 为准。若当前版本已有标签，在本轮功能或修复收尾、准备构建前运行 `node tools/version.mjs next`。一次完整交付只升一次，未完成的中间修改、失败重试和纯咨询不升版。1.000 后为 1.001，1.999 后为 2.000。保留现有存档键和格式。
2. 在 CHANGELOG.md 新版本标题下写清本次改动、验证和限制。运行 `node tools/version.mjs check`、相关测试并重建 Windows 和离线网页。使用不含个人存档、账号或日志的发行目录。对照 README.md 验证游戏能启动、设置版号正确。
3. 核对本轮修改、敏感信息、所有必要的新增文件和发布包。仅提交相关输入。不得提交个人存档、密码、许可证密钥、真实签名、客户报价、订单或 Steamworks 账号资料。不要强推、重用、移动或删除旧标签。若他人已更新远端或混入无关修改，先核对处理。
4. 将验证后的 Windows + Web ZIP 和独立 HTML 放入项目外的版本备份目录。命名为 `Mini-Power-<版号>-Windows-Web.zip` 和 `Mini-Power-<版号>-Web.html`。在 main 提交本次交付后运行 `node tools/sync-release.mjs "<版本备份目录>"`。脚本会生成本地 Git bundle、校验清单、同步 main 和同名标签、上传附件并核对私有 Release。
5. 回读 GitHub，确认 main、标签、版本记录、压缩包和网页对应本次内容。报告版号、链接及未完成项。如同步中断，先检查远端实际状态，只补缺失步骤。不要把本地打包当作已同步。保留此前版本，以便通过对应标签和发布包恢复。

## 画面与界面

画面风格和界面配色已定稿，规范在 [research/art/direction/RULES.md](research/art/direction/RULES.md)。任何修改都不得改变其中的画面默认值和界面色板，除非用户明确要求。
