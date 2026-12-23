# 每日签到

[返回 DZWebView](../../README.md) · [远程资源](../../tools/remote/gui/pages/daily-check-in/) · [资源服务](../../tools/remote/README.md) · [配置与部署](#加载与配置)

这是用 DZWebView 实现的独立业务示例。包含客户端日历、RPC、专服资格校验、物品发放和逐月记录逻辑。**成功领取会向玩家发放实际物品并写入专服存档**。本包没有任何玩家名单或存档，尚未完成多人联机实测。

在游戏中按 **左 Alt + J** 打开本月日历，按 **Esc** 或点右上角关闭。可以在 DayZ 的按键设置中更改“每日签到 / 打开每日签到”。

- 按专服主机的本地日期结算，每日 00:00 刷新。地图日期和游戏内时间倍率不影响签到。
- 所有人每天可以领一份普通奖励。有高级资格的玩家当天还可以独立领取一份高级奖励，两档领取顺序不限。
- 普通和高级标签切换日历展示的奖励与签到记录。选中一天可以同时查看两档详情。“回到今天”返回可领取日期。过期不能补签，未来不能预领。
- 每月 1 日从新记录和各奖励表的第一项开始。月历按周一至周日排列，适配 28 至 31 天以及闰年。

## 远程界面

每日签到与山野路书共用同一个 DZWebView 资源服务。客户端先向专服请求本人的签到状态和 `PageURL`，再通过 `LoadURL` 获取同源 HTML、CSS、`actions.json` 和图片。网页服务器只发布界面资源，收不到签到 RPC、玩家 UID、Steam64 名单或存档。

### 本地缓存和更新

升级核心 PBO 和资源服务，重启对应进程即可启用。保持 `PageURL` 稳定。在同一个客户端 profile 中，首次打开下载清单与 23 个资源，关闭再开、重启游戏时只请求版本清单。修改一个 CSS、动作配置或同名图标后，下次打开或点“刷新”只下载清单与更新的文件。页面打开期间不会自动轮询。

公开 UI 缓存在客户端 `$profile:DZWebView`。资源服务断开时，重开可以使用上次完整页面。若手动刷新失败，已打开的日历继续显示。即使存在缓存，菜单仍要从专服取得本人状态和页面地址，领取始终需要专服授权。切勿把玩家数据、凭证或名单放进 URL 或公开资源。

### 本机开发

1. 从仓库根目录执行下方命令。若同机 18647 上已有这套服务，可直接复用。签到页使用 PAA，单独运行签到无需 Pillow。查看路书的 PNG、JPEG 和 WebP 时按[后端说明](../../tools/remote/README.md)安装 Pillow。
2. 在专服和客户端加载下文列出的两个 PBO，在连接专服的客户端按 **左 Alt + J**。仅在浏览器打开 HTML 无法得到签到数据。
3. 编辑网页后点 **刷新**，会重新获取签到记录并检查页面资源版本。请求期间保留当前页面，禁止重复提交。领取和跨日自动同步只更新业务数据。关闭菜单取消该视图的加载。

```powershell
Set-Location .\tools\remote
python -B serve.py
```

默认签到地址为 `http://127.0.0.1:18647/gui/pages/daily-check-in/index.html`。需要观察骨架屏时，可以改用 `python -B serve.py --delay 1`，延迟会作用于清单和实际请求的图片。

### 部署到玩家可访问的站点

每台玩家电脑的 `127.0.0.1` 都指向本机。正式部署请使用可信的 HTTPS 站点，保留下面的相对路径，并提供 DZWebView 的图片接口。将完整的页面 URL 写入专服 `settings.json` 顶层的 `PageURL`，重启专服。旧配置不含该字段时使用上面的本机默认值。修改 URL 无需重打 PBO，更换网页内容后在菜单中刷新即可。

| 服务目录下的资源 | 用途 |
| --- | --- |
| `gui/pages/daily-check-in/index.html` | 标记、按周排列的预览占位、日历模板、样式与动作链接 |
| `gui/pages/daily-check-in/style.css` | 本页布局、日历和不同视口下的样式 |
| `gui/pages/daily-check-in/actions.json` | `ui.*` 文案、签到说明的显隐、档位切换和返回月历 |
| `gui/pages/daily-check-in/images/` | 14 张默认奖励图标、通用补给图标和头图 |
| `gui/shared/css/daily-check-in/` | 基础样式、主题、组件、动效。与路书样式分开 |

`serve.py` 会把 `images/bandage_ca.paa.dzw.json` 这样的请求转换为对应的纹理响应。换成静态站点时需同时发布这些 JSON 响应，只上传 PAA 原图无法加载。新增图标需在 HTML 中用 `<link rel="preload" as="image" href="images/xxx_ca.paa">` 预先声明，并在 `DCRCheckInReward.Icon()` 中返回对应短名。未知物品使用 `supply_ca.paa`。

首次等待专服时显示同步提示。加载远程页面时由 DZWebView 自动显示骨架屏。图片就绪后，`Repeat("days", "day-tile", cells)` 按该月份替换预览格子。没有可用缓存且加载失败时可点击 **重新加载**。刷新失败仍可使用上一版界面查看刚同步的签到记录。日志中的 `[DailyCheckIn]` 会提供失败的资源路径和原因。

## 加载与配置

从仓库的 `runtime/@DZWebView/Addons/` 取 `DZWebView.pbo`，从 `runtime/@DailyCheckIn/Addons/` 取 `DailyCheckIn.pbo`。可以将两份文件放在同一 `@DailyCheckIn/Addons/` 下，也可以分别加载两个 Mod。若已加载核心，只需额外加载签到。客户端和专服都用 `-mod` 加载，每个插件只加载一次。无需电台演示。重新构建产生的 `dist/DailyCheckIn.zip` 已将这两份 PBO 放在一起。

文件未签名。正式联机前按服务器配置签名。签到服务由 `#ifdef SERVER` 控制，配置和存档只由专服进程读写。

首次启动专服会生成 `$profile:DailyCheckIn\settings.json`。`$profile:` 由专服的 `-profiles` 启动参数决定。用 UTF-8 保存，修改后重启专服。**默认高级名单为空**，所有人都能预览高级奖励。

### 开通高级签到

保留自动生成的 `PageURL`、`Normal` 和 `Premium`，只修改 `PremiumUntil`。下方是该字段的示意片段。把示例键换成玩家的 Steam64 字符串，日期使用八位整数 `YYYYMMDD`，含截止日当天。值为 `0` 表示长期有效，删除该玩家的键即可取消资格。

```json
"PremiumUntil": {
    "玩家一的Steam64": 20271231,
    "玩家二的Steam64": 0
}
```

无需将实际名单写入 PBO，客户端只收到本人资格和有效期。

### 调整奖品

以下是一份可替代默认表的最小完整配置。普通奖励在奇数日为医用绷带，偶数日为金枪鱼罐头。高级奖励每天为两罐培根。

```json
{
    "PageURL": "http://127.0.0.1:18647/gui/pages/daily-check-in/index.html",
    "PremiumUntil": {},
    "Normal": [
        { "Item": "BandageDressing", "Label": "医用绷带", "Count": 1 },
        { "Item": "TunaCan", "Label": "金枪鱼罐头", "Count": 1 }
    ],
    "Premium": [
        { "Item": "TacticalBaconCan", "Label": "培根罐头", "Count": 2 }
    ]
}
```

| 字段 | 说明 |
| --- | --- |
| `PageURL` | 可公开的签到页面完整 URL。只填受信任的站点，地址会发送给每位打开菜单的玩家，不要包含密钥。 |
| `Normal`、`Premium` | 各配 1 至 31 项。按当月日期轮换，漏签不会推迟奖励。默认各 7 项，8 日重复第 1 项。想每天不同可填满 31 项，短月跳过月末多出的项。 |
| `Item` | 可放入玩家物品栏的 DayZ 物品类名，也可使用双方已加载的 Mod 物品。启动时检查 `CfgVehicles`、`CfgWeapons` 和 `CfgMagazines`。 |
| `Label` | 显示名称。建议用简短的中文名称。默认物品有专用图标，其他物品用通用补给箱图标。 |
| `Count` | 创建 1 至 10 个同类物品实例。每件物品使用游戏默认的装填量、容量或耐久。 |

## 存档和发放

- 每个玩家每月对应一个 `$profile:DailyCheckIn\YYYYMM_<UID>.json`。文件名使用专服取得的玩家 UID，`NormalDays`、`PremiumDays` 分别保存已领取的日号。新月份使用新文件，保留旧月文件。
- 存档只记录领取日期。月中调整奖励表会改变日历里过去日期展示的奖品名和图标，已经签过的日期仍保持已领取。
- 服务端根据 RPC 发送者、当天日期和配置选择物品，校验角色状态、资格和本档领取记录。跨日的领取请求只更新日历，需要重新确认当天奖励。
- 奖励使用 DayZ 原生物品栏接口，可能进入背包、装备槽或空着的双手。无法全部放入，或存档接口返回失败时，服务端撤回本次创建的物品，玩家可以重试。没有地面掉落。
- 配置读取失败或奖励表无效时暂停签到。玩家当月存档读取失败时暂停该玩家的领取。可在专服日志中查找 `[DailyCheckIn]`。

## 开发入口

| 用途 | 文件或方法 |
| --- | --- |
| 从其他菜单入口打开 | 客户端 `MissionGameplay.OpenDailyCheckIn()`，菜单 ID 为 `82370143`。调用前先关闭其它菜单。 |
| 远程界面 | [页面](../../tools/remote/gui/pages/daily-check-in/index.html)、[交互](../../tools/remote/gui/pages/daily-check-in/actions.json)、[加载协议](../../docs/REMOTE.md) |
| 交互与数据绑定 | [DCRDailyCheckInMenu.c](Scripts/5_Mission/UI/DailyCheckIn/DCRDailyCheckInMenu.c) |
| 服务端配置、默认奖励和图标映射 | [DCRCheckInSettings.c](Scripts/3_Game/Config/DCRCheckInSettings.c) |
| 服务端签到、存档与发奖 | [DCRCheckInService.c](Scripts/4_World/DCRCheckInService.c) |
| 通信与动作编号 | [PlayerBase.c](Scripts/4_World/Entities/PlayerBase.c)、[DCRCheckInRPC.c](Scripts/3_Game/Constants/DCRCheckInRPC.c) |

用仓库根目录的 [build.ps1](../../build.ps1) 可重新生成签到 PBO。单独打包时请以本目录为根，前缀为 `DailyCheckIn`。保留 `config.cpp`、`inputs.xml`、`Scripts/` 和 `gui/layouts/webview.layout`。网页与图片放在资源服务目录。
