# Solaranlage Simulator 2027 · Steam 发行准备

这里是本机候选包。Steam 账号、合作伙伴注册、应用编号、商店页、审核和发布都要以 Steamworks 实际状态为准。这个目录仅用于提交前检查，不能证明已经上传、签约或扣款。

## 开通合作伙伴

1. 在 [Steam 注册页](https://store.steampowered.com/join/) 由账号本人完成验证、勾选协议、邮箱确认和密码设置。[Steam 用户协议 4.C](https://store.steampowered.com/subscriber_agreement/?l=german) 限制自动创建账号。请保管好登录凭据，不要在聊天里发送密码或恢复码。多人协作通过 Steamworks 分配个人权限。
2. 由有权代表公司的人员登录 [Steam Direct](https://partner.steamgames.com/steamdirect)，核实签约、收款、税务资料。拟用法定主体 **New Power GmbH**，对外品牌为 Mini Power。公司登记资料见 [Impressum](https://miniminipower.com/pages/impressum-mini-power)。公司法定名称必须和实际收款账户资料一致。收款账户、税务号码、签字权限要依据公司原件确认。
3. 单款产品 Steam Direct 费用为 100 美元或当地等值，可能另有税费，以实际结账金额为准。先由负责人核对付款主体和凭证。首批产品从缴费到正式发售至少间隔 21 天，公开的“即将推出”页面至少展示两周。两项分别计时。没有付款和公开日期前不要承诺发售日。[费用](https://partner.steamgames.com/doc/gettingstarted/appfee) · [入驻](https://partner.steamgames.com/doc/gettingstarted/onboarding) · [发售](https://partner.steamgames.com/doc/store/releasing)

## 商店编辑材料

在商店页的 **Basic Info → Website** 使用官网 [Mini Power](https://miniminipower.com/)，提交审核前从商店预览点开核对。商店正文和图像不放网址、二维码或站外销售按钮。[商店描述规范](https://partner.steamgames.com/doc/store/page/description) · [审核说明](https://partner.steamgames.com/doc/store/review_process)

当前 Steam 候选版保留模拟、品牌及材料清单功能。实物商品导购、外部询价和邮件按钮放在独立 Windows 版和网页版。若要在 Steam 游戏内启用实物导购，先向 Valve 核实适用范围。游玩、奖励和解锁均不依赖访问网站。[Steam 广告说明](https://partner.steamgames.com/doc/marketing/advertising)

- [德语文案](Shopseite-DE.md) 保留游戏名称。单人、Windows 64 位、界面支持德、英、丹麦、西、法、匈、意、荷、波兰、葡萄牙（葡萄牙）、罗马尼亚、乌克兰语，技术和报价 PDF 保留德语。模拟类。定价、发售日和硬件下限待定。游戏内余额、积分和金币不是真实货币。不宣称真实电气认证、客户实际收益或保证回本。
- [Screenshots](Screenshots) 有七张未改动的 1920 × 1080 游戏实拍。来自 Windows 版 R34 测试过程，发布前需在正式分支核实内容一致，并由发行方筛选适龄截图。
- [Artwork](Artwork) 的 Header、Small、Main、Vertical 对应[商店图](https://partner.steamgames.com/doc/store/assets/standard)。Library-Capsule、Library-Header、Library-Hero、Library-Logo 对应[游戏库](https://partner.steamgames.com/doc/store/assets/libraryassets)。Hero 不含文字，Logo 为透明底。美术以游戏首页为基础，用代码绘制，未添加评语、售价或营销口号。
- [问卷草稿](Inhalte-DE.md) 记录已核实的预生成音乐与封面等内容。填写[内容调查](https://partner.steamgames.com/doc/gettingstarted/contentsurvey)前还要清点其余资产，核对标识、三维模型、技术资料、音频、数据、字体和引擎许可。游戏包内附 QUELLEN.txt 和 NOTICES.txt。德国市场依照 [年龄分级流程](https://partner.steamgames.com/doc/gettingstarted/contentsurvey/germany) 如实填写，不先行标注具体年龄。

## 构建和审核

仅 Windows 文件夹对应游戏内容。启动目标为 Solarwerk.exe，工作目录为安装根目录，选择 Windows 64 位。不要上传整个准备目录，也不要在干净的 Windows 目录里直接试玩，以免写入缓存。

获得真实的 AppID 和 Windows Depot ID 后，在这里用 PowerShell 调用 SteamPipe-Preview.ps1，按提示输入两项编号。它会与 Windows.csv 逐文件核对，生成带 Preview=1 的 VDF。此步骤不会登录、上传或切换分支。脚本本身不能证明 Steam 后台接受构建。

取得 [Steamworks SDK](https://partner.steamgames.com/doc/sdk/uploading) 后，先做 SteamPipe 预演，再使用有权限的构建账号提交到私有测试分支。完成 Steam 客户端首次安装与升级、离线启动、存档位置、云存档策略、覆盖层、卸载保留、12 种界面语言与长文本显示、报告导出和运行库核查。清点 UE 发布要求和商用权利，检查成品中编译机路径及产品名称。提交商店页和游戏构建审核，按 [审核要求](https://partner.steamgames.com/doc/store/review_process) 处理退回项，确认发售窗口后再执行公开发布。
