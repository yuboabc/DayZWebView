# 每日签到如何接入远程页面

这个示例展示怎样用远程页面驱动 DayZ 菜单，并让专服决定每一次领取结果。每月按周一到周日排列日期。普通和高级签到分别记录。只有符合资格的玩家能领高级奖励。

要配置服务器，先读完整仓库里的 `source/DailyCheckIn/README.md`。本章面向要修改 UI 或复用代码的开发者。四个本地演示使用模拟数据，每日签到会实际生成物品和记录。当月档案和高级名单只保存在专服的 `$profile:DailyCheckIn` 目录。

## 从打开菜单到领取

1. `MissionGameplay.OpenDailyCheckIn()` 打开菜单 `82370143`。控制器在 `DailyCheckIn/gui/layouts/webview.layout` 中找到 `DCIHost`，持有 `ref DZWebView`，注册回调，订阅 `GetOnURLLoaded()`，向专服发起 `READ`。
2. 专服读取本人当月记录，返回 `DCRCheckInState`，其中包含 `PageURL`、日期、距离次日的秒数、本人资格与奖励展示数据。客户端在 `Receive` 中调用 `LoadURL(m_State.PageURL)`。页面、CSS、动作与图片走 HTTP，业务数据走 DayZ RPC。
3. 立即受理失败时读取 `GetLastError()`。异步完成由 `OnPageLoaded(bool success, string reason)` 接收。首次打开时资源服务不可达，若本地已有完整缓存则用缓存建立页面，无可用版本时显示本地重试界面。刷新失败时用已有页面展示最新业务状态。
4. 加载成功后，通过 `Repeat("days", "day-tile", cells)` 建立 28、35 或 42 个格子，替换预排版用的五周占位。`cells` 是完整周的格子总数。`$index` 从 0 开始，月初偏移由 `FirstColumn` 计算，不能把格子序号当成日号。
5. 点击领取时，客户端只发送请求编号、档位和预期日期。专服校验发送者、角色状态、日期、资格和本月领取记录，用自己的奖励表选物品。物品创建不全或保存失败时会撤回本次创建的物品。结果返回后重新绑定状态。切换档位和正常领取都无需重新下载网页。
6. 关闭菜单会取消加载，清理时解除回调并释放视图。RPC 编号为 `87245160`、`87245161`，合并到已有项目时注意菜单和 RPC 编号冲突。

## 复用远程资源

同一 `PageURL` 每次 `LoadURL` 都先取清单，只下载变化或缺失的文件。配套示例页面含 1 个 HTML、5 个 CSS、1 个动作 JSON 和 16 张图片。关闭界面、重启游戏后可以复用同一 profile 下的全部 23 项。检查入口版本请点面板的刷新按钮，脚本里的 `Refresh()` 本身只做重绘。只有专服返回本人最新状态和 `PageURL` 后，菜单才会尝试加载界面。资源服务离线时仍需连接 DayZ 专服。

## 改界面时要保持一致的名字

| 位置 | 页面和脚本的对应关系 |
| --- | --- |
| 规则与档位 | `toggleRules` 在 JSON 中切换说明。`selectTier` 收起说明并用最后一步 `emit` 调用宿主 `changeTier`。`data-value` 的 `normal` 或 `premium` 传入 `e.Argument` |
| 日期 | `day-tile` 内的 `day-$index` 调用 `selectDay`。日期、状态、奖品文案使用 `cell.$index.date`、`cell.$index.state`、`cell.$index.reward`。`goToday` 返回今天 |
| 奖励图片 | `pic-$index`、`normal-art`、`premium-art` 由 `SetAttribute(id, "src", path)` 更新。`RewardIcon` 返回 `images/<短名>_ca.paa`。新增图片要在 HTML 预加载并提供对应的 `.dzw.json` |
| 领取 | ID `claim-normal` 对应动作 `claimNormal`，`claim-premium` 对应 `claimPremium`。脚本会同时匹配动作和按钮 ID。两档的按钮、状态、进度分别更新 |
| 刷新与关闭 | `refreshCalendar` 重新获取状态与资源。`closePanel` 关闭。JSON 的 `returnToCalendar` 只滚动到 `calendar` |

## 按改动选择文件

- **调整外观**　从 `tools/remote/gui/pages/daily-check-in/style.css` 开始，公共颜色与组件放在 `tools/remote/gui/shared/css/daily-check-in/`。页面、图片和动作配置都需要由同一站点提供。保存后从游戏内点“刷新”。
- **调整展示与事件**　页面在 `tools/remote/gui/pages/daily-check-in/index.html`，纯 UI 步骤在同级 `actions.json`。`ui.*` 留给远程配置。服务端返回的业务值由 `Scripts/5_Mission/UI/DailyCheckIn/DCRDailyCheckInMenu.c` 绑定。
- **调整奖励与资格**　编辑专服生成的 `settings.json`，保留 `PageURL`、`Normal`、`Premium`、`PremiumUntil`，重启专服。更改现有奖品轮换无需更新页面。物品图标映射在 `Scripts/3_Game/Config/DCRCheckInSettings.c`。
- **改动业务规则**　从 `source/DailyCheckIn/Scripts/4_World/Entities/PlayerBase.c` 的 `OnRPC` 进入 `DCRCheckInService.Respond`。修改 Enforce Script 需要重新打包、部署匹配版本。网页中不可放玩家名单、存档或密钥。

只复制页面用于浏览器预览时，看不到真实的档位、日历绑定和领取结果。此示例尚未完成多人专服联调。
