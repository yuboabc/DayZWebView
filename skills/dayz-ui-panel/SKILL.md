---
name: dayz-ui-panel
description: 在 DayZ Mod 中新建、接入或修复游戏内 UI 面板、菜单、HUD、交易、背包、任务列表和弹窗时使用，即使用户没有提到 DZWebView。涵盖 HTML/CSS 布局与动效、position:fixed 浮层、z-index 遮挡、悬停提示和窗口置顶，原生物品与角色预览、地图选点、画布图表、MP4 视频、字体、Enforce Script 交互和 LoadURL 远程页面与缓存。普通网站、游戏外后台、纯服务端逻辑和模型动画不适用。
---

# DayZ 游戏内 UI 面板

新建 DayZ 界面时，默认用 DZWebView 渲染 HTML 和 CSS，由 DayZ Enforce Script 处理交互。根据用户指定的技术方案和现有工程决定如何接入。修改原生 Widget 界面时尊重已有实现，仅在任务需要时迁移到 DZWebView。

## 新建面板的文件规范

创建 DayZ UI 项目或给现有 Mod 新增面板前，先读 [项目结构与命名规范](references/PROJECT_STRUCTURE.md)，按其中的目录实际创建文件。用户明确指定其他结构时以该要求为准。维护旧面板时保留已有入口与资源路径，除非用户要求迁移。

- 以业务 PBO 的 `config.cpp` 所在目录为根。独立页面各用 `gui/pages/<page>/index.html` 和 `style.css`，私有图片放同级 `images/`。本地页面用 `LoadFile`，需要远程下发时用 `LoadURL`。避免在脚本里拼接 HTML 和 CSS。宿主布局共用 `gui/layouts/webview.layout`。
- 公用样式放 `gui/shared/css/`，按 `base.css`、`theme.css`、`components.css`、`animations.css`、页面 `style.css` 的顺序链接所需文件。公共图片放 `gui/shared/images/`。按需建目录，不为占位创建空文件。
- 面板控制器放 `Scripts/5_Mission/UI/<Panel>/<项目简称><Panel>Menu.c`。菜单注册和打开入口放 `Scripts/5_Mission/MissionGameplay.c` 或并入已有入口。HTML 管结构，CSS 管外观与动效，Enforce Script 管数据、事件和业务交互。
- 页面目录、类名选择器、元素 ID 和 CSS 变量用小写短横线。动作名用小驼峰，绑定键用点分层，Enforce 类名加项目前缀并用大驼峰，成员以 `m_` 开头，图片用小写下划线。
- 同一 Mod 共用现有公共样式和布局。SDK 演示中的平铺目录只用于了解 API。新增页面以本规范和技能随附的 FieldPanel 为准。

## 先确定接入位置

- 从当前 Mod 的 `config.cpp`、PBO 前缀、脚本模块、已有布局和菜单入口确定资源路径。优先复用已有的打开、关闭、输入锁、HUD、数据源与业务回调。避免重复注册按键、菜单 ID 或加载两份核心库。
- 现有项目带有自己的 DZWebView 版本时，以匹配该版本的源码和文档为准。完整仓库的核心入口是 `source/DZWebView/Scripts/3_Game/DZWebView.c`，四个本地示例和远程菜单入口见 `source/DZWebViewDemo/`，包含专服逻辑的示例见 `source/DailyCheckIn/`。仅安装本技能时使用随附的 `references/` 和 `assets/`。
- 接入新菜单时读 [接入方法](references/INTEGRATION.md)。可从 [FieldPanel 示例](assets/FieldPanel/) 取用 [菜单控制器](assets/FieldPanel/Scripts/5_Mission/UI/Duty/FieldPanelDutyMenu.c)、布局和页面。替换示例的资源前缀、类名、菜单 ID 和动作。示例不自带快捷键，也不保存业务数据。
- 核心依赖为 `CfgPatches.requiredAddons[]` 中的 `"DZWebView"`，保留原依赖。若项目缺少运行库且任务需要交付运行依赖，可使用 [随附核心 PBO](assets/DZWebView.pbo)。它是未签名的本地版本，不含演示菜单。开发面板本身无需另行安装游戏 Mod 或修改服务器。
- 独立分发 `@DZWebView` 且需要在已加载模组列表显示图标时，按[独立核心的图标](references/INTEGRATION.md#独立核心的图标)放置 [mod.cpp](assets/mod.cpp)。业务 Mod 仅引用该库时，保留业务 Mod 自己的名称和图标。

## 根据任务查资料

按需读取相应章节。文件路径相对于本技能目录。

| 需求 | 资料与关键选择 |
| --- | --- |
| 调用接口 | [脚本 API](references/API.md) 和 [机器可读签名](references/api.json)。按 `methods[].name` 找参数、默认值及用例。`clientOnly: true` 限客户端。`lifecycle` 为构造与析构，`internalHooks` 由引擎或组件调度 |
| 页面和动态数据 | [HTML](references/HTML.md)。文件页面用 `LoadFile`，字符串用 `LoadHTML`。文本绑定用 `SetData`，重复列表用 `template`、`$index` 和 `Repeat`。动态属性使用专用 API |
| 菜单被裁剪、提示跟随、弹窗置顶 | 先确认项目核心有[浮层接口](references/API.md#浮层接口)。在同一视图内跨容器用[固定浮层](references/CSS.md#固定浮层)，贴按钮用 `PlaceLayerAt`，跟随鼠标用 `MoveLayer`，恢复 CSS 用 `ResetLayerPosition`，同级置顶用 `BringLayerToFront`。仅移动时避免逐帧改样式和刷新 |
| 模型或地图穿透遮罩，弹窗抢输入 | 查[原生绘制顺序](references/RENDERING.md#浮层与原生控件的绘制顺序)和[浮层的输入与焦点](references/EVENTS.md#浮层的输入与焦点)。纯提示用 `pointer-events: none`。避免让三个带原生预览的窗口互相遮挡。宿主负责焦点约束和游戏输入 |
| 物品模型、玩家装备与交互预览 | 查[标签和属性](references/HTML.md#物品与角色预览)与[预览接口](references/API.md#原生预览接口)。本地页用 `<item-preview>` 和 `SetItemPreview` 显示物品类名对应的模型。`<player-preview>` 默认跟随本机，固定显示其他角色用 `SetPlayerPreview`。仅客户端可用 `RefreshPlayerPreview`、`GetPlayerPreviewWidget`。`LoadURL` 页面用图片或单独的本地视图 |
| 世界地图、营地标记、点击选点 | 查[原生地图](references/HTML.md#原生地图)和[地图接口](references/API.md#原生地图接口)。本地和远程页都能用 `<dayz-map>`，用 `SetMapView`、`AddMapMarker`、`ClearMapMarkers` 更新地图。选点先检查 `e.HasMapPosition`。客户端调用 `GetMapWidget` 读取视野和转换坐标 |
| 画布、折线图、仪表、路线绘制 | 查[画布与点击坐标](references/HTML.md#画布与点击坐标)和[画布接口](references/API.md#画布接口)。空的 `<canvas>` 用 `GetCanvas` 获取 `DZWebCanvas`，签名查 `canvas.methods`。整张重绘先 `Clear()`，点击先查 `e.HasCanvasPosition`。远程 `DrawImage` 使用页面已声明的图片 |
| MP4 视频、海报、进度条、全屏 | 查[视频播放](references/HTML.md#视频播放)、[视频接口](references/API.md#视频接口)和[远程视频](references/REMOTE.md#远程视频)。用 `<video src="videos/intro.mp4" controls></video>`，`GetVideo` 返回 `DZWebVideo`。查 `video.methods` 和 `video.events`，时间以毫秒计。长视频用服务端 FFmpeg 和 FFprobe 按需分段，`IsStreaming()` 查模式，`GetBufferedUntil()` 查连续缓冲。参考[短片示例](assets/Remote/gui/pages/route-video/index.html) |
| 远程 HTML、CSS、图片、加载动效和交互配置 | 先读 [远程页面和动作协议](references/REMOTE.md)。参考 [本机后端模板](assets/Remote/)、[页面](assets/Remote/gui/pages/expedition/index.html) 和 [actions.json](assets/Remote/gui/pages/expedition/actions.json)。`LoadURL` 自动显示骨架屏，图片需要同源 `.dzw.json` 响应，配置只控制 UI，业务由已注册的宿主动作处理 |
| 跨重启缓存、更新和离线恢复 | 确认核心包含 `DZWPageCache`，站点支持[版本清单](references/REMOTE.md#持久缓存和按文件更新)。保持入口 URL 稳定，重新 `LoadURL` 检查更新。`Refresh` 仅重绘。只缓存公开资源，业务数据由宿主重新同步 |
| 点击、表单、焦点、切页 | [事件与表单](references/EVENTS.md)。用 `data-action`、`RegisterAction` 和 `ScriptCaller.Create` 绑定 `void Handler(DZWebEvent e)`。动作参数取 `e.Argument`，输入取 `e.Value`，勾选取 `e.Checked` |
| 苹方、微软雅黑、字体注册和回退 | [字体注册](references/CSS.md#字体注册)。使用 `font-family: "PingFang SC", "Microsoft YaHei", sans-serif;`，另加载 `DZFonts.pbo`。内置核心支持选择字体，字体资源需单独安装。 |
| 视觉、响应式、中文裁剪 | [CSS 支持表](references/CSS.md)。按宿主视口安排 Flex/Grid、滚动、字号和行高。圆角背景不会自动把所有子控件裁成圆角 |
| 缩放、呼吸灯、过渡、关键帧 | [动画与变换](references/ANIMATION.md)。先确认属性可插值，优先用 CSS 驱动并由脚本切类。避免逐帧重建页面 |
| 解析失败、显示异常、点击无效 | [排错表](references/TROUBLESHOOTING.md)。区分脚本编译、文件读取、标记解析、布局和事件问题。加载失败时及时读取 `GetLastError()` |

## 落地约定

1. 使用 UTF-8。为宿主 FrameWidget 提供非零尺寸，在宿主创建后以成员 `ref DZWebView` 持有视图。关闭时释放引用并配合原菜单清理输入状态。临时显隐用 `Show`。
2. 只使用当前组件支持的 HTML、CSS 和脚本 API。页面不执行 JavaScript。`QueryIDs` 使用选择器，其他按 ID 操作的接口传裸 ID。对齐 HTML 的 ID、模板名、绑定键和已注册动作。
3. 外部文字通过 `SetData` 或 `SetText` 填充。交互连接到项目已有业务层。涉及交易、物品或权限的操作由服务端核验。缺少真实业务接口时说明具体缺口，区分本地演示与实际业务结果。
4. 按当前任务范围交付页面、样式与必要的脚本和配置改动，说明打开方式与新增依赖。查看打包规则是否保留 HTML、CSS、layout 和需要的 PAA 文件。
5. 用户要求检查 UI 时，若已安装 `DZWebViewTools`，优先用它预览布局和样式。原生物品、角色、地图及其相互遮挡以游戏客户端为准。仅在用户要求实机诊断时启动测试。诊断窗口用 **1920×1080**，以游戏内 `GetScreenSize()` 为准，响应式检查调整宿主尺寸。优先使用离线任务、游戏日志和 `dayz-game-capture` 采集画面，避免操作桌面。区分预览结果与实机结果。
