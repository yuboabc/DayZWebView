# DZWebView 开发手册

面向用 HTML、CSS 和 DayZ Enforce Script 开发客户端界面的开发者与 AI。适用于本包的 `DZWebView` 核心库，接口依据 `source/DZWebView/Scripts/3_Game/DZWebView.c`。组件在 DayZ 内用原生 Widget 和 Canvas 绘制。页面负责内容和样式，Enforce Script 负责行为和数据。运行时没有 JavaScript、浏览器 DOM、外部浏览器进程或前端框架。

## 直接交给其他 AI 的提示词

> 请以随附的 DZWebView 开发手册为接口依据，为我的 DayZ Mod 实现下方需求。先确定已有 PBO 前缀、宿主布局、菜单入口和业务数据来源。复用现有菜单时保留其生命周期与输入管理。新建页面按项目结构与命名规范组织。用 `gui/pages/<page>/index.html` 和同级 `style.css`，按需引用公共资源。如果只得到一段需求，按 FieldPanel 示例给出完整文件和明确的接入点。
>
> 用 UTF-8 HTML 描述结构，使用本手册列出的 CSS 子集，用 Enforce Script 持有 ref DZWebView 并绑定 ScriptCaller。所有动态文本走 SetData 或 SetText。宿主动作需有匹配的 RegisterAction 和 void 回调。远程页面的纯界面交互也可用动作 JSON，按远程页面章节实现。只调用业务 API，禁止杜撰方法、写 JavaScript 或直接依赖 DZW 内部类。
>
> 菜单、提示或对话框需要跨过父级裁剪时，查“固定浮层”和“浮层接口”。例如用 `position: fixed; z-index: var(--dzw-layer-dropdown);` 显示下拉菜单。菜单贴按钮用 `PlaceLayerAt`，跟随鼠标用 `MoveLayer`，恢复 CSS 位置用 `ResetLayerPosition`，同级置顶用 `BringLayerToFront`。先确认目标项目的核心包含这些 API。
>
> 需要物品或角色模型时，先查“物品与角色预览”和“原生预览接口”。本地页面使用 `<item-preview>` 或 `<player-preview>`。远程页面用图片，或让宿主单独创建本地预览视图。
>
> 需要任务世界地图时查“原生地图”和“原生地图接口”。本地和远程页都能放 `<dayz-map>`，手动打包核心时保留 `gui/map.layout`。用 Enforce 添加标记，鼠标选点先判断 `e.HasMapPosition`。
>
> 需要图表、路线或仪表时，查“画布与点击坐标”和“画布接口”。用空的 `<canvas>` 配合 `GetCanvas` 返回的 `DZWebCanvas`。用 `canvas.methods` 查绘图方法，全量重绘先 `Clear()`。
>
> 播放短片时查“视频播放”“视频接口”和“远程视频”。使用 `<video src="videos/intro.mp4" controls></video>` 与 `GetVideo`。`video.methods` 中时间按毫秒计，`video.events` 通过 `GetOnEvent()` 订阅。远程 MP4 需要同源清单和分块服务。长视频用服务端 FFmpeg、FFprobe 按需分段，查 `IsStreaming()` 和 `GetBufferedUntil()`。
>
> 请交付可复制的文件树、各文件完整内容、CfgPatches 依赖、PBO 前缀、创建与清理方式，并列出 HTML ID、动作名、事件参数和绑定键的对应关系。遇到未实现的浏览器特性时说明限制并采用手册支持的替代方案。区分已知源码行为与实际运行结果。
>
> 我的 Mod 前缀为【填写】，现有菜单或入口为【填写】，页面需求为【填写】，数据来源与操作为【填写】。

## 最短接入路径

1. 只使用核心 `DZWebView.pbo` 时，在调用方 Mod 的 `CfgPatches.requiredAddons[]` 现有列表中追加 `"DZWebView"`。保留调用方原有依赖。核心注册在 3_Game，菜单通常放在 5_Mission。`DZWebViewDemo.pbo` 用于体验四个本地示例及可选的远程路书。
2. 在宿主布局放一个有实际宽高的 `FrameWidgetClass`。控制器在宿主创建后构造视图，使用成员 `ref` 保持引用。每个视图持有自己的数据、页面、动作表和 URL 订阅。
3. 初始化时注册动作，设置初始数据，加载页面。页面加载成功后才按 ID 操作控件、展开模板。普通状态变化只更新对应键、类名或值。关闭时释放强引用。宿主负责光标、输入、HUD 和菜单生命周期。
4. 文件页面以 PBO 虚拟路径加载，保留 HTML、CSS、layout 和贴图资源。字符串页面只使用传入的 CSS、style 块或行内样式。诊断客户端统一使用 1920×1080，通过改变宿主尺寸检查小屏布局。

独立部署带图标的核心时，`@DZWebView/mod.cpp` 与 `Addons` 同级。`@DZWebView/Addons/DZWebView.pbo` 内保留 `gui/modicon_ca.paa`、`gui/modicon_hover_ca.paa` 和用于模组说明的 `stringtable.csv`。从源码打包时将 `source/DZWebView/mod.cpp` 复制到模组根目录，打包器跳过此文件。业务 Mod 只需声明依赖，保留自己的 `mod.cpp`。

需要苹方或微软雅黑时，在客户端和专服同时加载 [DZFonts](https://steamcommunity.com/sharedfiles/filedetails/?id=3866425344)，在页面或共享主题中设置 `body { font-family: "PingFang SC", "Microsoft YaHei", sans-serif; }`。不使用该字体时只加载核心即可。字体选择已并入核心，请移除旧的 `DCR_Fonts_WebView.pbo`，将 `DCR_Fonts.pbo` 替换为 `DZFonts.pbo`。

从旧版独立物品预览扩展升级时，移除 `DZWebViewItemPreview.pbo` 和调用方的 `"DZWebViewItemPreview"` 依赖，保留 `"DZWebView"` 和原有业务依赖。物品与角色预览均由核心提供。手动打包核心时保留 `gui/item.layout` 和 `gui/player.layout`。

下面的最小示例可以放进现有客户端脚本模块。只需要一个已经创建的宿主 Widget。

```cpp
class CampNotice
{
    protected ref DZWebView m_View;

    void CampNotice(Widget host)
    {
        m_View = new DZWebView(host);
        m_View.RegisterAction("ack", ScriptCaller.Create(OnAck));
        m_View.SetData("message", "北岸渡口今天开放");
        string html = "<section><p>{{message}}</p>";
        html += "<button type='button' id='ok' data-action='ack'>收到</button></section>";
        string css = "section { padding: 20px; color: #fff; background: #16252b; border-radius: 12px; }";
        css += "button { margin-top: 12px; background: #176450; } button:disabled { opacity: .5; }";
        if (!m_View.LoadHTML(html, css))
            Print("[CampNotice] " + m_View.GetLastError());
    }

    void OnAck(DZWebEvent e)
    {
        m_View.SetData("message", "已确认");
        m_View.SetDisabled(e.Id, true);
    }
}
```

```cpp
// 放在现有菜单的类成员区
protected ref CampNotice m_Notice;

// 放在 Init 中，创建 layoutRoot 之后。将 NoticeHost 换成布局中的控件名。
m_Notice = new CampNotice(layoutRoot.FindAnyWidget("NoticeHost"));

// 放在 Cleanup 中，释放宿主布局之前
m_Notice = null;
```

## 按任务选接口

| 需求 | 使用方式 |
| --- | --- |
| 加载自己的页面 | `LoadFile` 读取带本地样式表的文件。小型弹窗用 `LoadHTML`。远程页面用 `LoadURL` 和 `GetOnURLLoaded`。配套服务支持持久缓存与按文件更新。保持页面 URL 稳定，重复调用 `LoadURL` 检查更新，`Refresh` 只重绘 |
| 修改中文和动态列表 | `SetData` 配合 `{{key}}`。普通叶子用 `SetText`。`<template>` 配合 `Repeat` 和 `$index`，片段替换用 `SetInnerHTML` |
| 展示物品或玩家 | 本地页用 `SetItemPreview` 指定物品类名。`<player-preview>` 默认跟随自己，用 `SetPlayerPreview` 指定已有角色。`RefreshPlayerPreview` 和 `GetPlayerPreviewWidget` 仅在客户端编译 |
| 查节点、改样式 | `QueryIDs(".item")` 返回 ID 数组。`SetClass("item0", "selected", true)` 只改一个类。`SetStyleProperty` 更新一个声明。需要读取原生外框时才用 `GetWidgetById` |
| 响应点击 | `data-action="save"` 配合 `RegisterAction("save", ScriptCaller.Create(OnSave))`。读取 `e.Argument` 获取 data-value，`e.Value` 获取控件值 |
| 收集表单 | form 上写 `onsubmit="save"`，按钮写 `type="submit"`。`GetFormValues` 收集同名输入，`GetValue` 取单值。提交和校验由控制器完成 |
| 切换状态 | `SetVisible` 控制节点，`Show` 控制整张视图。`SetDisabled`、`SetOpen`、`SetChecked` 处理专有状态。`Focus`、`ScrollIntoView` 处理导航 |
| 播放动画 | CSS 定义 transition 或 animation，脚本用 `SetClass` 改状态。暂停用 animation-play-state，重播要先移除动画并 Refresh |
| 从现有工程改造 | 看完整 FieldPanel 文件和 SDK 的 `source/DZWebViewDemo`。`radio` 有搜索和列表，`checklist` 有表单，`route` 有地图和表格，`motion` 有动效和进度控制 |

**通用约定**　`QueryIDs("#ok")` 接受选择器，其他带节点 ID 的调用写 `"ok"`。模板名、ID、动作名、数据键要分别对齐。`GetElementById`、`SetHTML`、`ExecuteJavaScript`、`AddEventListener`、`AddClass`、`SetCSS` 都没有对应的同名方法。需要的操作从业务 API 章节选取。

## 如何使用完整的 FieldPanel 示例

示例目录为 `docs/examples/FieldPanel/`，单文件版手册末尾附全部文件。它演示一个值班登记菜单，输入呼号、勾选多个班次、重置、校验和关闭。所有状态只在当前菜单有效，没有联网和写档。新示例按本包源码编写，尚未单独在诊断客户端运行。要查看已有实机记录的演示，请参阅 SDK 根目录 README。

- 单独打包时以 FieldPanel 文件夹为 PBO 根，前缀为 `FieldPanel`。`config.cpp`、`$PBOPREFIX$`、`Scripts` 和 `gui` 位于同级。请勿直接将 docs 放入核心 PBO。完整构建处理核心、电台演示和每日签到。FieldPanel 按需要单独打包。
- 将 FieldPanel.pbo 与核心一起加载。在现有客户端 `MissionGameplay` 的按键或菜单入口中调用一次 `OpenFieldPanel();`。也可以用下方方法从其他客户端 5_Mission 控制器调用。示例不会自行绑定按键，也不会在已有菜单打开时叠加新菜单。
- 若已有自己的菜单注册和布局，只需取用页面、样式和控制器中的视图逻辑，改为自己的资源前缀，合并进已有 Init、Cleanup。独立示例使用菜单 ID `82370142`，如有冲突请更换。保留自己的输入锁和 HUD 策略。

```cpp
void ShowDutyPanel()
{
    MissionGameplay mission = MissionGameplay.Cast(g_Game.GetMission());
    if (mission)
        mission.OpenFieldPanel();
}
```

| 页面约定 | 控制器调用 |
| --- | --- |
| 宿主 `FieldHost`，页面 `FieldPanel/gui/pages/duty/index.html` | `new DZWebView(layoutRoot.FindAnyWidget("FieldHost"))` 和 `LoadFile` |
| `shift-row`、容器 `shifts`、`shift-0` 至 `shift-2` | `Repeat("shifts", "shift-row", 3)`。键为 `shift.0.name` 至 `shift.2.name` |
| `alias` 和同名 input 组 `shift` | `GetValue("alias")`，`GetFormValues("schedule", "shift")` 返回选中班次的字符串序号 |
| `editDuty`、`submitDuty`、`resetDuty`、`closePanel` | 共用 `Handle(DZWebEvent e)`。分别处理输入变化、表单提交、显式重置和关闭 |
| `{{duty.status}}` | `SetData("duty.status", text)` 更新提示 |

# DayZ UI 项目结构与命名规范

新建 DayZ UI 项目和独立面板时按此规范创建文件。目录树从业务 PBO 的 `config.cpp` 所在目录开始。沿用工程已有的源码工作区和打包输出位置。例如当工程使用 `source/YuTrader/` 时，以下 `YuTrader/` 就是这个目录。加载页面时不加 `source/`、`@Mod/Addons/` 或本地盘符。

## 标准目录

```text
YuTrader/
├── $PBOPREFIX$
├── config.cpp
├── inputs.xml
├── Scripts/
│   ├── 3_Game/
│   │   ├── Config/
│   │   ├── Data/
│   │   └── Constants/
│   ├── 4_World/
│   │   ├── Entities/
│   │   └── Actions/
│   └── 5_Mission/
│       ├── MissionGameplay.c
│       └── UI/
│           ├── Trader/YuTraderMenu.c
│           ├── Sell/YuSellMenu.c
│           └── History/YuHistoryMenu.c
└── gui/
    ├── layouts/
    │   └── webview.layout
    ├── shared/
    │   ├── css/
    │   │   ├── base.css
    │   │   ├── theme.css
    │   │   ├── components.css
    │   │   └── animations.css
    │   └── images/
    │       ├── icons/
    │       └── backgrounds/
    └── pages/
        ├── trader/
        │   ├── index.html
        │   ├── style.css
        │   └── images/
        ├── sell/
        │   ├── index.html
        │   ├── style.css
        │   └── images/
        └── history/
            ├── index.html
            ├── style.css
            └── images/
```

仅创建实际用到的目录和文件。单页项目也用 `gui/pages/<page>/index.html`、`style.css` 和对应控制器。增加第二页时复用已有的宿主布局、主题与通用控件。只有在需要自定义按键时才创建 `inputs.xml` 并在 CfgMods 中注册。没有图像、实体或动作时省去相应目录。项目中已有面板的小修保留原路径。

## 目录职责

| 文件或目录 | 职责 |
| --- | --- |
| `$PBOPREFIX$`、`config.cpp` | PBO 虚拟前缀与插件配置。业务插件在 `CfgPatches.requiredAddons[]` 的原依赖中追加 `"DZWebView"`，保留原有脚本注册。多业务 Mod 共用同一份核心依赖 |
| `Scripts/3_Game/` | 按需要拆分配置类型、共享数据结构和常量。避免在这里引用 5_Mission 的菜单类 |
| `Scripts/4_World/` | 按需要实现游戏实体与玩家交互动作。页面样式和控件只由界面层管理 |
| `Scripts/5_Mission/MissionGameplay.c` | 注册菜单、处理打开入口。已有入口就合并进去，复用其按键和打开条件 |
| `Scripts/5_Mission/UI/<Panel>/` | 每个独立业务面板有对应控制器。持有视图，协调加载、事件、数据绑定、既有业务接口和页面清理。一个菜单内的多个子页面可共用宿主和菜单 ID |
| `gui/layouts/webview.layout` | DayZ 原生宿主布局。给 WebView 提供有尺寸的 FrameWidget，按布局中的真实控件名查找 |
| `gui/shared/css/base.css` | 盒模型、默认边距、文字基础规则 |
| `gui/shared/css/theme.css` | 在 `:root` 上集中定义颜色、字号、圆角、间距变量。可用 `--ui-font: "Microsoft YaHei", sans-serif` 并在 `body` 设置 `font-family: var(--ui-font)`。显示微软雅黑需加载 `DZFonts.pbo` |
| `gui/shared/css/components.css` | 可复用的按钮、输入框、卡片、标签、列表外观和状态 |
| `gui/shared/css/animations.css` | 可复用过渡、关键帧、入场和呼吸动效。脚本切换状态类，避免逐帧重画页面 |
| `gui/pages/<page>/index.html` | 页面结构、模板、文本绑定和命名动作。正式页面单独保存为 UTF-8 文件，不在脚本中拼接整页或运行 JavaScript |
| `gui/pages/<page>/style.css` | 本页布局、局部样式与响应式调整。优先用本页根类限制选择器范围 |
| `gui/pages/<page>/images/` | 本页专用贴图。公共图标和背景分别归入 `gui/shared/images/icons/` 与 `gui/shared/images/backgrounds/` |

## 命名与对应关系

| 对象 | 格式 | 示例 |
| --- | --- | --- |
| 页面目录 | 小写短横线 | `trade-history` |
| CSS 类名 | 小写短横线 | `.product-card` |
| HTML ID 与模板 ID | 小写短横线，页内唯一 | `product-list`、`product-row`、`product-$index` |
| CSS 自定义属性 | 双短横线后接小写短横线 | `--color-primary`、`--radius-medium` |
| 动作键 | 小驼峰 | `purchaseItem` |
| 文本绑定键 | 点分层级 | `{{player.balance}}`、`{{item.$index.name}}` |
| 控制器目录 | 页面名对应的大驼峰 | `TradeHistory` |
| Enforce 类名与文件名 | 项目简称或前缀加大驼峰，文件名与类名一致 | `YuTradeHistoryMenu.c` |
| 脚本成员 | `m_` 加大驼峰 | `m_WebView` |
| 图片 | 小写下划线，保留 DayZ 贴图后缀 | `shop_banner_co.paa`、`close_icon_ca.paa` |

例如 `gui/pages/trade-history/index.html` 对应 `Scripts/5_Mission/UI/TradeHistory/YuTradeHistoryMenu.c`。沿用项目既有类名前缀，避免与其他 Mod 重名。控件标签的 for 与 input 的 ID、动作属性与 RegisterAction、文本占位符与 SetData 使用完全相同的键。

## 页面资源引用

`gui/pages/trader/index.html` 按下列顺序链接实际存在的样式表。页面样式最后加载。共享文件相对于页面上溯两层，避免使用 `@import`。未创建某个公共文件时同时省略对应的 link。

```html
<!doctype html>
<html lang="zh-CN">
<head>
  <meta charset="utf-8">
  <link rel="stylesheet" href="../../shared/css/base.css">
  <link rel="stylesheet" href="../../shared/css/theme.css">
  <link rel="stylesheet" href="../../shared/css/components.css">
  <link rel="stylesheet" href="../../shared/css/animations.css">
  <link rel="stylesheet" href="style.css">
</head>
<body>
  <main class="trader-page">
    <h1>交易市场</h1>
    <p>余额 {{player.balance}}</p>
    <section id="product-list"></section>
    <button type="button" class="btn btn-primary" data-action="purchaseItem">购买</button>
  </main>
</body>
</html>
```

在控制器中用 PBO 虚拟路径创建宿主并加载。以下片段使用示例中的 `FieldHost`，实际项目使用相应布局名。`OnPurchaseItem` 由控制器实现，签名为 `void OnPurchaseItem(DZWebEvent e)`。

```cpp
layoutRoot = g_Game.GetWorkspace().CreateWidgets("YuTrader/gui/layouts/webview.layout");
m_WebView = new DZWebView(layoutRoot.FindAnyWidget("FieldHost"));
m_WebView.RegisterAction("purchaseItem", ScriptCaller.Create(OnPurchaseItem));
if (!m_WebView.LoadFile("YuTrader/gui/pages/trader/index.html"))
    Print(m_WebView.GetLastError());
```

- 页面内 img 的路径相对 HTML，独立样式表的 `url()` 相对该 CSS 文件。页面自己的图用 `images/shop_banner_co.paa`。同一张公共图标在页面中写 `../../shared/images/icons/coin_ca.paa`，在 `gui/shared/css/components.css` 中写 `../images/icons/coin_ca.paa`。
- 页面短片放 `gui/pages/<page>/videos/`，共享短片放 `gui/shared/videos/`，海报沿用 `images/`。本地打包保留 `.mp4` 和同名可选 `.srt`。远程视频放入站点的同一相对目录。服务提供清单和视频分块响应，分段模式只需保留源 MP4，服务端按需生成可播放的片段。播放器控制留在宿主脚本。
- 页面只负责界面交互。状态和操作通过控制器接入真实业务层。仅将可信模板传给片段接口，外部数据用 `SetData`。常规布局和动效通过 CSS 实现。
- 打包规则要保留嵌套目录及 `.html`、`.css`、`.layout`、`.paa` 资源，确保脚本模块包含新控制器。内置 FieldPanel 展示了最小的实际目录和文件引用关系。

## 远程页面的目录

仅在需要远程下发时，将站点的 `gui/pages/<page>/` 和 `gui/shared/` 放进项目已有的 HTTP 服务根目录。保留上面的相对结构。公共样式按原顺序链接。没有既有服务时可以从 后端模板 复制到项目的 `tools/remote/`。DayZ 菜单、`webview.layout`、权限和业务回调留在本地 Mod。

- 页面文件为 `index.html` 和 `style.css`，可选的 `actions.json` 也放在该页目录，由 `<link rel="dz-actions" href="actions.json">` 声明。远程页面内部使用 `ui.*` 数据键，宿主持有的数据用其他前缀。动作名与本地注册名冲突时，本地优先。
- 私有图片用 `images/`，共享图片用 `gui/shared/images/`。HTML 和 JSON 中的图片相对 HTML，独立 CSS 的 `url(...)` 相对对应的 CSS。标记保留 PNG、JPEG、WebP 或 PAA 原路径，站点提供附加 `.dzw.json` 的响应。建议明确图片宽高。需要运行时切换的图片先在页面、CSS、动作或 `preload` 中声明。
- 配套资源服务会按公开文件内容生成版本清单。入口 URL 保持固定，保留 `__dzw_manifest` 和 `__dzw_v` 查询参数。新的资源版本由 `LoadURL` 检查。客户端缓存写到 `$profile:DZWebView`，不进源码、PBO 或 HTTP 站点。详见增量更新。
- 控制器在初始化时订阅一次 `GetOnURLLoaded()`，再调用 `LoadURL`，完成后才查新页元素。加载中由核心显示骨架屏或刷新指示条，避免另建全白遮罩。仅开放所需的命名回调。协议、限制和示例见 远程页面。

# DZWebView 脚本 API

适用范围为核心包 `DZWebView` 的 `3_Game` 模块。入口在 `source/DZWebView/Scripts/3_Game/DZWebView.c`。本章覆盖 `DZWebView` 的业务方法、构造和析构、`DZWebCanvas` 绘图方法和 `DZWebVideo` 播放方法。末尾另列由引擎或组件自身调度的入口。接口清单中的 `clientOnly: true` 表示只在客户端使用。

以下每个代码块是独立用法，`view` 代表宿主保存的实例。按 ID 查找时写 `"send"`，只有 `QueryIDs` 使用 `"#send"` 这样的选择器。方法名、ID、模板名、动作名和绑定键区分大小写。数组结果先赋给局部变量再遍历。带默认值的尾部参数可以省略。

- 成功换页保留视图、宿主数据、动作与 URL 订阅，带远程配置的页面会重新初始化 `ui.*` 数据，重建节点、输入状态、焦点和滚动位置。所有新加载先解除上一个请求，即使新加载失败也是如此。解析失败保留当前页面。
- 普通修改立即更新节点数据，视觉变化合并到下一次 GUI 队列处理。测量前需要同步时调用 `Refresh()`。若目标是窗口化列表项，先滚入视口再访问原生控件。
- `DZWebEvent` 处理器形如 `void OnSave(DZWebEvent e)`。字符串字段有 `Type`、`Action`、`Id`、`Value`、`Argument`。勾选状态取 `Checked`。地图选点检查 `HasMapPosition` 后读 `MapPosition` 的世界坐标。画布点击检查 `HasCanvasPosition` 后读 `CanvasPosition` 的逻辑坐标。URL 回调单独使用 `void OnPageLoaded(bool success, string reason)`。

## 宿主与生命周期

### `void DZWebView(Widget parent)`

在已有、尺寸非零的 Widget 下创建视口，注册 GUI 更新。用成员 ref 持有实例和回调对象。构造函数由 new 调用。

```cpp
ref DZWebView view = new DZWebView(host);
```

### `void ~DZWebView()`

最后一个强引用释放时自动调用 Destroy。示例是释放引用的写法，勿显式调用析构函数。

```cpp
view = null;
```

### `Widget GetRoot()`

取得组件创建的视口，加载页面前也可取。它的父级才是传入的宿主。禁止自行 Unlink 或替换组件的事件处理器。

```cpp
Widget viewport = view.GetRoot();
```

### `void Show(bool visible = true)`

隐藏时释放输入焦点、拖动、悬停与按下状态，可能触发 change、blur。隐藏整页会释放角色预览控件，保留绑定。Show() 重新显示并刷新。同一页、数据和动作继续保留。

```cpp
view.Show(false);
```

### `void Refresh()`

立即合并并处理待刷新的样式、布局和绘制。检查远程版本请重新调用 LoadURL。没有页面或视口为零时无法绘制。连续赋值后需要立即测量、分隔两次动画状态时才手动调用。

```cpp
view.Refresh();
```

### `bool IsAnimating()`

检查远程加载动效和页面活动动画队列，包含过渡、等待和无限循环。暂停或仅保持末帧的动画会退出队列。待刷新的改动需先处理，隐藏视图也可能保留队列。

```cpp
bool active = view.IsAnimating();
```

### `void Destroy()`

终止该实例，解绑 GUI 更新、请求和事件，移除视口，清空页面与动作。已提交的磁盘缓存保留。显式关闭后释放引用，不再复用该实例。

```cpp
view.Destroy();
```

## 加载与错误

### `bool LoadFile(string path)`

同步读取 DayZ 虚拟路径的 UTF-8 页面，允许本地样式表。读取或解析失败返回 false，可查 GetLastError。以页面目录为相对路径基准。

```cpp
bool ok = view.LoadFile("FieldPanel/gui/pages/duty/index.html");
```

### `bool LoadHTML(string html, string css = "")`

同步解析字符串，先读 css 参数，再读页面内的 style。禁止外部样式表，图片宜用以 / 开头的 PBO 虚拟路径。解析失败返回 false。

```cpp
bool ok = view.LoadHTML("<p id='info'>就绪</p>", "p { color: #80e9c7; }");
```

### `string GetLastError()`

读取最近一次保存的错误，成功加载时清空。加载、片段和样式语法错误常写入它，查询未命中和许多参数错误不会写入。应在相关调用失败后立即读取。

```cpp
string reason = view.GetLastError();
```

### `ScriptInvoker GetOnURLLoaded()`

返回本视图复用的 ScriptInvoker。在发起请求前订阅一次，回调为 void OnPageLoaded(bool success, string reason)。成功表示页面就绪，包括打开时从本地完整缓存恢复。需要提前退订时对同一对象调用 Remove(OnPageLoaded)。

```cpp
view.GetOnURLLoaded().Insert(OnPageLoaded);
```

### `bool LoadURL(string url)`

异步 GET。只接受以小写 http:// 或 https:// 开头且有主机的绝对地址，忽略片段。true 表示已受理，完成结果看回调。立即失败返回 false 并记录错误，不会再触发该次回调。自动显示骨架屏，已有内容时只加顶部加载条。同源样式、动作配置和图片就绪后才切换页面。支持清单的服务会按文件版本增量下载并跨重启复用缓存。打开失败可回退到同 URL 的完整缓存，同页刷新失败保留当前状态。详见远程页面章节。

```cpp
bool started = view.LoadURL("https://example.org/panel");
```

### `bool IsLoading()`

判断当前视图是否仍关联一个请求。完成回调执行前已解除关联。此值不代表网络层是否仍在传输旧请求。

```cpp
bool waiting = view.IsLoading();
```

### `void CancelLoad()`

解除当前请求与本视图的关联。被解除的请求不再通知此视图，旧页面保留。不会重置其他 Mod 可能共用的 REST 上下文。

```cpp
view.CancelLoad();
```

## 节点、数据与片段

### `array<string> QueryIDs(string selector)`

按文档顺序返回有 ID 的匹配元素，同一元素只返回一次。包括隐藏或尚无 Widget 的节点。无页面、无匹配或选择器编译失败均返回空数组。结果是快照。

```cpp
array<string> ids = view.QueryIDs("#jobs > button.ready, #more");
```

### `Widget GetWidgetById(string id)`

返回节点的外层 Frame。ID 不存在、尚未绘制或被窗口化释放时为 null。非空也可能不可见。换页、替换片段和滚动后重新获取。

```cpp
Widget frame = view.GetWidgetById("jobs");
```

### `string GetAttribute(string id, string name)`

读取标记属性，属性名转小写。缺少节点、属性或空值都可能返回空串。布尔属性可用属性选择器检查。输入框实时值和选中状态走专用 API。

```cpp
string tag = view.GetAttribute("send", "data-value");
```

### `bool SetAttribute(string id, string name, string value)`

可写 class、style、title、data-*（排除 data-action）、aria-*。img 可改 src 和 data-dayz-src，video 可改 src。data-value 同步更新事件 Argument。视频换源会清除旧进度并保留播放器订阅，按原 autoplay 和 preload 设置准备新文件。未接受的属性或路径返回 false。

```cpp
view.SetAttribute("send", "data-value", "east");
```

### `void SetData(string key, string value)`

设置单个字符串键并更新所有关联的文本绑定。宿主数据可在加载前写入，换页仍保留。在带动作配置的远程页面上，写入 `ui.*` 只影响本页。相同值不重复刷新。键不存在时占位符显示空串，值按纯文本使用。

```cpp
view.SetData("job.0.title", "检查水源");
```

### `string GetText(string id)`

递归合并真实子树的文本，br 插入换行。伪元素和输入值不计入正文。未命中返回空串。

```cpp
string label = view.GetText("title");
```

### `bool SetText(string id, string text)`

直接替换普通文字叶子的文本。找不到目标、有绑定、有子节点或目标为 input、img、item-preview、player-preview、dayz-map、canvas 时返回 false。已绑定文本请改用 SetData。

```cpp
view.SetText("title", "补给登记");
```

### `bool SetInnerHTML(string id, string html)`

解析成功后替换子树，去掉容器自身的旧文本和绑定，重置其纵向滚动位置。允许复用被替换子树的 ID。传空串清空。无效容器、冲突 ID 或片段错误会返回 false 并保留原内容。

```cpp
bool ok = view.SetInnerHTML("jobs", "<p id='hint'>暂无任务</p>");
```

### `bool AppendHTML(string id, string html)`

向容器末尾追加片段，保留原有文本、绑定和子节点。新 ID 必须全局唯一。容器或片段不合法时返回 false，原内容保持不变。

```cpp
bool ok = view.AppendHTML("jobs", "<p id='next'>待领取</p>");
```

### `bool Repeat(string id, string templateId, int count)`

把模板中所有 $index 替换为从 0 开始的十进制序号，拼接后调用 SetInnerHTML。0 清空容器。负数、模板不存在或生成片段失败返回 false。

```cpp
bool ok = view.Repeat("jobs", "job-row", 3);
```

### `bool RemoveElement(string id)`

从父容器删除节点及全部后代并更新索引，找不到 ID 时返回 false。绑定数据仍在视图中。正在输入的节点被移除时不要依赖 blur 保存数据。

```cpp
bool removed = view.RemoveElement("job2");
```

## 浮层接口

在当前视图中移动或置顶 `position: fixed` 的元素。传裸 ID。接口会先处理已排队的页面更改，因此 `SetVisible("menu", true)` 后可直接定位。目标不存在、未挂载、已从布局中隐藏或已切回普通定位时返回 `false`。四个方法均不创建窗口，也不切换键盘焦点。

### `bool BringLayerToFront(string id)`

把固定浮层移到相同非负 z-index 的最前面，不改变 CSS 或 DOM。已在最前面也返回 true。负值层及普通节点返回 false。需要越过更高的层时请调整 CSS 层级。

```cpp
bool raised = view.BringLayerToFront("inventory");
```

### `bool MoveLayer(string id, float x, float y, bool constrain = true)`

按当前 WebView 视口左上角起算的物理像素移动固定浮层，默认将位置限制在视口内。传 false 可移到边界外。仅移动时复用现有控件，不必调用 Refresh。重复传入相同坐标和约束会直接返回。

```cpp
bool moved = view.MoveLayer("tip", 120, 48);
```

### `bool PlaceLayerAt(string id, string anchorId, float gap = 4)`

将固定浮层左边对齐可见锚点，默认下方间距 4 个物理像素。下方放不下且上方空间更大时向上打开，再限制在视口内。任一控件缺失或不可见时返回 false。只定位一次，锚点移动后按需重调。

```cpp
bool placed = view.PlaceLayerAt("menu", "more", 6);
```

### `bool ResetLayerPosition(string id)`

清除 MoveLayer 或 PlaceLayerAt 留下的位置覆盖，恢复当前 CSS 的定位。有效浮层即使未设置过手动位置也返回 true。层级和显示状态不变。

```cpp
bool restored = view.ResetLayerPosition("tip");
```

**跟随鼠标。** 由宿主传入屏幕像素坐标。进入时显示提示，移动时只更新位置，离开时隐藏。下例中的 `m_View` 是宿主持有的 `ref DZWebView`。

```cpp
void MoveTip(int mouseX, int mouseY)
{
    float originX, originY;
    m_View.GetRoot().GetScreenPos(originX, originY);
    m_View.MoveLayer("tip", mouseX - originX + 12, mouseY - originY + 16);
}
```

位置覆盖在隐藏再显示后仍保留。需要回到 CSS 位置时，在浮层显示期间调用 `ResetLayerPosition`。切回普通定位或回收控件会清除覆盖。宿主改变尺寸时，默认受约束的手动位置会按新视口重新限制，锚点不会被自动追踪。层级变量和完整菜单例子见“固定浮层”。

## 原生预览接口

在客户端用 `LoadFile` 或 `LoadHTML` 加载页面，等目标节点存在后再设置预览。通过 `Repeat` 生成的节点要等模板展开后再绑定。`LoadURL` 页面及其动态片段不能创建预览。两个设置方法返回的是节点更新结果，模型要到绘制时才会出现。

### `bool SetItemPreview(string id, string kind, float yaw = 0)`

设置本地 `<item-preview>` 的 DayZ 物品类名和水平角度（度）。传空类名清空。ID 缺失、标签不符或来源为远程时返回 false。返回 true 也可能因类名无效而留空。

```cpp
view.SetItemPreview("supply", "FirstAidKit", 45);
```

### `bool SetPlayerPreview(string id, DayZPlayer player, float yaw = 0, float zoom = 1)`

将本地 `<player-preview>` 绑定到已有的 DayZPlayer，设置水平角度（度）和缩放倍率。显示倍率限制在 0.62 至 3。传 null 清空，恢复跟随本机角色用 SetAttribute(id, "data-player", "self")。ID 缺失、标签不符或来源为远程时返回 false。

```cpp
view.SetPlayerPreview("survivor", g_Game.GetPlayer(), 30, 1.2);
```

### `bool RefreshPlayerPreview(string id)`

仅客户端。先处理待绘制的更改，再同步角色、手持物和装备并刷新外观。目标没有可用的角色预览控件时返回 false。普通换装会自动同步，无需逐帧调用。

```cpp
bool ready = view.RefreshPlayerPreview("survivor");
```

### `PlayerPreviewWidget GetPlayerPreviewWidget(string id)`

仅客户端。处理待绘制的更改后返回原生 PlayerPreviewWidget。节点、控件或角色尚未就绪时可返回 null。控件由视图管理，隐藏再显示、换页或列表重建后需重新获取。GetWidgetById 返回的是外层 Frame。

```cpp
PlayerPreviewWidget preview = view.GetPlayerPreviewWidget("survivor");
```

## 原生地图接口

### `bool SetMapView(string id, vector center, float scale = 0.33)`

设置 `<dayz-map>` 的世界中心和原生比例，并更新 data-center、data-scale。目标缺失、标签不符、比例不在 (0, 1] 时返回 false。只修改一项可用 SetAttribute，原生拖动和缩放后的实时值从 GetMapWidget 读取。

```cpp
view.SetMapView("routeMap", Vector(7500, 0, 7600), 0.20);
```

### `bool AddMapMarker(string id, vector position, string label = "", int color = 0xffe34c39, string icon = "")`

向指定地图追加一个标记。颜色为 ARGB，icon 为游戏资源路径，留空使用 DayZ 营地图标。中文等非 ASCII 文字使用随图标定位的中日韩字体标签，不继承 CSS 的 `font-family`。目标缺失或标签不符返回 false。标记记录在当前节点，窗口化列表重建后恢复，换页或替换节点后清空。

```cpp
view.AddMapMarker("routeMap", Vector(7500, 0, 7600), "营地", ARGB(255, 224, 64, 38));
```

### `bool ClearMapMarkers(string id)`

清空这一张地图的原生用户标记、文字标签和节点保存的标记。目标缺失或标签不符返回 false。要只更新一个点，可在业务层保留列表，清空后重新添加所需标记。

```cpp
view.ClearMapMarkers("routeMap");
```

### `MapWidget GetMapWidget(string id)`

仅客户端。先处理待绘制的更改，再返回原生 MapWidget。目标错误或控件尚未创建、已被回收时返回 null。可调用 GetMapPos、GetScale、MapToScreen、ScreenToMap。GetWidgetById 返回外层 Frame。换页和列表重建后重新获取控件。

```cpp
MapWidget terrain = view.GetMapWidget("routeMap");
```

## 视频接口

### `DZWebVideo GetVideo(string id)`

在 DZWebView 上按裸 ID 获取客户端播放器。页面未加载、节点不存在或标签不匹配返回 null。换页、替换节点或重建模板后重新获取并绑定事件。

```cpp
DZWebVideo player = view.GetVideo("briefing");
```

以下方法在 `DZWebVideo` 上调用。时间均为毫秒。`docs/api.json` 中的 `video.methods` 列出签名和用例，`video.events` 列出可订阅的事件。

### `ScriptInvoker GetOnEvent()`

订阅播放器事件。签名为 `void OnVideo(DZWebVideo player, string name)`，回调由 GUI 队列分发。用 `Remove(OnVideo)` 解除订阅。

```cpp
player.GetOnEvent().Insert(OnVideo);
```

### `bool Play()`

请求播放或继续，预加载被关闭时会开始取片。返回 true 表示已接受请求。实际开始以 play 事件或 IsPlaying 为准。失效或已报错的播放器返回 false。

```cpp
bool accepted = player.Play();
```

### `void Pause()`

暂停并保留当前位置，同时取消尚未开始的自动播放。

```cpp
player.Pause();
```

### `void Stop()`

停止播放并清除待执行的定位。指定了海报时重新显示海报。

```cpp
player.Stop();
```

### `bool Seek(int milliseconds, bool preload = true)`

按整片毫秒定位，负值返回 false，超出时长时取片尾。分段播放会直接请求目标段，并保留暂停或播放意图。preload 控制原生 SetTime 是否预取目标帧。自定义远程进度条可在拖动时预览时间，松开后调用一次 Seek。实际显示时间取决于解码帧。

```cpp
bool accepted = player.Seek(4000);
```

### `void SetLooping(bool looping)`

开启或关闭整片循环，覆盖初始化时的 loop 属性。分段播放在最后一段结束后返回首段。

```cpp
player.SetLooping(true);
```

### `bool IsLooping()`

返回当前循环设置。

```cpp
bool looping = player.IsLooping();
```

### `void SetSubtitles(bool enabled)`

切换原生播放器的字幕开关。仅适用于引擎能够识别的配套字幕。

```cpp
player.SetSubtitles(false);
```

### `bool SetFullscreen(bool enabled)`

将同一个播放器切到游戏视口，或放回 CSS 布局。控件还没创建或请求放大不可见的控件时返回 false。

```cpp
bool changed = player.SetFullscreen(true);
```

### `bool IsFullscreen()`

返回当前是否在游戏视口全屏显示。

```cpp
bool expanded = player.IsFullscreen();
```

### `bool IsPlaying()`

原生 VideoWidget 正在播放且播放器可见时返回 true。隐藏、等待取片和仅请求播放时返回 false。

```cpp
bool playing = player.IsPlaying();
```

### `bool IsBuffering()`

查询解码器是否正在缓冲，或播放是否在等待尚未就绪的目标段。首段准备阶段查 IsLoading。正常后台预取不会使该值变为 true。

```cpp
bool waiting = player.IsBuffering();
```

### `bool IsLoaded()`

原生解码器成功打开当前视频的首个播放文件后返回 true。分段视频仍可能有未下载的片段。

```cpp
bool opened = player.IsLoaded();
```

### `bool IsLoading()`

素材准备或原生打开期间返回 true。预加载关闭且还未请求播放或定位时返回 false。

```cpp
bool loading = player.IsLoading();
```

### `float GetDownloadProgress()`

返回 0 到 1 的准备进度。整文件按已接收字节计，分段时按已缓存段数加上在传片段的进度再除以总段数，含跳转后不连续的部分。播放就绪以 loaded 为准。

```cpp
float progress = player.GetDownloadProgress();
```

### `bool IsStreaming()`

当前片源已协商为按需分段播放时返回 true。本地文件、整文件传输和远程模式尚未确定时返回 false。

```cpp
bool segmented = player.IsStreaming();
```

### `int GetBufferedUntil()`

从当前播放位置向后连续可用的片段末端，单位为整片毫秒。遇到缺段即停止，当前段未完成时返回当前位置。整文件打开后返回总时长，打开前返回 0。

```cpp
int aheadMs = player.GetBufferedUntil() - player.GetTime();
```

### `string GetLastError()`

返回播放器的取片、写入或解码错误。没有错误时为空字符串。HTML 解析错误从视图的 GetLastError 读取。

```cpp
string reason = player.GetLastError();
```

### `int GetTime()`

返回整片时间轴上的当前位置，单位毫秒。原生控件未就绪时返回待定位值或 0。

```cpp
int current = player.GetTime();
```

### `int GetDuration()`

返回整片时长，单位毫秒。分段模式取得时间轴后即可读取，整文件模式在解码器加载后可读。尚未取得时返回 0。

```cpp
int duration = player.GetDuration();
```

### `VideoState GetState()`

读取整片的 VideoState 枚举值 NONE、PLAYING、PAUSED、STOPPED 或 FINISHED。尚未打开时返回 NONE。隐藏期间冻结的播放状态返回 PAUSED。跨段等待不会把整片标记为 FINISHED，可结合 IsBuffering 查询。

```cpp
VideoState state = player.GetState();
```

## 画布接口

### `DZWebCanvas GetCanvas(string id)`

在 DZWebView 上按裸 ID 查找 `<canvas>`，没有页面、节点缺失或标签不符时返回 null。节点还没有原生控件时也能记录绘图指令。节点替换、模板重建或换页后需要重新获取。

```cpp
DZWebCanvas canvas = view.GetCanvas("chart");
```

以下方法在返回的 `DZWebCanvas` 上调用。`docs/api.json` 中的 `canvas.methods` 单独列出它们。坐标原点为内容区左上角，X 向右，Y 向下。`vector` 点只读取前两项。颜色为 `0xAARRGGBB` 或 `ARGB(a, r, g, b)`。图形按调用顺序叠加，线宽、半径、字体大小和矩形尺寸取正数。

### `int GetWidth()`

返回 HTML width 指定的逻辑宽度，省略时为 300。CSS 显示宽度不改变此值。

```cpp
int w = canvas.GetWidth();
```

### `int GetHeight()`

返回 HTML height 指定的逻辑高度，省略时为 150。CSS 显示高度不改变此值。

```cpp
int h = canvas.GetHeight();
```

### `vector ScreenToCanvas(float x, float y)`

把屏幕像素转换到画布坐标，包含内容区偏移及缩放，保留越界值。画布尚未显示或尺寸为零时返回 (-1, -1, 0)。坐标换算适用于未旋转的画布和父级。

```cpp
vector point = canvas.ScreenToCanvas(mouseX, mouseY);
```

### `vector CanvasToScreen(float x, float y)`

把逻辑点转换为屏幕像素。未显示或尺寸为零时返回 (-1, -1, 0)。修改布局后需要立即换算时先调用 view.Refresh()。

```cpp
vector pixel = canvas.CanvasToScreen(150, 75);
```

### `void Clear()`

清空绘图记录和当前图形、文字、图片。保留元素、CSS 背景及事件。刷新动态图表时先清空再画当前帧。

```cpp
canvas.Clear();
```

### `void DrawLine(float x1, float y1, float x2, float y2, float width, int color)`

在两点之间绘制带抗锯齿的圆头线段，width 为线宽。连续折线可使用 `DrawPolygon(points, width, color, false)`，避免半透明接点重复着色。

```cpp
canvas.DrawLine(20, 100, 200, 50, 3, 0xff00ff88);
```

### `void DrawRect(float x, float y, float width, float height, float lineWidth, int color)`

以左上角、宽高和线宽画空心矩形，描边以边界为中心。

```cpp
canvas.DrawRect(10, 10, 120, 60, 2, 0xff99bbcc);
```

### `void FillRect(float x, float y, float width, float height, int color)`

按左上角和宽高填充矩形，可用于柱状图和半透明选区。

```cpp
canvas.FillRect(50, 50, 100, 60, 0xff3498db);
```

### `void DrawCircle(float x, float y, float radius, float width, int color)`

按圆心、半径和线宽绘制圆环。圆环、圆弧和实心圆默认按像素覆盖率平滑边缘。

```cpp
canvas.DrawCircle(80, 75, 40, 3, 0xff88ddcc);
```

### `void FillCircle(float x, float y, float radius, int color)`

按圆心和半径填充实心圆。保持 CSS 内容区与逻辑画布同宽高比可避免显示为椭圆。

```cpp
canvas.FillCircle(200, 90, 12, 0xffff5500);
```

### `void DrawArc(float x, float y, float radius, float startAngle, float endAngle, float width, int color)`

按起止角度绘制圆弧，单位为度。0° 在正右，正角度顺时针，负方向可逆时针绘制。起止差限制在一圈内，相同角度不绘制。

```cpp
canvas.DrawArc(75, 75, 48, -90, 180, 6, 0xff57dab8);
```

### `void DrawBezier(vector start, vector controlA, vector controlB, vector finish, float width, int color)`

按起点、两个控制点和终点绘制三次贝塞尔曲线。曲线按显示尺寸分段。

```cpp
canvas.DrawBezier(Vector(10, 110, 0), Vector(80, 0, 0), Vector(190, 150, 0), Vector(280, 25, 0), 3, 0xff75e1c7);
```

### `void DrawPolygon(array<vector> points, float width, int color, bool closed = true)`

依次连接至少两个顶点，默认闭合描边，传 false 绘制开放折线。调用时复制坐标，后续修改原数组不会变更已绘制的内容。

```cpp
canvas.DrawPolygon(points, 2, 0xff57dab8, false);
```

### `void DrawText(string text, float x, float y, float size, int color)`

从左上角绘制单行文字，使用核心的中日韩字体，不继承 CSS 的 `font-family`。size 是逻辑字号。裁剪范围为画布内容区。

```cpp
canvas.DrawText("玩家在线人数", 20, 20, 18, 0xffffffff);
```

### `bool DrawImage(string source, float x, float y, float width, float height, int color = 0xffffffff)`

把图片拉伸到目标矩形，可选 ARGB 乘色。沿用 img 的页面相对路径、游戏图集和远程预加载规则。尺寸不为正或资源路径未获接受时返回 false。true 表示绘制请求已接受，实际贴图仍须存在并可由引擎读取。

```cpp
bool accepted = canvas.DrawImage("images/marker_ca.paa", 16, 12, 32, 32);
```

## 状态与样式

### `bool SetClass(string id, string token, bool enabled)`

添加或移除一个类名，保留其他类。目标缺失、空 token 或含空格时返回 false。整组类名用 SetAttribute 写 class。

```cpp
view.SetClass("job0", "selected", true);
```

### `bool SetVisible(string id, bool visible)`

切换 hidden 属性。隐藏含焦点的子树时先失焦。显示后仍受祖先、details 和样式约束。找不到目标返回 false。

```cpp
view.SetVisible("empty", false);
```

### `bool SetDisabled(string id, bool disabled)`

同步 disabled 属性和节点禁用状态。禁用当前焦点节点时先失焦。目标缺失返回 false。对实际控件逐一设置，容器不提供浏览器 fieldset 语义。

```cpp
view.SetDisabled("send", true);
```

### `bool SetStyle(string id, string declarations)`

以声明列表整体替换行内样式，空串清空，省略选择器与花括号。找不到节点或解析失败返回 false。解析成功不能保证渲染器支持每一项。

```cpp
view.SetStyle("job0", "color: #fff; opacity: .8;");
```

### `bool SetStyleProperty(string id, string name, string value, bool important = false)`

更新一个行内属性。末参决定 !important。传空字符串移除同名行内声明，仍可能有简写或样式表生效。字体示例见 CSS 的“字体注册”一节。保留 -- 自定义属性名大小写。找不到目标、名称无效或多条声明返回 false。

```cpp
view.SetStyleProperty("job0", "border-color", "#80e9c7", true);
```

## 动作、焦点与折叠

### `void RegisterAction(string name, ScriptCaller callback)`

将当前视图内一个区分大小写的动作名映射到 void OnSave(DZWebEvent e)。同名注册覆盖旧处理器，多个名字可以共享一个 ScriptCaller。已注册的动作优先于远程 JSON 同名动作。

```cpp
view.RegisterAction("save", ScriptCaller.Create(OnSave));
```

### `void UnregisterAction(string name)`

删除该视图的指定动作。节点的标记仍保留，后续调用不再分派给原回调。

```cpp
view.UnregisterAction("save");
```

### `bool Click(string id)`

刷新待处理布局后激活可见且已创建 Frame 的节点，沿祖先寻找行为，最多查到最近的固定浮层根节点。无目标、不可见或未处理可返回 false。禁用节点会消费激活并返回 true，结果不能代表业务成功。

```cpp
bool handled = view.Click("send");
```

### `bool Focus(string id)`

尝试将目标滚入视口并设置原生焦点。需要能显示、未禁用、非 readonly 且有实际控件。负 tabindex 仍可直接尝试。结果以原生焦点是否落在该控件为准。

```cpp
bool focused = view.Focus("alias");
```

### `string GetFocusId()`

获取视图跟踪的当前焦点 ID。无焦点或焦点节点没有 ID 时返回空串。

```cpp
string id = view.GetFocusId();
```

### `void Blur()`

清除当前视图跟踪的焦点。若存在未提交的编辑，先产生 change，再产生 blur。

```cpp
view.Blur();
```

### `bool FocusNext(bool reverse = false)`

沿文档顺序循环查找可聚焦控件，true 表示反向。跳过负 tabindex、禁用、只读和不可见目标。没有可用目标时返回 false。

```cpp
bool moved = view.FocusNext(true);
```

### `bool IsOpen(string id)`

仅当目标为带 open 属性的 details 时返回 true。

```cpp
bool expanded = view.IsOpen("help");
```

### `bool SetOpen(string id, bool expanded)`

静默展开或折叠 details。展开会关闭同文档内非空 name 相同的其他项。目标缺失或类型错误返回 false。不会触发 ontoggle。

```cpp
view.SetOpen("help", true);
```

## 输入与表单

### `string GetValue(string id)`

读取节点的当前 Value。输入框和勾选项使用此接口。没有节点返回空串。按钮的 data-value 由事件 Argument 或 GetAttribute 提供。

```cpp
string name = view.GetValue("alias");
```

### `bool SetValue(string id, string value)`

写入 input 的当前字符串值并清除待提交编辑标记。目标不是 input 时返回 false。不改变原 value 属性、勾选状态，不自动执行 maxlength 截断或触发 input、change。

```cpp
view.SetValue("alias", "北岸");
```

### `bool IsChecked(string id)`

读取当前勾选标志。未找到或未勾选返回 false。查询选择器用 :checked，原 checked 标记不随操作写回。

```cpp
bool checked = view.IsChecked("kit");
```

### `bool SetChecked(string id, bool checked)`

静默更新 checkbox 或 radio。选中单选项会取消同一表单归属和同一非空 name 的其他单选项。节点缺失或类型错误返回 false。

```cpp
view.SetChecked("kit", true);
```

### `array<string> GetFormValues(string formId, string name)`

按文档顺序收集指定表单中同名 input 的当前值。跳过禁用项和未勾选项，保留 hidden、readonly 和空值。表单无效或没有符合项返回空数组。

```cpp
array<string> items = view.GetFormValues("pack", "item");
```

### `bool SubmitForm(string id)`

直接分派 form 的 onsubmit，不自动发 HTTP、不做浏览器校验。表单无效、缺少 onsubmit 或回调不可用返回 false。不要在同一提交回调里递归调用。

```cpp
bool dispatched = view.SubmitForm("pack");
```

### `bool ResetForm(string id)`

静默按标记重置普通输入值和勾选项的选中状态，包括禁用输入。勾选项用 SetValue 改过的字符串不会因此还原。目标缺失或不是 form 时返回 false。

```cpp
bool reset = view.ResetForm("pack");
```

## 纵向滚动

### `bool ScrollTo(string id, float position)`

按像素设置纵向偏移，空 ID 指根滚动区。受范围限制和吸附影响。无页面、无视觉对象或该节点不是可滚动容器时返回 false。true 可表示已在该位置。

```cpp
bool accepted = view.ScrollTo("jobs", 120);
```

### `float GetScrollTop(string id = "")`

返回当前纵向偏移像素，省略参数或传空 ID 读取根滚动区。无页面、无目标和位于顶部时均可能返回 0。

```cpp
float y = view.GetScrollTop();
```

### `bool ScrollIntoView(string id, string align = "nearest")`

处理待刷新项，从内到外滚动可滚动祖先。支持 nearest、start、center、end。滚动到固定浮层边界即停止，目标本身是固定浮层时不滚动外层。目标缺失、视口隐藏或路径上存在不可显示节点时返回 false。不会自动展开 details。

```cpp
bool shown = view.ScrollIntoView("job2", "center");
```

## 引擎回调和组件内部入口

以下签名也能在类上看到。前三项处理 REST 完成、角色旋转和滚动条拖动，其余由 DayZ 原生事件系统触发。`DragPlayerPreview` 仅在客户端编译。业务层通过 `LoadURL`、预览属性、滚动 API、动作注册和控件状态方法驱动视图。

```cpp
void FinishRequest(DZWPageRequest request, string error)
void DragPlayerPreview(int mouseX, int mouseY, bool dragging)
void DragScrollbar(int mouseX, int mouseY, bool dragging)
override bool OnMouseEnter(Widget w, int x, int y)
override bool OnMouseLeave(Widget w, Widget enterW, int x, int y)
override bool OnMouseButtonDown(Widget w, int x, int y, int button)
override bool OnMouseButtonUp(Widget w, int x, int y, int button)
override bool OnClick(Widget w, int x, int y, int button)
override bool OnKeyDown(Widget w, int x, int y, int key)
override bool OnMouseWheel(Widget w, int x, int y, int wheel)
override bool OnFocus(Widget w, int x, int y)
override bool OnFocusLost(Widget w, int x, int y)
override bool OnChange(Widget w, int x, int y, bool finished)
```

`GetWebView()` 是演示菜单暴露的访问器。`DZWNode`、`DZWDocument`、`DZWStyle`、`DZWLayout`、`DZWPageRequest` 等属于实现细节。业务层使用 `DZWebView`、`DZWebCanvas`、`DZWebVideo` 和 `DZWebEvent`。

# HTML、数据和页面资源

## 从哪种页面开始

| 入口 | 可用样式 | 图片与路径 | 完成通知 |
| --- | --- | --- | --- |
| `LoadFile("FieldPanel/gui/pages/duty/index.html")` | 同目录或其他本地路径的 `<link rel="stylesheet" href="style.css">`、style 块、行内样式 | HTML 相对页面目录，独立 CSS 中的 url 相对该 CSS 文件 | 同步 bool |
| `LoadHTML(html, css)` | 先解析传入的 CSS，再读取页面 style 块，支持行内样式 | 没有页面目录，建议 `/FieldPanel/gui/pages/duty/images/map_co.paa` 或图集 | 同步 bool |
| `LoadURL(url)` | 内嵌样式、行内样式和同源外部 CSS | 同源图片、图集、交互配置，详见 远程页面 | 受理结果为 bool，加载结果用 ScriptInvoker |
| `SetInnerHTML`、`AppendHTML`、`Repeat` | 复用页面规则，可带行内 style | 沿用页面目录和远程限制 | 同步 bool，绘制延后合并 |

用 UTF-8 保存 HTML、CSS 和含中文的脚本。文件读取会去掉开头的 UTF-8 BOM。可直接写一个或多个顶层元素。`<!doctype html>` 和 `<!-- 注释 -->` 可用。没有自动补齐 html、body、tbody 或可选结束标签的过程。用小写标签与关键字、加引号的属性值和严格的嵌套顺序。除空元素外显式闭合。尤其为 style、title、template 精确写出小写结束标记。

## 标签速查

| 标签 | 真实行为与默认值 |
| --- | --- |
| `html body main section article header footer nav aside div p` | 普通块级容器。不自动增加浏览器 body 边距和段间距。其他普通陌生标签也可能显示为块容器，但没有该标签的浏览器功能 |
| `head title meta` | head 默认隐藏。title 内容和 meta 略过，不会更改窗口标题。meta 无需闭合 |
| `style link template` | 解析资源，不生成可查询的显示节点。link 无需闭合，支持 `rel="stylesheet"`。远程页还可用 `rel="dz-actions"` 和 `rel="preload" as="image"`。template 需唯一 ID，内容在 Repeat 时展开 |
| `h1 h2 h3 h4 h5 h6` | 默认粗体，依次为 2、1.8、1.6、1.4、1.2、1 倍父级字号 |
| `span code small strong b em i mark u ins s del` | 行内文本。small 默认 0.84em。strong/b 加粗，em/i 斜体，mark 黄底黑字，u/ins 下划线，s/del 删除线。code 不会加载等宽字体 |
| `pre blockquote br hr` | pre 保留换行和空格，默认不自动折行。blockquote 左右各留 2em。br 换行，hr 默认高 1px。br 和 hr 无需闭合 |
| `img` | 行内图片，无需闭合。需有效 src 或 data-dayz-src。默认白色乘色，可声明 width、height。alt 可留给浏览器预览，游戏没有自动替代文本渲染 |
| `item-preview` | 本地页面的原生 `ItemPreviewWidget`。行内元素，固有尺寸 48 × 48 px。用 `data-item` 指定物品类名 |
| `player-preview` | 本地页面的原生 `PlayerPreviewWidget`。行内元素，固有尺寸 180 × 320 px。默认跟随本机角色，可选拖动旋转和滚轮缩放 |
| `dayz-map` | 本地和远程页面的原生 `MapWidget`。行内元素，固有尺寸 480 × 320 px，显示当前任务世界 |
| `canvas` | 本地和远程页面的绘图区域。行内元素，默认逻辑尺寸 300 × 150，通过 `GetCanvas` 获取 `DZWebCanvas` |
| `video` | 原生 MP4 播放器。标签内留空，默认尺寸 640 × 360。用 `GetVideo` 获取 `DZWebVideo` |
| `a` | `href="#job0"` 滚到本页目标，`href="#"` 回根页面顶部。其他地址不会自动打开浏览器或请求页面。跨页用命名动作 |
| `ul ol li` | 列表符号、序号。ol 的 start 指定起始整数，li 的 value 改变本项和后续序号。默认 ul 左留 1.5em，ol 左留 2em |
| `table caption thead tbody tfoot tr th td` | 表格及行组。th 默认居中、粗体。单元格支持 colspan，默认垂直居中。无 rowspan。显式写出希望选择器匹配的行组 |
| `button` | 默认 inline-block，文字居中。表单内省略 type 会尝试提交。使用 `type="button"`、`type="submit"`、`type="reset"` 明确行为 |
| `form label input` | 单行原生编辑框、隐藏字段、复选框和单选框。input 无需闭合。label 支持 for 或包含首个 input。缺省普通按钮和输入内边距为上下 7px、左右 12px，勾选控件为 18×18px |
| `details summary` | 收起时显示 summary。将 summary 作为首个直接子元素。open 决定初始展开，非空同名项在展开时互斥，ontoggle 放在 details 上 |
| `script` | 解析直接失败。禁止脚本函数体。其他未实现的表单、媒体和嵌入标签也不能提供浏览器能力 |

命名实体支持 `amp lt gt quot apos nbsp copy reg hellip mdash ndash middot bull times deg laquo raquo larr rarr`，写作 `&amp;` 等。数字实体支持 `&#20013;`、`&#x4e2d;`。未知实体保留原文。文字中的小于号写 `&lt;`。文字与属性均解码实体，动态写入的字符串按自己的 API 语义处理。

## 属性如何选择

| 用途 | 标记 | 运行中更新 |
| --- | --- | --- |
| 节点定位 | `id`、`class` | ID 固定且全页唯一，不能与模板名冲突。`SetClass` 改一个类，`SetAttribute` 改整组类 |
| 尺寸和外观 | `width height style hidden disabled` | width 和 height 作为初始样式。用 `SetStyleProperty`、`SetStyle`、`SetVisible`、`SetDisabled` 操作 |
| 业务标识 | `data-* aria-* title` | 一般可用 `SetAttribute` 更新，可作为选择器或 `attr()` 来源。title 和 aria-* 不会自动创建提示框或读屏行为 |
| 动作 | `data-action data-value onclick oninput onchange onfocus onblur onsubmit ontoggle` | 名字固定。用 `RegisterAction` 更换处理器。`SetAttribute(id, "data-value", value)` 改变 e.Argument |
| 控件 | `type name value checked readonly placeholder maxlength tabindex for open` | 通过 `SetValue`、`SetChecked`、`SetOpen` 更新当前状态。其他结构属性需要重建对应片段 |
| 资源和导航 | `src data-dayz-src href rel as` | 可换 img 的 src 或 data-dayz-src，也可换 video 的 src。链接目标需要替换对应节点或改用命名动作 |
| 物品与角色预览 | `data-item data-player data-yaw data-zoom data-interactive` | 用 `SetItemPreview` 换物品，`SetPlayerPreview` 绑定已有玩家，单个属性用 `SetAttribute` |
| 原生地图 | `data-center data-scale data-interactive data-action` | 用 `SetMapView` 设置视野，`AddMapMarker` 和 `ClearMapMarkers` 管理标记，点击时读取 `e.MapPosition` |
| 画布 | `width height data-action` | 宽高属性为正整数，决定绘图坐标系。CSS 控制显示尺寸。点击时先判断 `e.HasCanvasPosition` 再用 `e.CanvasPosition` |
| 视频 | `src poster width height controls autoplay loop preload` | 用 `src` 指向 MP4，`poster` 指向封面图片。三个布尔属性按是否存在判断。`preload="none"` 可延迟取片 |
| 列表和表格 | `start value colspan` | 仅按对应标签的规则解释，改变结构时重建片段 |

布尔属性由**是否存在**判断，`disabled="false"` 仍会禁用，`checked="0"` 仍会选中。初始关闭请省略该属性。`GetAttribute` 读不到当前输入值、当前勾选状态与计算后的 CSS。用 `GetValue`、`IsChecked`、`IsOpen` 读取交互状态。检查空值属性是否存在时，可以按 `QueryIDs("#send[disabled]")` 获得快照。

## 替换文字、渲染列表与更新一行

```html
<template id="job-row">
  <button type="button" id="job$index" data-action="choose" data-value="$index">
    <strong>{{job.$index.title}}</strong>
    <span>{{job.$index.state}}</span>
  </button>
</template>
<section id="jobs"></section>
<p id="hint"></p>
```

```cpp
m_WebView.RegisterAction("choose", ScriptCaller.Create(OnChoose));
m_WebView.SetData("job.0.title", "补充水源");
m_WebView.SetData("job.0.state", "待办");
m_WebView.SetData("job.1.title", "检查电台");
m_WebView.SetData("job.1.state", "待办");
if (!m_WebView.Repeat("jobs", "job-row", 2))
    Print(m_WebView.GetLastError());
```

在同一个控制器中添加回调。这里只更新一行，无需再次创建列表。

```cpp
void OnChoose(DZWebEvent e)
{
    m_WebView.SetData("job." + e.Argument + ".state", "已完成");
    m_WebView.SetClass(e.Id, "done", true);
    m_WebView.SetText("hint", "已登记");
}
```

1. `Repeat` 仅替换模板源码中的 `$index`。第一次迭代产出 `job0`、`data-value="0"` 和 `{{job.0.state}}`。模板内每个需要重复的 ID 都要加索引。重复显示到两个容器时，两个容器中的 ID 仍须互异。
2. `{{job.0.state}}` 使用完整字符串作为键。去掉键两端空白，不求值，不访问对象成员，不支持条件、循环和过滤器。空键及缺少 `}}` 会报错。没有绑定值时显示空串。
3. 绑定只作用于文本。`src="{{icon}}"` 或 `class="{{state}}"` 不会插值。更新图片用 `SetAttribute`，切换状态用 `SetClass`。普通无绑定叶子用 `SetText`。不要把玩家昵称等文本拼进 HTML。
4. `SetInnerHTML`、`AppendHTML` 需要已存在的容器，排除 input、img、item-preview、player-preview、dayz-map、canvas、video、br、hr。片段不能声明 head、style、link、template 或 script。先解析、检查 ID，再改旧树。替换会丢弃原子树的焦点和输入状态。需要保留时先存入控制器。
5. 同一个实例换页仍保留键值。可用 `SetData(key, "")` 清空显示内容。跨玩家或会话需要隔离数据时销毁旧实例。

## 物品与角色预览

两个标签随核心 `DZWebView.pbo` 提供。使用 `LoadFile` 或 `LoadHTML` 加载可信的本地页面，标签内留空并写出结束标签。列表可以在模板中声明预览，等 `Repeat` 成功后按展开的 ID 绑定数据。`LoadURL` 页面、远程页面中的动态片段及展开后的模板均禁止创建这些节点。

```html
<item-preview id="supply" data-item="FirstAidKit" data-yaw="30"
              style="width:128px;height:128px"></item-preview>
<player-preview id="survivor" data-player="self" data-zoom="1"
                data-interactive="true" style="width:270px;height:480px"></player-preview>
```

| 属性 | 适用标签 | 行为 |
| --- | --- | --- |
| `data-item` | 物品 | 使用 `CfgVehicles`、`CfgWeapons` 或 `CfgMagazines` 中可创建的物品类名。空串清空。这里只按类名生成展示模型，实际物品的耐久、配件和数量需另行展示 |
| `data-yaw` | 两者 | 水平角度，单位为度，默认为 0。只改角度时用 `SetAttribute`，可以保留当前绑定 |
| `data-player` | 角色 | 省略或写 `self` 时等待并跟随本机角色，重生后重新绑定。`none` 保留空位。`bound` 由 `SetPlayerPreview` 设置，手写该值不能选中玩家 |
| `data-zoom` | 角色 | 默认 1，显示时限制为 0.62 至 3 倍。只缩放内容区内的模型，不改变元素的布局尺寸 |
| `data-interactive` | 角色 | 默认关闭。值为 `"true"` 且节点可交互时，按住鼠标左键横向拖动旋转，滚轮缩放。用 `GetAttribute` 读取更新后的 `data-yaw` 和 `data-zoom` |

**切换物品**　页面数据绑定只更新文字。清单选中项改变时，把可信的物品类名传给预览控件。重复设置同一类名只调整朝向，空串清除模型。

```cpp
// 选中绷带时传 "BandageDressing"，取消选择时传 ""
void SelectSupply(string kind)
{
    m_WebView.SetItemPreview("supply", kind, 45);
}
```

**显示指定角色**　只需要自己时保留 `self`。要固定显示客户端已有的某个角色时，由控制器传入 `DayZPlayer`。即使传入的是当前玩家，绑定也只跟随该对象。对象消失后预览留空。

```cpp
// 放在持有 m_WebView 的客户端控制器中
void ShowSurvivor(DayZPlayer target)
{
    m_WebView.SetPlayerPreview("survivor", target, 30, 1.2);
}

void FollowLocalSurvivor()
{
    m_WebView.SetAttribute("survivor", "data-player", "self");
}
```

传 `SetPlayerPreview("survivor", null)` 可清空。可见预览约每 0.2 秒同步手持物和直接装备，必要时用 `RefreshPlayerPreview("survivor")` 立即刷新。访问原生控件用 `GetPlayerPreviewWidget("survivor")`，先检查返回值。隐藏、换页或列表回收后重新获取。请让视图管理控件和展示模型，关闭预览不会删除玩家。

## 原生地图

`<dayz-map>` 在游戏内显示当前世界。`LoadFile`、`LoadHTML` 和 `LoadURL` 都可以使用。标签内留空。下面的例子让玩家点击地图选择一个集合点，下一次点击会替换旧标记。

```html
<dayz-map id="routeMap" data-scale="0.33" data-action="pickRally"
          style="display:block;width:100%;height:360px"></dayz-map>
```

```cpp
// 在持有 m_WebView 的控制器中注册一次
m_WebView.RegisterAction("pickRally", ScriptCaller.Create(OnPickRally));
```

```cpp
void OnPickRally(DZWebEvent e)
{
    if (!e.HasMapPosition)
        return;

    m_WebView.ClearMapMarkers(e.Id);
    m_WebView.AddMapMarker(e.Id, e.MapPosition, "集合点", ARGB(255, 224, 64, 38));
}
```

| 属性 | 默认值与用途 |
| --- | --- |
| `data-center` | 省略时读取当前世界的 `CfgWorlds … centerPosition`。填写用空格分隔的 `X Z` 或 `X Y Z`，如 `data-center="7500 7600"`。两项时 Y 取 0 |
| `data-scale` | 原生地图比例，默认 `0.33`，大于 0 且不超过 1。较小的值显示更近的范围，实际范围由引擎决定 |
| `data-interactive` | 默认 `true`。地图接收原生拖动与滚轮。写 `false` 可作为静态地图，滚轮留给外层滚动区。`disabled` 和 `pointer-events:none` 也会关闭鼠标交互 |
| `data-action` | 可选。按下和松开都在同一张地图上且位移不超过 4 个屏幕像素时发送 `click`。先检查 `e.HasMapPosition`，再读取 `e.MapPosition` 的 X、Z。需要地形高度时由宿主查询 |

加载完成后可以调整地图或添加多个标记。远程页请在 `GetOnURLLoaded()` 成功回调中初始化，重新加载页面后再添加业务标记。地图不会自动标出玩家、读取背包中的纸质地图或改写存档。

```cpp
m_WebView.SetMapView("routeMap", Vector(7500, 0, 7600), 0.20);
m_WebView.AddMapMarker("routeMap", Vector(7500, 0, 7600), "营地");
m_WebView.SetAttribute("routeMap", "data-scale", "0.12");
```

`GetAttribute` 读取声明值。读取玩家拖动或滚轮缩放后的实际视野，以及转换屏幕坐标，请在客户端获取原生控件。坐标传入屏幕像素，无需减去面板偏移。列表行被回收、节点被替换或重新加载后按 ID 重新获取。

```cpp
#ifndef SERVER
MapWidget terrain = m_WebView.GetMapWidget("routeMap");
if (terrain)
{
    vector center = terrain.GetMapPos();
    float scale = terrain.GetScale();
    vector pixel = terrain.MapToScreen(center);
    vector worldPos = terrain.ScreenToMap(pixel);
}
#endif
```

## 视频播放

把短片放在页面目录的 `videos/`，封面放在 `images/`。本地下发时让业务 PBO 包含 MP4 和 PAA。只需显示内置播放栏时可以省去控制脚本。

```html
<section id="screen">
  <video id="briefing" src="videos/intro.mp4" poster="images/cover_ca.paa"
         width="1280" height="720" controls preload="none"></video>
</section>
```

```css
#briefing { display: block; width: 100%; height: auto; object-fit: contain; }
```

`controls` 显示播放或暂停、进度、时间和全屏控件。省略时可以用面板自己的按钮。加 `autoplay` 可在可见时自动播放，加 `loop` 启用整片循环。默认可见后准备片源，`preload="none"` 等到 `Play()`、`Seek()` 或自动播放时才取片。海报仍按图片规则加载。不要写 `autoplay="false"` 来关闭自动播放，应直接省略这个属性。

远程长视频可边下边播，仍写单个 `src`。服务端按需切片时只需先取当前段。播放条的浅色部分表示连续缓冲，拖动时显示目标时间，松开后直接下载对应片段。用 `player.IsStreaming()` 查询当前模式，用 `player.GetBufferedUntil()` 读取已缓冲到的时间。服务部署及兼容模式见远程视频。

在 `LoadFile`、`LoadHTML` 成功后或 `GetOnURLLoaded` 的成功回调中绑定播放器。下面的 `m_WebView` 是菜单保存的视图。

```cpp
void BindBriefing()
{
    DZWebVideo player = m_WebView.GetVideo("briefing");
    if (player)
        player.GetOnEvent().Insert(OnVideo);
}

void OnVideo(DZWebVideo player, string name)
{
    if (name == "loaded")
        Print("Duration in ms " + player.GetDuration().ToString());
    if (name == "error")
        Print(player.GetLastError());
}

void OnJump(DZWebEvent e)
{
    DZWebVideo player = m_WebView.GetVideo("briefing");
    if (player && player.Seek(4000))
        player.Play();
}
```

把 `OnJump` 注册到自己的命名动作即可跳到第 4 秒播放。`GetOnURLLoaded` 只表示页面就绪，视频另有 `loaded` 和 `error` 事件。用 `GetVideo` 查询当前节点，换页或替换节点后重新绑定。

换片可以用 `m_WebView.SetAttribute("briefing", "src", "videos/next.mp4")`。成功后沿用同一个播放器和事件订阅。若未设置自动播放，调用 `Play()` 启动。远程片源应在原 HTML 声明，清单中还需要对应的版本。

- `LoadFile` 按页面目录解析相对路径，`LoadHTML` 用完整模组路径或 `$profile:`。PBO 内的视频先复制到用户档案的临时文件，释放后清理。已有的 `$profile:` 文件由宿主管理。`LoadURL` 页面从支持视频分块协议的同源服务取片，详见远程视频。
- 视频元素内容留空。只支持单个 `src`。不解析 `<source>`、`<track>`、网页播放器或 JavaScript。建议使用 H.264、yuv420p 的 MP4。DayZ 脚本接口没有单路音量和静音控制，静音展示请提供无音轨的文件。
- 设置源视频的真实整数宽高供布局计算。省略一项时按 16∶9 补齐另一项。显示尺寸和单位写在 CSS 中。全屏指游戏视口，退出后回到页面原位置。

## 画布与点击坐标

在 HTML 里放一个空的 `<canvas>`。绘图由宿主的 Enforce Script 完成。下面的例子画一张在线人数趋势图，点击任意一列可查看该时段的人数。

```html
<canvas id="chart" width="600" height="240" data-action="inspectChart"></canvas>
```

```css
#chart {
    display: block;
    width: 100%;
    height: auto;
    background-color: #10222b;
}
```

控制器在初始化时注册一次动作。`LoadFile` 或 `LoadHTML` 成功后调用 `DrawChart(5)`。`LoadURL` 页面在 `GetOnURLLoaded()` 成功回调中调用。

```cpp
m_WebView.RegisterAction("inspectChart", ScriptCaller.Create(OnInspectChart));
```

```cpp
void DrawChart(int selected)
{
    DZWebCanvas chart = m_WebView.GetCanvas("chart");
    if (!chart)
        return;

    chart.Clear();
    int players[6] = { 12, 24, 19, 35, 29, 42 };
    chart.DrawText("在线人数", 24, 14, 20, 0xffe6f3f5);
    chart.DrawText(players[selected].ToString() + " / 60", 468, 14, 20, 0xff53dfbf);
    chart.FillRect(selected * 100, 50, 100, 154, 0x184de6c7);
    for (int row = 0; row <= 3; row++)
    {
        float y = 54 + row * 50;
        chart.DrawLine(24, y, 576, y, 1, 0xff27444f);
    }

    array<vector> points = new array<vector>;
    for (int i = 0; i < 6; i++)
        points.Insert(Vector(50 + i * 100, 204 - players[i] * 2.5, 0));

    chart.DrawPolygon(points, 3, 0xff53dfbf, false);
    vector point = points[selected];
    chart.FillCircle(point[0], point[1], 6, 0xffffffff);
    for (int hour = 0; hour < 6; hour++)
    {
        int clockHour = hour + 12;
        chart.DrawText(clockHour.ToString() + "时", 36 + hour * 100, 212, 14, 0xff9bb5c1);
    }
}

void OnInspectChart(DZWebEvent e)
{
    if (e.HasCanvasPosition)
    {
        int index = Math.Floor(e.CanvasPosition[0] / 100);
        DrawChart(index);
    }
}
```

### 尺寸、图片和生命周期

- `width="600" height="240"` 定义逻辑尺寸。只写 CSS 时逻辑尺寸仍为 300 × 150。原点在画布内容区左上角，X 向右、Y 向下。要保持圆形，使用等比的 CSS 内容区，例如 `width:100%;height:auto`。
- 绘图在 `Clear()` 前持续叠加。隐藏、重排、改变透明度、窗口化列表回收和重建都保留同一节点的绘制记录。换页、替换节点或重新展开模板后再次调用 `GetCanvas` 并绘制。
- 本地图片与 `img` 共用路径规则。远程页可用 `<link rel="preload" as="image" href="images/marker.png">` 声明图片，成功加载页面后调用 `chart.DrawImage("images/marker.png", 24, 24, 32, 32)`。这里使用页面中的图片路径，后端仍按远程图片协议提供纹理。
- 画布放在地图或其他交互控件上方作纯装饰时，加 `pointer-events:none` 并省略动作。需要选点时用 `data-action`。屏幕坐标和绘图坐标可通过 `ScreenToCanvas` 和 `CanvasToScreen` 换算。避免给需要精确选点的画布及祖先设置 CSS 旋转。

## 本地图像与路径

```html
<img id="map" src="images/map.png" data-dayz-src="images/map_co.paa"
     width="320" height="160" alt="北岸地图">
```

```css
#map { object-fit: cover; object-position: center; border-radius: 12px; }
```

```cpp
m_WebView.SetAttribute("map", "data-dayz-src", "/FieldPanel/gui/pages/duty/images/east_co.paa");
```

- 游戏优先使用存在的 `data-dayz-src`，即使同时提供 src。写入 src 会移除这个覆盖。浏览器可用 PNG，游戏包带 PAA，图集使用 `set:图集名 image:图名` 并替换成已经存在的 DayZ 资源。
- 支持相对目录 `./`、`../`。前导 `/` 在本地从虚拟根起算，在远程页从站点根起算。已用 `LoadFile("FieldPanel/gui/pages/duty/index.html")` 加载时，`src="images/map_co.paa"` 指向 `FieldPanel/gui/pages/duty/images/map_co.paa`。不要在同一相对路径里再加一次 PBO 前缀。
- 路径通过解析不保证贴图存在。图片变暗时检查 img 的 color，裁切时检查 object-fit、宽高和父级 overflow。远程图需要后端提供同源的 `.dzw.json` 纹理响应。组件不直接解码浏览器图片、data URI 或 SVG。

# 事件、表单与异步页面

## 动作注册

```html
<button id="east" type="button" data-action="choose" data-value="east">东岸</button>
<button id="west" type="button" onclick="choose('west')">西岸</button>
<p>{{selection}}</p>
```

```cpp
// 初始化时注册一次
m_WebView.RegisterAction("choose", ScriptCaller.Create(OnChoose));
```

```cpp
// 与 m_WebView 在同一个控制器中
void OnChoose(DZWebEvent e)
{
    m_WebView.SetData("selection", e.Argument);
}
```

回调必须是可调用的 Enforce Script 方法，签名为 `void 方法名(DZWebEvent e)`。先查当前视图的注册表。没有同名宿主动作时，再查本页的远程配置。非空 `data-action` 优先于 onclick。onclick 可以写 `choose`、`choose()` 或 `choose('east')`。最多一个带引号的字符串，参数会覆盖 data-value。不要使用分号、变量、函数体、多个参数、`this` 或 `event`。其余事件属性直接写动作键，如 `onchange="edit"`，括号会被视为名字的一部分。

| DZWebEvent 字段 | 类型 | 取值规则 |
| --- | --- | --- |
| `Type` | string | `click input change focus blur submit toggle` 之一，无 on 前缀 |
| `Action` | string | 实际查表的动作键。多个动作可以共用一个处理器 |
| `Id` | string | 分派动作的元素 ID，可能为空。提交时为 form，折叠切换时为 details。单击按钮内的文字时通常是按钮 |
| `Value` | string | 控件当前 value。勾选项未写 value 时为 `"on"`。按钮的文本和 data-value 另取 |
| `Argument` | string | data-value 或 onclick 的单个字符串实参。常用于行号、资源键。需要整数时再调用 `e.Argument.ToInt()` |
| `Checked` | bool | 勾选控件的当前状态，details 为是否展开。其他节点通常为 false |
| `HasMapPosition` | bool | 仅鼠标在 `dayz-map` 上完成选点时为 true。脚本调用 `Click(id)` 不带选点坐标 |
| `MapPosition` | vector | `HasMapPosition` 为 true 时读取。由原生 `ScreenToMap` 转换，水平坐标为 `[0]` 和 `[2]`，`Argument` 仍是原有动作参数 |
| `HasCanvasPosition` | bool | 点击 `canvas` 的绘图内容区时为 true，程序调用 `Click(id)` 或键盘激活时为 false |
| `CanvasPosition` | vector | 检查 `HasCanvasPosition` 后读取。`[0]` 为画布 X，`[1]` 为画布 Y，`[2]` 为 0。可以直接传给绘图方法，无需扣除页面偏移、内边距或缩放 |

## 哪个动作会先发生

| 场景 | 组件行为 |
| --- | --- |
| 普通点击 | 从目标上溯到第一个可处理节点，处理后停止。禁用节点消费激活。显式 click 动作优先于 summary、默认提交、重置和页内跳转。没有 DOM 捕获、通用冒泡监听或 preventDefault |
| 固定浮层 | 点击从目标上溯到最近的 `position: fixed` 根节点为止。浮层内的滚动区到达边界后，滚轮不会继续滚动浮层外的祖先。`ScrollIntoView` 也遵守该边界 |
| `label` | 有 for 时找对应 input，否则找标签内首个 input。文本输入尝试聚焦，勾选项转交给对应控件。事件绑定在实际控件上 |
| `checkbox` 与 `radio` | 更新勾选状态，依次发送已声明的 input、change、click。已选中的 radio 再次点击只执行显式 click。自动取消的同组项不单独发送 change |
| 文本输入 | 用户改变内容触发 input。编辑完成、Enter 或失焦会提交尚未提交的 change。失焦后发送 blur，之后新控件发送 focus。同一次已提交的修改不会重复发送 change |
| `details` | 点击直接子节点 summary 改变 open，再向 details 发送 toggle。非空同名的其他 details 被关闭，不额外派发 toggle |
| `player-preview` | `data-interactive="true"` 且角色已显示、节点未禁用时，左键横拖更新 `data-yaw`，滚轮每单位改变 `data-zoom` 0.1。缩放到限值后继续向外滚动，可交由滚动容器处理。旋转和缩放不发送 input 或 change |
| `dayz-map` | 默认由原生地图处理平移和滚轮缩放。用 `data-action` 或 `onclick` 注册选点动作。在同一张地图上左键按下和松开，起止位移不超过 4 个屏幕像素时发送一次 click。设 `data-interactive="false"` 后不接收鼠标选点 |
| `canvas` | 整张画布共用一个 `data-action` 或 `onclick`。边框和内边距不触发绘图选点。命中某条线或某个点的判定由控制器根据 `e.CanvasPosition` 处理。坐标换算支持平移和缩放，未处理 CSS 旋转 |
| `video` | `controls` 的播放、拖动和全屏由组件处理。自定义按钮用 `RegisterAction` 绑定。播放状态通过 `view.GetVideo("briefing").GetOnEvent()` 单独订阅，签名为 `void OnVideo(DZWebVideo player, string name)` |
| `form` | 普通提交按钮或单行输入按 Enter 触发 onsubmit。输入框 Enter 会先提交待处理的 change。type=reset 按钮恢复表单，不发送 reset 事件 |
| 程序更新 | `SetValue`、`SetChecked`、`SetOpen`、`ResetForm` 不主动发送对应编辑或切换事件。`Focus`、`Blur` 和隐藏当前正在编辑的节点可能触发焦点相关事件。`Click` 用于主动激活 |

同名 radio 以所属 form 和非空 name 分组，表单外的同名单选项也共享同一个空归属。初始标记只给组内一项写 checked。details 同名分组覆盖整个页面。表单内普通动作按钮显式写 `type="button"`，提交按钮用 `<button type="submit">`，并把 onsubmit 放到 form。不要在提交按钮上再注册同一个 click 动作。

需要保存当前视角时，在确认按钮的动作中读取 `m_WebView.GetAttribute("survivor", "data-yaw")` 和 `m_WebView.GetAttribute("survivor", "data-zoom")`。没有写过属性时会得到空串，角度和倍率的显示默认值分别为 0 和 1。清单中的非交互预览建议省略 `data-interactive`，保留外层滚动。

## 浮层的输入与焦点

纯提示设置 `pointer-events: none`，避免浮层出现在鼠标下方后抢走悬停。可交互菜单应保留指针命中。要让点击空白处关闭对话框，把遮罩和对话框设为两个固定浮层，只给遮罩绑定关闭动作。`BringLayerToFront` 只改变绘制先后。需要限制 Tab、处理 Esc、恢复原输入焦点或屏蔽游戏操作时由宿主管理。

## 可复制的表单片段

```html
<form id="pack" onsubmit="confirm">
  <input type="hidden" name="route" value="east">
  <label for="alias">呼号</label>
  <input id="alias" name="alias" placeholder="输入呼号" maxlength="16">
  <div>
    <input id="water" type="checkbox" name="item" value="water" checked>
    <label for="water">水壶</label>
    <input id="bandage" type="checkbox" name="item" value="bandage">
    <label for="bandage">绷带</label>
  </div>
  <button type="reset">恢复初始值</button>
  <button type="submit">确定</button>
  <p>{{answer}}</p>
</form>
```

注册 `m_WebView.RegisterAction("confirm", ScriptCaller.Create(OnConfirm));` 后，在控制器中实现以下方法。

```cpp
void OnConfirm(DZWebEvent e)
{
    string callSign = m_WebView.GetValue("alias").Trim();
    if (callSign == "")
    {
        m_WebView.SetData("answer", "先填写呼号");
        m_WebView.Focus("alias");
        return;
    }

    array<string> selected = m_WebView.GetFormValues(e.Id, "item");
    m_WebView.SetData("answer", callSign + " 已选 " + selected.Count().ToString() + " 项");
}
```

- 仅收集该 form 内的 input。相同 name 返回多值，禁用和未勾选项跳过，隐藏和只读项仍可返回。checked 对应初始标记，`:checked` 对应当前状态。提交时读取实际值，不能根据按钮文字推断值。
- 文本框基于原生单行 EditBox，支持 placeholder、非负 maxlength 和 readonly。maxlength 在用户编辑时按 UTF-8 字符截断。`SetValue` 可写入更长的值。密码掩码、日期、文件、数字控件、select、textarea、required、pattern 和 HTML5 校验没有相应的浏览器实现。
- Tab 与 Shift+Tab 按文档顺序循环。非负 tabindex 不改变排序。负值退出顺序导航，直接 `Focus` 仍可尝试。只读、禁用和不可见目标无法获得正常编辑焦点。Enter 激活按钮或提交输入，Space 在勾选控件和 summary 上有专门处理。宿主仍管理退出按键、输入锁、光标和 HUD。
- `SubmitForm` 只分派动作。保存、网络同步、权限检查和业务校验由 Mod 实现。`ResetForm` 不清空数据绑定。需要同时重置提示文字时，在明确的重置动作里调用两个 API，见 FieldPanel 示例。

## 异步加载和切页

```cpp
// 以下方法放入持有 ref DZWebView m_WebView 的控制器。
// 在创建视图后调用一次 BindRemote，后续用 OpenRemote 选择受控地址。
void BindRemote()
{
    m_WebView.GetOnURLLoaded().Insert(OnPageLoaded);
}

void OpenRemote(string url)
{
    if (!m_WebView.LoadURL(url))
        Print("[Panel] " + m_WebView.GetLastError());
}

void OnPageLoaded(bool success, string reason)
{
    if (!success)
    {
        Print("[Panel] " + reason);
        return;
    }
    m_WebView.SetData("network.state", "页面已就绪");
}

void UnbindRemote()
{
    m_WebView.CancelLoad();
    m_WebView.GetOnURLLoaded().Remove(OnPageLoaded);
}
```

`LoadURL` 通过 DayZ REST 发起 GET。若调用立即返回 false，请直接读取错误。打开受清单管理的页面时，优先读取服务端版本。失败时若能恢复该地址的完整本地缓存，会回调 `success=true`。同一页面原地刷新失败，或打开时无可用版本，会回调 `success=false`，保留原界面。业务数据仍由宿主单独同步。主动取消、发起新加载或销毁会解绑原请求，不再给该视图回调。不要在每次点击时重复 Insert。手动退订要在销毁视图前完成，直接销毁也会清空订阅。

只从业务代码选择可信地址，远程页面能调用该实例注册过的动作，换页后这些动作仍然存在。将非可信内容视为数据传给本地模板的 `SetData`。对业务有影响的动作在服务端校验。远程 HTML 可带同源样式表、图片和 JSON 交互配置。同名宿主动作优先。配置中的 `emit` 只能调用已注册的动作。页面不执行下载的代码。此接口没有浏览器历史、重定向管理界面或页面导航栈。

在点击回调中切换整页时，可复用演示菜单的 GUI 队列方式。控制器负责相应资源路径，下面的两个方法都属于宿主。

```cpp
void OnBack(DZWebEvent e)
{
    g_Game.GetCallQueue(CALL_CATEGORY_GUI).Call(OpenMain);
}

void OpenMain()
{
    if (!m_WebView.LoadFile("FieldPanel/gui/pages/duty/index.html"))
    {
        Print(m_WebView.GetLastError());
        return;
    }
    if (!m_WebView.Repeat("shifts", "shift-row", 3))
        Print(m_WebView.GetLastError());
}
```

在旧页面释放前保存需要保留的输入值和滚动偏移，加载成功后重建模板、恢复状态，再滚动。若宿主可能在排队后立刻关闭，关闭时移除自己排队的 `OpenMain`。组件仅管理自己注册的 GUI 工作。

# CSS 兼容性与布局

本章按当前渲染器实际读取的声明列出能力。可以画出来的属性、只能解析的字符串、浏览器提供的功能要分开判断。未知属性可能静默无效。无效选择器、不支持的规则或声明语法错误可能让整个页面加载失败。写小写属性和值，简写各项以空格分隔。

## 选择器、层叠与媒体条件

| 类别 | 可用写法和边界 |
| --- | --- |
| 基础 | `*`、标签、`.item`、`#job0`，例如 `button.item#job0`。多个选择器用逗号分隔 |
| 组合 | 空格表示后代，`>` 直接子代，`+` 紧邻的下一个元素，`~` 后续兄弟。文本节点不占元素序号 |
| 属性 | `[hidden]` 检查存在。`[type="text"]` 精确匹配，`[class~="busy"]` 词匹配，`[data-id^="a"]` 前缀，`[data-id$="7"]` 后缀，`[title*="岸"]` 子串。另有竖线加等号的语言前缀匹配，见下方示例。属性值按原字符串匹配 |
| 交互 | `:hover`、`:active`、`:focus`、`:focus-within`、`:placeholder-shown`、`:disabled`、`:enabled`、`:checked`。enabled 针对未禁用的输入或可激活节点。placeholder-shown 检查有 placeholder 且值为空的 input |
| 位置 | `:root` 匹配文档下的顶层元素，`:empty` 检查没有子节点且自身文本为空。`:first-child`、`:last-child`、`:only-child`、`:nth-child()`、`:nth-last-child()` 及 `:first-of-type`、`:last-of-type`、`:only-of-type`、`:nth-of-type()`、`:nth-last-of-type()`。从 1 计数，支持整数、odd、even 和 `2n+1` 等表达式 |
| 条件 | `:is(.a, .b)`、`:not([disabled], .busy)`、`:where(button, input)` 接收复合选择器列表。参数中避免放后代或兄弟关系。:where 参数权重为零，:is 和 :not 取参数中最高权重 |
| 生成内容 | 样式表末尾可用 `::before`、`::after`，也识别单冒号形式。`content` 支持引号字符串、空字符串、`attr(data-count)` 及其拼接。none 和 normal 关闭生成。不能用 QueryIDs 取得生成盒 |

```css
:root { --accent: #80e9c7; }
[lang|="zh"] .title { color: var(--accent, var(--fallback, white)); }
#jobs > button:nth-child(odd):not(:disabled) { background: #183036; }
#jobs > button::after { content: "  ·  " attr(data-count) " 件"; }
input:checked + label { color: var(--accent); }
```

- 相同优先级后写覆盖先写。先应用匹配规则，再应用行内样式，`!important` 可覆盖普通声明。自定义属性 `--name` 区分大小写并沿祖先查找，`var()` 支持嵌套回退，无法解析的值会跳过。使用 `SetStyleProperty("page", "--accent", "#f0cf8a")` 可更新一个子树的主题。
- 默认继承多项文字样式、列表标记、visibility 和 pointer-events。部分字体声明支持显式 inherit。避免将 initial、unset、revert 或 inherit 当作所有属性通用的重置方式，需撤销行内覆盖时用 `SetStyleProperty(id, name, "")`。
- 伪元素可以参与普通流、Flex、Grid、绝对定位或固定定位。生成文字不会解析成 HTML，不计入 GetText 和结构序号。img、item-preview、player-preview、dayz-map、canvas、video、input、br、hr 及 display 为 table、table-row、table-row-group 的节点不生成。需装饰时放到外层容器。
- 识别 `/* 注释 */`、`@media`、`@font-face`、`@keyframes`、`@-webkit-keyframes`，跳过 `@charset`。不使用 `@import`、`@supports`、`@layer`、通用 CSS 嵌套、`:has()`、`:focus-visible`、`::placeholder` 或 `::marker`。

```css
.panel { width: min(92vw, 880px); margin: 0 auto; padding: clamp(12px, 2vw, 28px); }
@media screen and (max-width: 640px), (max-height: 400px) {
  .panel { width: 100%; padding: 10px; }
}
@media (orientation: landscape) and (min-width: 900px) {
  .panel { display: grid; grid-template-columns: 1fr 2fr; gap: 16px; }
}
```

媒体查询测量 **WebView 宿主视口**。支持 screen、all、only、and、逗号分组和嵌套 @media，条件包括 width、height、min-width、max-width、min-height、max-height、orientation。媒体长度用 px、em、rem 或 0，其中 em 和 rem 固定为 16px。宽大于高为 landscape，其余为 portrait。不会读取浏览器设备特性、系统主题或 prefers-reduced-motion，需自行切换类名。

## 数值、单位和颜色

| 内容 | 写法 |
| --- | --- |
| 长度 | `px % em rem vw vh vmin vmax`，许多长度也可写无单位像素。em 跟随字号，rem 以顶层 html 的字号计算，初始为 16px。视口单位以宿主大小计算 |
| 计算 | `calc((100% - 24px) / 2)`、`min(80vw, 600px)`、`max(14px, 1.2vw)`、`clamp(14px, 2vw, 22px)`。四则运算符两边均留空格，乘除用无单位系数。百分比高度需要可确定的参照高度 |
| 颜色 | `#RGB`、`#RGBA`、`#RRGGBB`、`#RRGGBBAA`，透明度写在最后。`rgb(32, 64, 96)`、`rgba(32, 64, 96, .8)`、`rgb(20% 40% 60% / 70%)`、`hsl(160deg 60% 50%)`、`hsla(.5turn, 60%, 50%, .8)` |
| 颜色关键字 | `transparent currentcolor black white red green blue gray grey yellow silver orange lime navy maroon purple olive aqua cyan teal fuchsia magenta`。currentcolor 取该位置传入的回退颜色，复杂主题建议用显式颜色或变量 |
| 其他单位 | 时长使用 s 或 ms，角度常用 deg、rad 和 turn，网格剩余空间用 fr。避免 pt、ch、ex、dvh、完整浏览器颜色库或其他未列出的单位 |

## 盒模型、定位和滚动

| 属性 | 实现范围 |
| --- | --- |
| `display` | block、inline、inline-block、none、flex、inline-flex、grid、inline-grid、list-item、table、table-row-group、table-row、table-cell。简单行内文本可连续排版，复杂行内控件作为整体。列表和表格优先使用对应 HTML 标签 |
| `box-sizing` | 默认 border-box，也可用 content-box。内容区还要扣除内边距与边框，过小的声明尺寸可能被撑大 |
| `width height min-width min-height max-width max-height aspect-ratio` | 可用长度、百分比、auto 及数值函数。aspect-ratio 写 `16 / 9` 或单个正数，保留一轴自动尺寸。百分比高度不要依赖高度尚未确定的祖先 |
| `margin padding` | 1 至 4 值和四向长属性，后缀为 top、right、bottom、left。百分比参照父宽。块级水平居中用明确宽度配 `margin: 0 auto`。无外边距折叠，内边距非负 |
| `position left top right bottom inset` | 常规流为默认。relative 只应用 left/top 偏移。sticky 用 top 吸附。absolute 相对直接父级内容区，fixed 相对当前 WebView 视口。后两者均支持四向偏移，左右或上下同时给出可拉伸自动尺寸。inset 按上右下左展开 |
| `z-index visibility pointer-events` | 普通节点在同父控件间按整数排序，固定浮层在当前视图内跨容器排序。`visibility: hidden` 保留布局，visible 恢复。装饰和提示可用 `pointer-events: none`，auto 恢复 |
| `overflow overflow-y` | overflow 映射为单值 overflow-y。visible、hidden、clip、auto、scroll。后两种启用纵向滚动，先限制 height 或 max-height。根文档默认允许纵向滚动。无横向滚动 |
| `scroll-snap-type scroll-snap-align` | 容器支持 `y mandatory` 或 `block mandatory`。直接子项可取 start、center、end。配合 `scroll-padding-top` 和 `scroll-margin-top` 留出顶部空间 |
| `content-visibility` | 在滚动容器的**直接子项**上用 auto。当前保留可视区上下各约四分之一视口的缓冲以及持有焦点的子树。离屏节点可能释放 Widget，文档节点、输入状态和布局计算仍保留 |

```css
#jobs { max-height: 55vh; overflow-y: auto; scroll-padding-top: 36px; }
#jobs > header { position: sticky; top: 0; z-index: 2; background: #152227; }
#jobs > article { content-visibility: auto; scroll-margin-top: 4px; }
```

```cpp
m_WebView.ScrollIntoView("job18", "start");
float offset = m_WebView.GetScrollTop("jobs");
m_WebView.ScrollTo("jobs", 0);
```

## 固定浮层

让角标随卡片滚动时用 `position: absolute`。要让菜单脱离列表裁剪、提示覆盖地图，或让两个不同容器里的窗口互相置顶，用 `position: fixed`。定位范围是当前 WebView，外部宿主、其他视图和游戏菜单的顺序由宿主控制。

固定元素以视口宽高计算定位偏移和尺寸百分比，不占父级布局空间，不增加滚动范围或吸附点。祖先的滚动、裁剪与缩放不会移动或缩放浮层。DOM 归属、样式继承、祖先显隐和透明度仍生效。放在 `content-visibility: auto` 列表行内的浮层会随行回收，需要常驻的菜单可放到列表外并用按钮 ID 定位。

### 预设层级

使用 `z-index: var(--dzw-layer-dialog)` 或整数。非负固定浮层在普通页面上方，负值在内容后方。数值越大越靠前，同值默认后挂载者在前。仅需要在同级中切换前后时调用 `BringLayerToFront`。

| CSS 变量 | 默认值 | 典型用途 |
| --- | ---: | --- |
| `--dzw-layer-background` | 0 | 固定层背景 |
| `--dzw-layer-content` | 100 | 内容与预览 |
| `--dzw-layer-navigation` | 1000 | 导航 |
| `--dzw-layer-popup` | 5000 | 普通弹窗 |
| `--dzw-layer-backdrop` | 6000 | 对话框遮罩 |
| `--dzw-layer-dialog` | 7000 | 对话框 |
| `--dzw-layer-dropdown` | 8000 | 下拉菜单 |
| `--dzw-layer-context-menu` | 9000 | 右键菜单 |
| `--dzw-layer-tooltip` | 10000 | 悬停提示 |

省略固定层的 `z-index` 或写 `auto` 时取 5000。内置变量在 `var()` 查找不到页面声明时生效。例如在 `:root` 覆盖 `--dzw-layer-popup`，只影响显式引用该变量的声明。组件未实现浏览器完整的层叠上下文。不要直接修改原生 Widget 的 `SetSort` 或把 `GetSort()` 当成 CSS 数值。

### 在有裁剪的工具栏里打开菜单

```html
<div id="toolbar">
  <button type="button" id="more" data-action="openMenu">更多</button>
  <div id="menu" hidden>
    <button type="button" id="close-menu" data-action="closeMenu">关闭</button>
  </div>
</div>
<div id="tip" hidden>查看物品详情</div>
```

```css
#toolbar { height: 48px; overflow: hidden; }
#menu, #tip {
  position: fixed;
  padding: 10px;
  background: #202938;
  color: #fff;
  border-radius: 6px;
}
#menu { width: 220px; z-index: var(--dzw-layer-dropdown); }
#tip { width: 180px; z-index: var(--dzw-layer-tooltip); pointer-events: none; }
```

在持有 `ref DZWebView m_View` 的控制器内，创建视图后调用一次 `RegisterMenuActions()`。按钮激活时显示并定位菜单。下方空间不足且上方更宽裕时，菜单会向上展开。

```cpp
void RegisterMenuActions()
{
    m_View.RegisterAction("openMenu", ScriptCaller.Create(OpenMenu));
    m_View.RegisterAction("closeMenu", ScriptCaller.Create(CloseMenu));
}

void OpenMenu(DZWebEvent e)
{
    m_View.SetVisible("menu", true);
    if (!m_View.PlaceLayerAt("menu", "more", 6))
        m_View.SetVisible("menu", false);
}

void CloseMenu(DZWebEvent e)
{
    m_View.SetVisible("menu", false);
}
```

`PlaceLayerAt` 只定位一次，滚动或移动锚点后按需重调。跟随鼠标的 `tip` 使用“浮层接口”中的 `MoveTip` 示例。模态对话框可分别给遮罩和窗口设置 `position: fixed`，遮罩用 `inset: 0` 与 `var(--dzw-layer-backdrop)`，窗口用 `var(--dzw-layer-dialog)`。宿主处理焦点限制、Esc 和游戏输入。

## Flex、Grid、列表和表格

| 属性 | 用法与差异 |
| --- | --- |
| `flex-direction flex-wrap flex-flow` | row、row-reverse、column、column-reverse。nowrap、wrap、wrap-reverse。可组合成 `flex-flow: row wrap` |
| `flex flex-grow flex-shrink flex-basis` | 默认 grow 0、shrink 1、basis 自动。可写 `flex: 1`、`flex: 0 0 180px`、auto、none、initial。复杂 basis 宜写长属性。grow 和 shrink 不取负值 |
| `gap row-gap column-gap order` | gap 的第一个值是行间距，第二个是列间距，仅给一值则相同。order 用整数控制 Flex/Grid 子项布局次序，不改查询与键盘导航顺序 |
| `justify-content align-content` | 常用 start、end、center、space-between、space-around、space-evenly。Flex 可写 flex-start、flex-end，align-content 还可用 stretch。分配剩余空间需要可确定尺寸 |
| `align-items align-self` | start、end、center、stretch，Flex 也可用 flex-start、flex-end。子项 auto 使用父容器规则。Flex 支持 auto 外边距。没有完整基线对齐 |
| `justify-items justify-self` | Grid 内使用 start、center、end、stretch，子项覆盖容器默认值。Flex 主轴用 justify-content 或自动外边距 |
| `place-items place-self place-content` | 依次展开为 align-* 和 justify-*。单值复制到两轴，双值先纵向对齐再横向对齐的写法适合 Grid |
| `grid-template-columns grid-template-rows grid-auto-rows` | 长度、百分比、fr、auto、`repeat(3, 1fr)`、`repeat(auto-fit, minmax(160px, 1fr))`、auto-fill。省略列模板时为单列 1fr。min-content、max-content 走简化的自动轨道测量。minmax 建议用确定的最小长度与 fr 上限 |
| `grid-auto-flow` | 按行放置。dense 或 row dense 从头回填空格。没有按列自动流。auto-fit 还受项目数量限制，repeat 的次数上限为 1000 |
| `grid-column grid-row` | 行列从 1 起，支持负线号、单独起点、`1 / 3`、`span 2`、`2 / span 2`。长属性为 grid-column-start、grid-column-end、grid-row-start、grid-row-end。没有命名区域、subgrid 或隐式自动扩列 |
| `list-style list-style-type` | list-style 映射到标记类型。li 可用 disc、circle、square、decimal、none。summary 自带开合标记，none 隐藏，必要时另改 padding-left |
| `table-layout border-spacing border-collapse` | table-layout 用 auto 或 fixed。border-spacing 一值或水平、垂直两值。collapse 把间距设为零，不合并冲突边框。td/th 的 colspan 支持正整数，同一行按最高单元格排版，未实现跨行 |

```css
.cards {
  display: grid;
  grid-template-columns: repeat(auto-fit, minmax(180px, 1fr));
  grid-auto-rows: 132px;
  gap: 12px;
}
.cards > article { display: flex; flex-direction: column; gap: 8px; padding: 14px; }
.cards button { margin-top: auto; }
.cards .wide { grid-column: 1 / -1; }
@media (max-width: 420px) {
  .cards { grid-template-columns: 1fr; grid-auto-rows: auto; }
}
```

## 中文、排版与文字装饰

| 属性 | 用法与差异 |
| --- | --- |
| `color font-size line-height` | 初始白色、16px、1.35。字号和最终行高取整。normal 约为 1.35 倍。无单位行高随子元素字号变化，有单位的行高按已计算值继承 |
| `font-weight font-style font` | normal、bold、bolder 和 600 及以上字重切换原生粗体。斜体写 italic。简写如 `font: italic 700 18px/1.5 sans-serif`，只解析字重、样式、大小和行高。字体名请单独写 `font-family` |
| `font-family` | 默认 `sdf_NotoSansCJK-Light28`。支持 DZFonts 资源名、[页面字体注册](#字体注册)、继承、逗号列表和 `var()` |
| `text-align vertical-align` | 常用 left、center、right、end。普通文本居中可用 vertical-align: middle，按钮文字与表格单元格有居中处理。容器内多个子控件的垂直对齐优先用 Flex |
| `white-space word-break` | normal、nowrap、pre、pre-wrap、pre-line、break-spaces。`word-break: break-all` 允许词内截断。中文有标点避让。需要完全保留空白的文本优先放在 pre 中 |
| `text-overflow line-clamp -webkit-line-clamp` | 单行省略需 nowrap、裁剪和有限宽度。多行用正整数限行，-webkit-line-clamp 同时存在时优先。把声明放在实际文本叶子上 |
| `letter-spacing text-transform text-decoration` | 字距取整，非零时逐字排布。英文支持 uppercase、lowercase。装饰支持 none、underline、line-through 和两者组合 |
| `text-shadow -webkit-text-stroke` | 单层文字阴影如 `0 1px 2px #0008`，描边如 `1px #101820`。效果受原生文字控件限制，避免紧贴裁剪边缘 |

```css
.title { white-space: nowrap; overflow: hidden; text-overflow: ellipsis; }
.description { line-height: 1.5; line-clamp: 3; }
```

### 字体注册

将同名的 `.fnt` 和 `.edds` 放在已挂载的 `DZFonts/gui/fonts/` 下。核心首次使用字体时扫描这一层目录，之后按文件名直接查找。例如 `extra_ui.fnt` 和 `extra_ui.edds` 可用 `font-family: extra_ui`。通过 `DZWFonts.Available()` 取得按名称排序的文件名列表，不含扩展名和别名。更新字体包后重启客户端。

| 资源名 | 可直接写入 `font-family` 或 `local()` 的名称 |
| --- | --- |
| `dz_pingfang` | `dz_pingfang`、`PingFang SC`、`PingFang`、`苹方`、`苹方-简`、`平方` |
| `dz_ms_yahei` | `dz_ms_yahei`、`Microsoft YaHei`、`微软雅黑`、`YaHei`、`msyh` |

以下示例为正文指定苹方，缺少资源时使用微软雅黑。别名只在当前页面中生效。每条规则依次尝试 `src` 中的来源。重名时取最后一条匹配当前 `@media` 条件且资源可用的规则。

```css
@font-face {
  font-family: "Panel Body";
  src: url("/DZFonts/gui/fonts/dz_pingfang.fnt"), local("Microsoft YaHei");
}
@font-face {
  font-family: "Panel Title";
  src: url("../fonts/heading.fnt");
}
:root { --ui-font: "Panel Body", sans-serif; }
body, input { font-family: var(--ui-font); }
.title { font-family: "Panel Title", var(--ui-font); font-size: 24px; }
.system-text { font-family: initial; }
```

- `url()` 使用已挂载模组的资源路径，可省略 `.fnt`。例如 `/MyMod/gui/fonts/heading.fnt` 需要与 `heading.edds` 在同一目录。以 `/` 开头表示 PBO 根路径，`./` 和 `../` 按声明所在样式表的目录解析。无前导斜杠的路径优先尝试完整虚拟路径，再尝试相对路径。
- `local()` 查找已加载的 DZFonts 文件名或别名。远程页面只可引用该目录已识别的资源。组件不读取 Windows 已安装的字体、磁盘绝对路径或网络字体。TTF、OTF 和 WOFF 需要事先制作为 DayZ 字体资源。
- 原生控件在创建时确定字体。核心自带苹方和雅黑的文字与输入框布局。首次使用其他资源时，会在 `$profile:DZWebViewFonts/` 下按路径生成两份布局文件，后续控件复用它们。无法写入时继续匹配后续字体族。字形表和贴图始终留在原模组中。
- 使用独立的 `font-family` 声明。注册只读取 `font-family` 和 `src`。粗体与斜体由控件渲染，如需单独指定某款字重的资源，可为其注册独立名称。普通文本、按钮文字、输入框、占位符和有序列表编号都可以使用。画布指令、地图标记和原生视频控件使用各自的字体。
- 未声明时继承父级。`inherit` 和 `unset` 也继承父级，`initial` 恢复游戏原字体。字体列表从左向右匹配，跳过未知名称。`Noto Sans CJK`、`sans-serif`、`system-ui`、`serif` 和 `monospace` 都选用游戏原字体。没有匹配名称时同样回退到原字体。切换以整个元素为单位，不会逐字补齐字库缺字。
- 运行时可以调用 `view.SetStyleProperty("title", "font-family", "PingFang SC");`。传空字符串移除行内声明，重新应用样式表和继承规则。

### 微软雅黑

已有 `.panel { font-family: "微软雅黑"; }` 继续生效。加载的 `DZFonts.pbo` 只提供雅黑时，可沿用上述带回退的注册方式。原生布局也可直接引用 `font "DZFonts/gui/fonts/dz_ms_yahei"`，不用加扩展名。

## 背景、贴图、边框与圆角

| 属性 | 用法与差异 |
| --- | --- |
| `background background-color background-image` | 单层纯色、linear-gradient 或 url。纯色 background 会清除背景图。单层 url 可用 `background: url(images/map_co.paa) center / cover no-repeat`。要分别控制颜色和图像时写长属性，不做平铺 |
| `background-size background-position` | 推荐 cover 或 contain，位置用 center、left、right、top、bottom、百分比或 px，可写两轴。不实现浏览器多背景和通用长度型尺寸语法 |
| `object-fit object-position` | img 支持 fill、contain、cover、none、scale-down。位置按剩余空间计算，默认居中。建议给图像预留明确宽高。img 的 color 会乘到原图上 |
| `border border-top border-right border-bottom border-left` | 例如 `1px solid #527572`。实线，可用 none 或 hidden 关闭。无虚线、点线或双线绘制 |
| `border-width border-style border-color` | 1 至 4 值按上右下左展开。可用四向长属性，如 `border-left-width`、`border-bottom-style`、`border-top-color`。边宽取整 |
| `border-radius` | 1 至 4 值，顺序为左上、右上、右下、左下。也可写 border-top-left-radius、border-top-right-radius、border-bottom-right-radius、border-bottom-left-radius。百分比按短边计算，单角最大为短边一半，不支持斜杠分轴椭圆 |
| `box-shadow` | 一层外阴影，偏移 X、偏移 Y、模糊、扩展、颜色，如 `0 4px 12px 0 #0005`。不支持 inset 和多层阴影 |
| `opacity accent-color` | opacity 可用 0 至 1 或百分比，与父级按绘制项相乘。accent-color 设置选中控件底色，显式 background-color 可覆盖它 |

```css
.panel {
  background: linear-gradient(135deg, #16232c 0%, #214a44 55%, #142e2c 100%);
  border: 1px solid #46746a;
  border-radius: 12px 24px 12px 24px;
  box-shadow: 0 5px 14px #0005;
}
.bar { background: linear-gradient(to right, #74dab3 0% 65%, #35424b 65% 100%); }
```

`linear-gradient()` 至少需要两个色标，可省略方向，或用 `to right`、`to bottom left` 这类方向及 deg、rad、turn。色标位置支持百分比和 0，也可给单个色标两个位置。中间未指定的位置会均分。没有径向渐变、锥形渐变和重复渐变。

一个渐变背景使用一张 CanvasWidget，在画布内插值绘制色带并合并相邻同色区域。边框和底色圆角可在该画布完成。静态画面可复用，尺寸和颜色不断变化时可能重画。斜向渐变、阴影、透明叠加与浏览器存在差异。

父级圆角不会对所有子控件做圆角裁剪。贴边图片需要相应圆角，本地图片的圆角显示可能增加条带控件。`set:` 图集保留原始 UV。文字、编辑框和命中区域仍受原生控件及像素取整影响。

`item-preview` 和 `player-preview` 按扣除边框和内边距后的内容区定位，跟随元素缩放和透明度。模型按矩形裁剪，`border-radius` 负责背景与边框。建议用 `padding` 为圆角留出空间。调整角色模型大小用 `data-zoom`，水平朝向用 `data-yaw`。

`video` 按 HTML 宽高计算比例，CSS 负责实际显示区域。默认等比完整显示。`object-fit` 可选 `contain`、`cover`、`fill`、`none`、`scale-down`，用 `object-position` 对齐。画面按内容区矩形裁剪。游戏内全屏强制等比居中，退出后恢复页面设置。

`dayz-map` 同样使用矩形内容区，可直接作为 Flex 或 Grid 子项。用 `width` 和 `height` 控制地图在面板中占用的尺寸，用 `data-scale` 控制地图内显示的范围。地图上方的纯装饰层建议设置 `pointer-events:none`，以保留选点和拖动。

`canvas` 的绘制区域扣除内边距和边框，按矩形裁剪。HTML 的正整数宽高确定逻辑坐标，CSS 宽高确定显示区域。两者宽高比不同时，图形坐标沿两轴独立缩放，线宽和文字按较小倍率缩放。CSS `opacity` 同时影响图形、图片和文字。圆角背景需要为绘图留白。

## 变换和动效入口

`transform`、`scale`、`transform-origin`、`transition`、`animation` 与相应长属性见“动画、过渡与变换”章节。静态布局可用的属性多于动画能插值的属性。未列出的 CSS 功能先查实现，再决定是否使用。不要直接复制浏览器框架生成的整份样式表。

# 动画、过渡与变换

希望鼠标移上按钮时变大、移开时恢复，用 `transition`。希望灯自动呼吸、图标反复运动、面板按多个时间点入场，用 `@keyframes` 配合 `animation`。二者都由 DayZ GUI 更新队列按经过的时间采样，不需要在 Enforce Script 里写逐帧循环。

## 三个可以直接用的效果

```html
<div id="lamp"></div>
<button id="tune" type="button">切换频道</button>
<div id="card" class="enter">已连接</div>
```

```css
/* 每两秒呼吸一次。0 秒和 2 秒相同，1 秒时最大最亮。 */
@keyframes breathe {
  0%, 100% { transform: scale(.75); opacity: .35; }
  50%      { transform: scale(1.2); opacity: 1; }
}
#lamp {
  width: 22px; height: 22px; margin: 12px;
  border-radius: 50%; background: #77ebc2;
  box-shadow: 0 0 10px #70ffc8aa;
  animation: breathe 2s ease-in-out infinite;
}
#lamp.paused { animation-play-state: paused; }
#lamp.reset { animation-name: none; }

/* 可中断的贝塞尔过渡。 */
#tune {
  transform-origin: center;
  background: #156354;
  transition: transform 320ms cubic-bezier(.34, 1.56, .64, 1),
              background-color 150ms ease-out;
}
#tune:hover { transform: scale(1.06); background: #248970; }
#tune:active { transform: scale(.97); }

/* 先给浏览器可理解的标准缓动，再给组件的弹性曲线。 */
@keyframes arrive {
  from { scale: .65; opacity: 0; }
  to   { scale: 1; opacity: 1; }
}
#card.enter {
  animation: arrive 700ms ease-out both;
  animation-timing-function: elastic(2.5, 6);
}
```

关键帧百分比表示一轮经过的时间比例。上例灯的 50% 是第 1 秒，和显示器帧率无关。渲染器分别计算每个属性的中间值。一个只声明 opacity 的中间点不会截断 transform 的插值。`from`、`to` 分别等价于 0%、100%。位置可写 0 到 100 的小数百分比，可逗号分组。相同位置的声明按顺序合并，缺失端点取基础样式，关键帧中的 `!important` 声明会被忽略。

## 属性、时序和默认值

| 属性 | 支持范围 |
| --- | --- |
| `transform` | `translate(x, y)`、translateX、translateY、rotate、rotateZ、scale、scaleX、scaleY。多个函数以空格分隔。位移百分比参照本元素宽高。角度支持 deg、rad、turn。translate3d 和 scale3d 仅取平面分量 |
| `scale` | 单值或两个空格分隔的值，如 `1.1`、`120% 80%`。与 transform 中的缩放相乘。负数压到零，零隐藏绘制并保持动画计时。无负比例镜像 |
| `transform-origin` | 默认中心。可写 `left top`、`center`、`50% 50%`、`8px 20px`。影响缩放和旋转。没有透视、斜切和通用矩阵插值 |
| `transition` | 一组按“属性 时长 曲线 延迟”书写，多组逗号分隔。长属性为 transition-property、transition-duration、transition-timing-function、transition-delay。默认 all、0s、ease、0s。none 停用。多条命中时后项优先，可用显式 0s 排除某属性 |
| `animation` | 推荐“名称 时长 曲线 延迟 次数 方向 填充 播放状态”。长属性可分开覆盖。多组用逗号分隔，短列表循环匹配，避免把方向或缓动关键字作为动画名 |
| `animation-name` | 默认 none。必须有同名且媒体条件匹配的关键帧定义，同名规则取最后一个匹配项。多个有效动画写同一属性时后项覆盖前项 |
| `animation-duration animation-delay` | 默认均为 0s。s、ms 均可。第一个时间为时长，第二个为延迟。负延迟提前进入播放进度，如 2s 动画配 -1s 从中点开始 |
| `animation-timing-function` | 默认 ease。可以在某个关键帧中设置从该点开始的下一段曲线 |
| `animation-iteration-count` | 默认 1，支持 0、非负整数、小数、infinite。`2.5` 表示两轮后再播放半轮 |
| `animation-direction` | 默认 normal。reverse 反向，alternate 正反往返，alternate-reverse 从反向起步 |
| `animation-fill-mode` | 默认 none。backwards 在延迟期间应用起始姿态，forwards 在有限轮次结束后保持结束姿态，both 同时开启。方向和小数轮次会影响结束姿态 |
| `animation-play-state` | 默认 running，paused 暂停并保留进度。相同名称的动画在重新计算样式时可延续进度 |

## 能插值的属性

| 改动 | 条件 |
| --- | --- |
| `transform scale opacity color` | 常规平移动画优先用 transform。几何值可过冲，颜色通道和透明度受限。透明度限定在 0 到 1 |
| `background-color border-color` | 纯色背景与已存在的边框，可用 1 至 4 个边框色。background 可以写纯色。无法逐帧插值渐变色标、贴图、圆角、阴影或边框宽度 |
| `left top` | 关键帧支持 `position: absolute` 和 `position: fixed`。百分比分别参照直接父级内容区和 WebView 视口。过渡读取前后位置，常规流移动优先用 translate |
| `width height` | 仅适合无文字、无子盒、非 input 的叶子，如独立进度条。受最小最大尺寸限制。需要缩放整个面板时改用 scale |

`transition: all` 只覆盖已实现的插值属性。没有对 display、布局间隙、网格轨道、font-size 或 CSS 自定义属性本身做通用插值。`transform` 和独立 `scale` 可分别占用不同动画通道，便于同时实现悬停和持续运动。过渡被中途改变目标时从当前画面继续。

固定浮层的 `width` 和 `height` 关键帧同样以视口为百分比基准，仍受上表的叶子节点限制。持续跟随鼠标用 `MoveLayer`，无需逐帧切换 CSS。要从手动位置回到样式指定的位置，先调用 `ResetLayerPosition`。窗口置顶使用 `BringLayerToFront`，`z-index` 不做插值。

## 曲线和控制

- 标准曲线有 linear、ease、ease-in、ease-out、ease-in-out 和 `cubic-bezier(x1, y1, x2, y2)`。x1 和 x2 在 0 到 1 内，y 可以超出区间形成过冲。没有 steps()。
- DZWebView 额外支持 elastic、elastic-out、elastic-in、elastic-in-out 和 `elastic(振荡次数, 衰减次数)`。默认 2.5 次振荡、7 次振幅减半。第二个数越大，回弹越快平息。普通浏览器可使用前一条标准声明作为回退。

```cpp
void PauseLamp(bool paused)
{
    m_WebView.SetClass("lamp", "paused", paused);
}

void ReplayLamp()
{
    m_WebView.SetClass("lamp", "reset", true);
    m_WebView.Refresh();
    m_WebView.SetClass("lamp", "reset", false);
    m_WebView.SetClass("lamp", "paused", false);
}

void PreviewLampMiddle()
{
    m_WebView.SetClass("lamp", "reset", true);
    m_WebView.Refresh();
    m_WebView.SetClass("lamp", "reset", false);
    m_WebView.SetStyleProperty("lamp", "animation-delay", "-1s");
    m_WebView.SetClass("lamp", "paused", true);
}
```

从预览回到正常开头前，先用 `m_WebView.SetStyleProperty("lamp", "animation-delay", "");` 移除负延迟，再调用 `ReplayLamp()`。中间的一次 Refresh 让渲染器真正看到动画被移除。连续两次改类而不刷新会被合并。无限循环恰好跨过 100% 时进入下一轮，要查看单轮末帧可临时改为一次播放配 forwards。

## 平滑度与成本

- 缩放保留原有换行和布局，父级会带动子项，周围兄弟不会逐帧让位。给放大的内容预留边距。原生命中、裁剪和字形存在像素取整，文字按较小缩放轴取字号，编辑框受原生控件限制。
- 平移或缩放简单元素通常比不断重绘大面积渐变、圆角贴图和改变布局尺寸更合适。避免在每次 GUI 更新中重建 HTML、重复调用 Refresh，或让多个动画竞争同一属性。
- 失去前台焦点或帧间隔变长时，连续画面之间的变化会增大。视口隐藏会停止正常动画更新。`IsAnimating()` 包含远程加载动效和页面活动队列，不能作为 FPS 计数器，也没有 animationend 或 transitionend 脚本事件。

# 绘制与性能

## 浮层与原生控件的绘制顺序

`position: fixed` 将元素的原生外框挂到当前文档根下，保留逻辑父子关系。菜单可以跨过滚动区和裁剪边界。普通元素仍按所在容器排序，单独提高它的 `z-index` 不能把它移出容器。浮层只覆盖当前 WebView，外部 Widget 和其他菜单的顺序由宿主决定。

物品、角色和地图通过 DayZ 的原生绘制阶段显示。组件会把 CSS 层级换算成原生优先级，切换前后顺序时同步子控件。用一个固定窗口包住一组预览，另设 `z-index: var(--dzw-layer-tooltip)` 的固定提示。多个原生预览可以并排显示。DayZ 1.30 下建议最多让两个带原生预览的窗口互相遮挡。三个及以上重叠时，后面的窗口共用绘制阶段，它们之间可能穿透。可把非活动窗口隐藏，或把预览并排放在同一窗口中。

浮层和需要排序的控件按需登记，挂载、移除、置顶或优先级变化时更新顺序。没有为浮层增加逐帧全页排序或锚点轮询。页面无修改且尺寸不变时，`Refresh()` 可跳过布局和绘制。跟随鼠标时仅传新坐标给 `MoveLayer`，避免反复设置 `left`、`top` 再刷新页面。打开菜单时调用一次 `PlaceLayerAt`，需要跟随按钮时在相关位置变化后重新定位。

## 渐变与动画开销

每个渐变背景使用一个 `CanvasWidget`。引擎解析 `linear-gradient()` 的方向和色标，用预乘透明度插值。纵向和横向渐变按行或列绘制并合并连续同色带，斜向渐变沿垂直于渐变轴的方向画色带。边框与圆角在同一张画布处理。静态背景复用画布，透明度改变时沿用色标位置。尺寸或实际颜色变化仍会触发重画，大面积渐变连续缩放比移动一张现成图片耗时。

动画使用 DayZ GUI 更新队列，每帧按实际经过的秒数采样。普通图片的常用适配模式和动态纯色圆点保留小数坐标，圆点和圆形光晕使用共享的灰度距离遮罩。按钮命中与裁剪边界按像素对齐。宿主进入后台或游戏帧率下降时，连续两次绘制之间的距离会变大。

## 画布的绘制顺序与开销

`DZWebCanvas` 记录逻辑坐标下的图元。连续图形共享一个 `CanvasWidget`。画布文字使用固定中日韩字体的 `TextWidget`，不继承页面的 `font-family`，图片使用 `ImageWidget`。例如先画折线、再画文字、最后画高亮点，会按相同顺序得到两层原生画布和一个文字控件。把能放在一起的图形连续绘制，可以减少控件数。

圆环、圆弧、实心圆、直线、折线和三次贝塞尔曲线默认抗锯齿。每行沿纵向取 8 个样本，横向按实际覆盖宽度计算透明度，再把同色相邻像素合成一段。一次 `DrawPolygon` 或 `DrawBezier` 内重叠的线段先合并，半透明转角只着色一次。多次独立绘制仍按调用顺序叠加。抗锯齿作用于画布图形，`DrawImage` 的清晰度取决于原图和显示尺寸。

可见画布追加指令时只绘制新内容。显示尺寸、透明度、文字缩放改变或窗口化列表重建时，自动按原顺序重绘。`Clear()` 清空逻辑指令、原生线条并隐藏文字和图片，同类控件可在下一次绘制中复用。动态图表按数据变化清空重绘，避免每帧反复追加历史数据。长折线优先用一次 `DrawPolygon(points, width, color, false)`。

## 原生地图的视野与标记

每个渲染出的 `dayz-map` 使用一个原生 `MapWidget`。地图由引擎绘制，普通重排、动画和窗口尺寸变化只更新内容区几何和交互状态，不重设中心或重复添加标记。隐藏节点保留控件，窗口化列表回收行前保存视野，行重新显示时恢复视野并重放 `AddMapMarker` 记录的标记。直接调用原生 `AddUserMark` 添加的标记不在这份记录中。

初次显示或尺寸变化后，原生地图可能暂时沿用旧的投影范围。组件等原生投影与新的内容区中心对齐后恢复视野。需要在加载回调中定位时使用 `SetMapView`，在画面稳定后再通过原生 `MapToScreen` 读取屏幕位置。中文等非 ASCII 标记文字用中日韩字体单独绘制，按原生图标的投影定位。清理时调用 `ClearMapMarkers`，可同时移除图标和文字。

## 原生预览的开销与释放

物品预览按类名创建一个仅在本机使用、禁用模拟且不持久化的展示实体。旋转同类物品时复用该实体，换类、清空、隐藏节点或释放视图时清理。物资清单可以只给选中项保留一个预览，其他行用名称和图标。

角色预览用原生 `PlayerPreviewWidget` 引用已有玩家。只在有角色预览的页面上检查手持物和直接穿戴的装备，间隔约 0.2 秒。隐藏节点或调用 `Show(false)` 时释放角色控件并保留绑定，显示后按需重建。列表回收行会释放对应控件，重新滚入后按节点状态恢复。请保存节点 ID，避免长期持有原生控件。

## 可复用写法

下面的卡片布局会随宿主宽度改变列数。只给滚动容器的直接子项加 `content-visibility: auto` 即可按可视范围建立和释放 Widget，保留节点、布局、选择器和输入值。该优化减少屏幕外控件数量，完整 DOM 和布局仍有成本。

```css
.products {
  display: grid;
  grid-template-columns: repeat(auto-fit, minmax(160px, 1fr));
  grid-auto-rows: 180px;
  gap: 12px;
  max-height: 70vh;
  overflow-y: auto;
}
.products > article {
  content-visibility: auto;
  padding: 14px;
  border: 1px solid #41615b;
  border-radius: 8px 20px 8px 20px;
  background: linear-gradient(135deg, #142c34, #185747);
}
.products > article::before {
  display: block;
  content: attr(data-count) " 件";
  color: #ffcf85;
}
@media screen and (max-width: 420px) {
  .products { grid-template-columns: 1fr; }
}
```

```cpp
m_View.SetAttribute("item0", "data-count", "5");
m_View.SetStyleProperty("item0", "border-color", "#ffd28b");
m_View.ScrollIntoView("item0", "center");
```

## 视频的开销与释放

视频由 DayZ 的 `VideoWidget` 解码。控制栏使用原生按钮、滑块、文本和一张小画布。调整 CSS 尺寸沿用同一播放器。隐藏页面或节点时，组件暂停正在播放的视频，重新显示时按先前的播放意图恢复。切页、删除节点或销毁视图会卸载播放器和全屏层。

本地 PBO 片源首次使用时要复制到用户档案。远程视频分帧写盘，整文件模式下载完成后打开。分段模式按整片毫秒管理两个 `VideoWidget`，当前段播放时在后层准备下一段，交接时交换图层。只在分段播放时创建后层播放器。时间轴上的缓存区间按需向后扫描。列表中的多个视频建议指定海报和 `preload="none"`，用户选择后按需启动。

## 与桌面浏览器的差异

- 目标是游戏内的菜单、公告、列表、图文和表单。没有 JavaScript、浏览器 DOM、任意网页导航、网页字体、iframe 或第三方前端框架运行环境。视频限原生播放器可解码的 MP4。
- `<item-preview>` 与 `<player-preview>` 依赖 DayZ 客户端。浏览器只能对照布局，可用 `display: inline-block` 和明确宽高为模型留位。
- 不支持完整 CSS 规范。没有通用 CSS 嵌套规则、@import、:has()、命名网格区域、rowspan、浏览器完整层叠上下文、横向滚动、多层背景、滤镜或任意变换矩阵。暂未实现 select、textarea 和完整 HTML5 表单校验。
- 默认样式针对游戏 UI 设置。要与浏览器对照，建议显式设置 `* { box-sizing: border-box; margin: 0; padding: 0; }`，并写清行高、间距、控件颜色和尺寸。建议页面文件使用 UTF-8，外部 CSS 使用小写关键字。
- 页面文本默认使用 `sdf_NotoSansCJK-Light28`。加载 `DZFonts.pbo` 后可通过 `font-family` 选择微软雅黑。测量和绘制共用同一套字体布局，切换字体会重新计算字宽、换行与省略位置。字号按屏幕高度校正。字体粗细、字宽、按钮尺寸、插入光标和浏览器会有差异。非零字距为逐字定位，避免给长段落设置大范围字距。单行编辑依赖原生 EditBox。
- 圆角使用圆弧和透明覆盖率，半径上限为短边的一半，未实现椭圆半径。斜向渐变使用近似的像素方向。子元素溢出区域仍由原生矩形裁剪，建议给铺满容器的本地图片设置对应圆角。DayZ 的 `set:` 图集保留原生 UV，不做分条圆角。阴影和半透明子树采用近似绘制。
- 初次加载会解析、测量和绘制。后续更改合并处理，未改变的背景会复用绘制结果。动画更新活动节点和受影响的后代，不逐帧重排兄弟元素。大图圆角会增加图片条带控件，建议限制同屏大半径图片数量。

# 远程页面、图片和交互

`LoadURL` 可以加载受信任站点的 HTML、同源外部 CSS、图片和可选的 JSON 交互配置。页面仍由 DayZ 原生控件绘制。`<script>` 会导致解析失败。模型、游戏逻辑、RPC、权限和业务数据由本地 Mod 与专服负责。

`LoadURL` 拒绝 `<item-preview>` 和 `<player-preview>`。`SetInnerHTML`、`AppendHTML` 以及 `Repeat` 展开的片段沿用远程页面限制。远程页需要商品图时可用 `img`。需要实时模型时，在宿主中使用独立的本地视图，由 `LoadFile` 或 `LoadHTML` 创建预览，交给客户端脚本更新。

远程页面可声明 `<dayz-map id="routeMap" data-scale="0.33" data-action="pickRally"></dayz-map>`。底图来自客户端当前任务世界，无需下载地图图片。`actions.json` 可将选点动作通过 `emit` 交给已注册的宿主回调。坐标从 `e.MapPosition` 读取，标记和图标由 Enforce 脚本设置。每次成功加载新文档后，在 `GetOnURLLoaded()` 回调中重新添加业务标记。

远程页面可以放置 `<canvas>`，由客户端在加载成功后通过 `GetCanvas` 绘制。`DrawImage` 使用页面已声明的同源图片或 `set:` 图集。只在绘图指令里使用的图片，需要在 HTML 预先声明，例如 `<link rel="preload" as="image" href="images/marker.png">`。随后使用 `canvas.DrawImage("images/marker.png", 8, 8, 24, 24)`。未声明的路径返回 false。`actions.json` 的 `emit` 可以把画布点击转给宿主回调，坐标取 `e.CanvasPosition`，绘图代码留在 Enforce Script 中。

## 在本机打开示例

1. 要看到电台入口，请加载本版 `@DZWebView` 中的 `DZWebView.pbo` 和 `DZWebViewDemo.pbo`。同一客户端只加载一份核心。
2. 在仓库根目录进入 `tools/remote`，或解压 `DZWebView-Remote.zip` 并进入包含 `serve.py` 的目录。使用 Python 3.10+。示例的 PNG、JPG、WebP 转换需要 Pillow 12+。安装依赖后运行以下命令。
3. 开启游戏并进入任务，按 **Home** 打开电台，然后点击 **远程路书**。点击 **北岭瞭望塔** 会同时切换图标、地图和文字。勾选 **夜间出发** 可显示提醒。确认后会向已注册的 `acceptRoute` 回调发送事件，只在日志中记录选项。
4. 修改 `gui/pages/expedition/style.css` 或 `actions.json` 后点击 **刷新**。点击 **返回电台** 释放路书，按 Esc 关闭菜单。按 Ctrl+C 结束服务器。

```powershell
python -m pip install -r requirements.txt
python -B serve.py
```

要查看慢速加载效果，用 `python -B serve.py --delay 2` 启动。后端延迟清单或普通 HTML，以及实际请求的图片和视频块响应，单位为秒。已有完整缓存时不会再次下载未变化的图片。示例只监听 `127.0.0.1:18647`，因此应与游戏客户端运行在同一台电脑。正式使用时在自己的 Mod 里写入玩家可访问的 HTTPS 地址，部署同源站点及图片转换服务，或提前生成静态图片响应。不要把玩家输入当作页面地址。

同一服务也提供每日签到页 `http://127.0.0.1:18647/gui/pages/daily-check-in/index.html`。签到依赖客户端和专服加载 `DailyCheckIn` 与 `DZWebView`。与电台示例不同，页面会使用专服返回的数据，成功领取会发放真实物品。详见完整仓库的 `source/DailyCheckIn/README.md`。

## 宿主接入

在菜单控制器里持有视图。在创建时订阅一次，按需调用 `RefreshPage`。页面加载完成前不要访问新页面的节点。下面的类可以用于独立窗口，将回调中的示例逻辑替换成自己的业务入口。

```cpp
class MyExpeditionPanel
{
    protected ref DZWebView m_View;

    void MyExpeditionPanel(Widget host)
    {
        m_View = new DZWebView(host);
        m_View.GetOnURLLoaded().Insert(OnLoaded);
        m_View.RegisterAction("acceptRoute", ScriptCaller.Create(OnAccept));
        m_View.SetData("host.name", "切尔纳鲁斯");
        RefreshPage();
    }

    void RefreshPage()
    {
        if (!m_View.LoadURL("http://127.0.0.1:18647/gui/pages/expedition/index.html"))
            Print(m_View.GetLastError());
    }

    void OnLoaded(bool success, string reason)
    {
        if (!success)
            Print(reason);
    }

    void OnAccept(DZWebEvent e)
    {
        Print(m_View.GetText("route"));
    }
}
```

示例 PBO 另注册 `reloadPage` 和 `backRadio`，在 GUI 队列中处理刷新与返回。实际项目按自己的菜单入口注册这两个动作或移除对应按钮。退出时释放持有的 `ref`，或调用 `Destroy()` 后释放。远程页面可触发这个视图上已经注册的动作。建议为远程页面单独创建视图，只注册该页面需要的动作。涉及货币、物品、签到和权限时由服务器判定是否允许。

## HTML、样式和路径

远程 CSS 可以直接写 `font-family: "Microsoft YaHei", sans-serif;`。字形与贴图由本地 `DZFonts.pbo` 提供，不加入远程资源清单。未加载字体包时客户端沿用游戏原字体。更新字库需同步本地 PBO，刷新页面只会更新样式。

```html
<!doctype html>
<html lang="zh-CN">
<head>
  <meta charset="utf-8">
  <link rel="stylesheet" href="../../shared/css/base.css">
  <style>.hero { height: 180px; }</style>
  <link rel="stylesheet" href="style.css?v=2">
  <link rel="dz-actions" href="actions.json">
  <link rel="preload" as="image" href="images/alternate.png">
</head>
<body>
  <main id="plan">
    <header class="hero"><h1>{{ui.title}}</h1></header>
    <img id="badge" src="images/compass.png" width="96" height="96">
    <button id="choose" data-action="selectRoute" data-value="北岭">选择北岭</button>
    <p id="tips" hidden>上山前请备水。</p>
  </main>
</body>
</html>
```

- HTML 的 `href`、`src`、`style`、`<style>` 和动作配置中的图片路径相对 HTML 所在目录。独立 CSS 中 `url(...)` 相对该 CSS 文件，支持 `./`、`../`、站点根路径 `/` 与同源完整 URL，保留查询串，忽略片段。使用带完整目录和文件名的页面地址。`set:` 图集直接使用 DayZ 资源。
- 网络资源地址由宿主指定的同一协议、主机和端口解析。`//host`、跨站绝对路径、`$profile:` 及越过站点根的相对引用会导致失败。不要依赖跳转。`LoadHTML` 仍仅支持行内或内嵌样式，`LoadFile` 仍解析本地资源。CSS `@import`、多背景、data URI 和浏览器脚本不受支持。
- 并发窗口最多 4 条请求。独立 CSS 和 `style` 块按源码顺序应用。同一路径的样式只下载一次，重复引用仍按顺序参与层叠。图片按解析后的路径和查询去重。`data-dayz-src` 优先于 `src`。
- 加载时会收集 `img`、`background` 或 `background-image` 中直接以 `url(...)` 开头的单张图片、图片变量以及 `image` 操作里的图片。悬停和媒体查询可能用到的图也会预载。模板和运行时的 `SetAttribute`、`SetStyle` 只能使用当前页已声明的图片或 `set:`，其他图片用上方的 `preload` 事先声明。

## actions.json

每页至多一个 `<link rel="dz-actions" href="actions.json">`。该配置只解释下表中的操作。`actions` 的名字与 `data-action` 或 `onchange` 等事件属性对应。以下配置与上面的 HTML 配套。

```json
{
  "version": 1,
  "data": { "ui.title": "选择路线" },
  "actions": [
    { "name": "selectRoute", "steps": [
      { "op": "data", "key": "ui.title", "value": "$argument" },
      { "op": "class", "id": "plan", "key": "north", "value": "true" },
      { "op": "image", "id": "badge", "value": "images/alternate.png" },
      { "op": "visible", "id": "tips", "value": "true" },
      { "op": "disabled", "id": "choose", "value": "true" },
      { "op": "emit", "key": "acceptRoute" }
    ] }
  ]
}
```

| 操作 `op` | 目标和取值 |
| --- | --- |
| `data` | `key` 是以 `ui.` 开头的数据键，更新所有对应的文本绑定 |
| `text` | `id` 指向无子元素、未绑定的文本节点，可直接改按钮文字。不用于 `input`、`img` |
| `value` | `id` 指向输入框，修改输入值 |
| `image` | `id` 指向 `img`，`value` 是静态图片路径或图集，加载此页时已获取 |
| `class` | `id` 指向元素，`key` 是单个类名，用开关值增加或移除该类 |
| `visible`、`disabled` | `id` 指向元素，用开关值控制显示或禁用 |
| `checked`、`open` | 分别指向可勾选输入和 `details`，使用开关值 |
| `scroll` | `id` 指向目标，`value` 可用 `start`、`center`、`end`、`nearest` |
| `emit` | `key` 是已在该视图注册的宿主动作名，只可放在最后一步。传入原事件，并将 `e.Action` 设置为该名字 |

- 所有 `value` 都写成 JSON 字符串。`data`、`text`、`value` 可以使用固定文本，或将整个值写为 `$value`、`$argument`、`$id`，分别取事件值、参数和源元素 ID。开关值可用 `"true"`、`"false"`、`"toggle"`、`"$checked"`。
- 每一步均可附加 `"when":"checked"` 或 `"when":"unchecked"`，按事件的勾选状态决定是否执行。省略则始终执行。按书写次序执行，某步失败即停止，之前已发生的更改不会撤回。
- `version` 固定为数字 1。每个动作需要唯一的名字和非空步骤数组。目标元素须在页面解析时具有确定的 ID。同名的 `RegisterAction` 优先于配置动作。`emit` 不转发至其他配置动作。
- 配置中的初始 `data` 和 `data` 操作只允许 `ui.*` 键。在带配置的页面内，这些键只在当前页生效，刷新后恢复配置初始值。宿主的长期数据使用其他前缀，例如 `host.name`。避免向页面提供敏感信息。

## 持久缓存和按文件更新

使用配套的 `serve.py` 和 `DZWebView.pbo` 即可启用。页面地址、`LoadURL(url)`、`GetOnURLLoaded()` 和原有 HTML 写法都不需要改动。在控制器中保留一个稳定的页面 URL。每次打开或手动请求更新调用 `LoadURL`，`Refresh()` 仅刷新本地布局与绘制。打开中的页面不会定时轮询。

| 场景 | 请求和结果 |
| --- | --- |
| 第一次打开 | 先请求清单，再下载页面引用的资源。全部通过解析和图片打开检查后，保存这一版 |
| 关闭后重开，或重启游戏后使用同一客户端 profile | 请求 1 次清单。版本匹配且本地文件可用时，直接读取文本和 PAA |
| 更改了一个 CSS、HTML、动作文件或同名图片 | 请求清单并仅下载变化的文件。新增引用会按需下载，移除的引用随新版提交清理 |
| 打开页面时资源服务不可用，或新版加载失败 | 有该 URL 的完整缓存时，用上次成功版本重新建立页面，完成回调为 `success=true`。日志含 `Using previous complete page`。首次使用且没有可用缓存时回报失败 |
| 已显示该远程页面时刷新失败 | 保留正在使用的界面、输入和选择，回调 `success=false` 并提供原因。可再次 `LoadURL` 重试 |

客户端将索引、UTF-8 文本和已转换的 PAA 保存在 `$profile:DZWebView\` 下，文件名以 `v1_` 开头。以完整页面 URL 区分缓存，包含协议、主机、端口、路径和查询串，忽略片段。每个页面独立保存资源。切换客户端 profile、改域名、改端口或给入口加随机时间戳，都会产生新的缓存。若需彻底清除，退出游戏后仅清理客户端该目录内的 `v1_*.json`、`v1_*.txt`、`v1_*_ca.paa`。不要删除专服的 `DailyCheckIn` 目录。

只有公开、可信的界面资源适合持久化。文件以明文保存在玩家电脑上，URL 也写入索引。不要使用带密钥、登录票据、个人数据的页面或按用户生成的动作配置。表单输入、运行时 `SetData`、动态列表、玩家资格和领取记录不会写入界面缓存。签到等业务仍要从专服取得最新状态。恢复旧版页面也不能替代专服校验。

### 自建服务如何实现协议

1. 客户端在入口 URL 上追加 `__dzw_manifest=1`。已有查询参数会保留。服务对这个请求返回 UTF-8 JSON，保持清单实时更新，建议设置 `Cache-Control: no-store`。以下是只引用一张样式表的示意清单，实际版本值由服务计算。

```json
{
  "DZWCache": 1,
  "Files": {
    "gui/pages/notice/index.html": "4045f5ebbace96aba0848aeaaaad784e1230b6a3280fd64c77c9e0909b2e3082",
    "gui/pages/notice/style.css": "01ea95043b77462a071222ee478f03b969099911ac754f972616686268b07bf4"
  }
}
```

2. `Files` 使用相对站点根目录、不带前导斜杠的**源文件**路径。入口和每个依赖都要有一个由 64 个小写十六进制字符组成的版本值。图片键使用原图名称，省略传输接口的 `.dzw.json` 后缀。客户端先找带查询串的键，再找去掉查询串的键。查询串会改变响应内容的服务应提供精确键。清单中多出的文件不会被预取。
3. 示例服务读取公开 `gui/` 下的可发布文件，按内容计算 SHA-256。图片的输入是 `b"dzw-paa-v1\0"` 加源图字节。转换规则有变化时应一起更换这个前缀。版本用于更新判断，站点可信性仍需由部署方保障。
4. 未命中时，客户端在真实资源请求末尾追加 `__dzw_v=<版本>`。例如 `style.css?v=1&__dzw_v=…`、`images/badge.png.dzw.json?__dzw_v=…`。服务先核对请求版本，再从相同字节生成响应。示例服务在文件已变化时返回 HTTP 409。保留 `__dzw_manifest`、`__dzw_v` 和视频使用的 `__dzw_stream`、`__dzw_part`、`__dzw_offset`，代理应转发原查询串。清单本身沿用 1 MiB 文本上限。
5. 同源、大小、图片类型和动作白名单等限制持续生效。新版本只在所有依赖就绪后提交，取消或失败不会用半套文件覆盖上一版。未变化的图片可直接从磁盘打开。旧页面仍在使用的文件会等到该页释放后清理。

**兼容已有服务**　若服务忽略清单参数并直接返回 HTML，客户端按原流程加载，仍可使用同页去重。此模式没有跨重启缓存。首次使用时，若服务直接拒绝清单请求，客户端会尝试原始 URL。要获得持久缓存和增量更新，服务与核心都应升级。单纯静态托管原图无法提供纹理响应，也不会自动生成版本清单。

## 自动骨架屏和完成时机

1. 空视图第一次调用 `LoadURL` 后立即显示通用骨架和顶部滑动指示条。占位块按位置错开明暗变化，无须在 HTML 或 CSS 中添加加载元素。
2. HTML、样式表和动作配置就绪后，如果还要取图，组件会按当前宿主宽高预排版，用图片块、按钮块、输入框和文本行替换通用骨架。为图片声明宽高能减少图片就绪后的尺寸变化。未设尺寸时，预排版不一定等于最终布局。
3. 图片全部通过 DayZ 打开检查后，新页面一次性展示，加载层移除，触发 `GetOnURLLoaded`。没有图片的页面会跳过第 2 步。加载层的脉冲只更新颜色，尺寸变化时才重新布局。滑动指示条不代表下载百分比。
4. 视图已有内容时，再次加载只叠加顶部指示条，旧页保留到新页成功。失败时移除加载层，保留旧页并回调错误信息。打开页面时优先尝试恢复已保存的完整版本，无法恢复时由宿主显示重试入口。
5. `IsLoading()` 可查询整个加载过程，`IsAnimating()` 也计入加载动效。`CancelLoad()`、发起新加载或销毁视图会解除原请求并清理其加载层，原请求不再回调。`LoadHTML`、`LoadFile` 仍为本地同步加载。

## 远程视频

将 MP4 放到站点的 `gui/pages/<page>/videos/`，用相对于 HTML 的路径引用。页面作者只写一个 `src`，无需手动切片、编写播放列表或安装客户端解码工具。

```html
<video id="briefing" width="1280" height="720" controls preload="none"
       src="videos/intro.mp4" poster="images/cover.png"></video>
```

### 部署和试播

更新客户端使用的 DZWebView 核心 PBO，并将 `serve.py`、`dzw_video.py`、`texture.py` 放在同一服务目录。给运行服务的账号安装带 libx264 的 FFmpeg 和 FFprobe，确保两条命令都在 PATH 中。JPG 海报依赖 Pillow。以下命令在配套服务目录运行。

```powershell
python -m pip install -r requirements.txt
ffmpeg -version
ffprobe -version
python -B serve.py --port 18647 --video-mode segments --video-seconds 4
```

在游戏里调用 `view.LoadURL("http://127.0.0.1:18647/gui/pages/route-video/index.html");`。该示例包含 6 秒无声短片，使用上面的 `segments` 参数即可演示两段播放。示例服务只监听本机。发布时使用客户端可达的同源站点并转发完整查询串。升级 Python 代码或切换启动参数后重启资源服务。替换 HTML、CSS 或视频内容只需保存后重新调用 `LoadURL`。

| 服务选项 | 行为 |
| --- | --- |
| `--video-mode auto`（默认） | 服务能找到 FFmpeg 和 FFprobe、源文件大于 2 MiB 且时长超过一段时，按需分段。其余走整文件下载。2 MiB 仅用于选择模式 |
| `--video-mode segments` | 对时长超过一段的 MP4 启用分段。缺少上述工具时启动报错，适合需要明确启用分段的部署 |
| `--video-mode file` | 保留整文件兼容路径，下载完再播，不做转码 |
| `--video-seconds 4` | 每段默认 4 秒，可设 2 到 30 的整数。短段可缩短首次等待，长段减少交接次数 |

### 播放与缓存

- 页面和片源必须同源。每页可登记 8 条不同的视频路径。`<video src>` 自动登记。模板或动态换片的备用地址可在原页面声明 `<link rel="preload" as="video" href="videos/alternate.mp4">`，声明本身不会下载整片。只提供原始 MP4、HTTP Range、HLS、直播或网页播放器的站点需要另外实现下方接口。
- `GetOnURLLoaded` 只通知页面就绪。可见播放器单独取片，`preload="none"` 延迟到首次播放或定位。分段模式先下载当前段，交给原生播放器打开。播放期间只预取下一段，另一个可见的原生控件在当前画面后方准备解码。单段交接不会重复发送 `loaded`、`play` 或 `ended`。`loop` 循环整片。
- 时间轴使用整片毫秒。拖动内置进度条时预览时间，松开后直接取目标段，保留暂停或播放状态。浅色轨道表示当前位置后连续缓存的范围。下一段尚未就绪时显示缓冲提示，发送 `waiting`，就绪后发送 `canplay`。网速、转码和播放器交接都可能产生等待，不保证音画无缝。
- `IsStreaming()` 表示已经协商分段。`GetBufferedUntil()` 返回当前位置之后连续可用的末端毫秒数。`GetDownloadProgress()` 在分段模式下表示已获取的片段比例，含不连续的片段和当前段的传输进度，整文件模式按字节计。首段解码器打开后即可收到 `loaded`。发生错误时查看 `GetLastError()`。
- `$profile:DZWebView` 中的 `video_*.mp4` 和 `video_*.json` 独立于页面快照。仅在文件写完且原生播放器成功打开后更新索引。重开或重启时按完整 URL 和版本复用已保存的片段。切换片源版本或分段策略后使用新索引，旧文件等播放器释放后清理。未下载的段不占客户端磁盘，完整看完后缓存也可能接近整片大小。
- 站点不可用时，重新打开有完整页面快照的面板可播放本地已有的片段，不能越过缓存缺口继续联网取片。播放请求遇到缺段会报告错误。恢复网络后重新 `LoadURL`。正在显示的同一页面刷新失败会保留当前界面。
- 已取消原来的 64 MiB 整片限制。分段协议只传整片时长、段号和段内偏移，不用整数表示源文件总字节数。时间轴使用 Enforce 正整数毫秒。整文件协议的 `Bytes` 和偏移为 Enforce 正整数，最大 2,147,483,647 字节，更大的文件需使用分段模式。

### 供自建后端实现的协议

1. 版本清单 `Files` 中登记 MP4 路径。示例服务首访时流式计算 SHA-256，分段版本包含分段策略，源内容或分段时长改变时客户端会重新协商。保留原查询参数，并转发 `__dzw_manifest`、`__dzw_v`、`__dzw_stream`、`__dzw_part`、`__dzw_offset`。
2. 首次请求 `videos/intro.mp4.dzw.json?__dzw_v=<版本>&__dzw_offset=0&__dzw_stream=1`。分段模式返回 `{"Version":2,"Revision":"<版本>","Duration":80000,"SegmentMs":4000}`，时间单位均为毫秒。整文件模式直接返回下述 V1 首块。旧客户端不带 `__dzw_stream` 时仍用 V1。
3. 分段请求在同一接口传 `__dzw_v=<版本>&__dzw_offset=0&__dzw_part=14`，段号从 0 开始。第 14 段覆盖 56 到 60 秒，跳转到 57.5 秒时定位到段内 1.5 秒。每段都是从头可独立解码的 MP4。示例服务按需转为 H.264 yuv420p 和可选的 AAC，最多同时执行两个编码任务，在内存保留最近八段，临时文件写在服务目录。
4. 每个数据块返回 `Version`、`Revision`、`Bytes`、`Offset` 和 `Words`。V2 还返回 `Part`，`Bytes` 指该段长度。V1 指完整 MP4 长度。`Offset` 从 0 开始，每次增加 131072，最后一块可较短。128 KiB 是一次请求的二进制载荷，与可播放片段长度无关。`Words` 为小端有符号 32 位整数数组，末尾不足四字节补零，首块需有 MP4 的 `ftyp` 标识。JSON 传输存在额外带宽开销。
5. 版本与清单不一致时服务返回 HTTP 409，客户端重新加载页面后再请求新版本。无效段号或偏移返回 416。整文件超出协议整数范围返回 413。

## 图片接口与限制

DayZ 1.30 诊断客户端的 `RestContext.FILE` 在本机实验中收到 HTTP 200 后未写出文件，原生 `ImageWidget` 也无法直接打开测试 PNG。示例后端先把常见图片转换成 DXT1 或 DXT5 PAA，再通过文本 GET 传输。页面作者仍写原始文件名。

- `<img src="images/badge.png?v=2">` 会请求 `images/badge.png.dzw.json?v=2`。原生 `.paa` 也要有相应的 `.paa.dzw.json`。可以直接使用示例服务，或用 `texture.py` 的 `transport(path, modified_ns, size)` 生成相同的 JSON 字节，按上述文件名部署到静态站点。普通图床仅返回原图时无法加载。
- 响应字段名区分大小写。`Version` 为 1，`Bytes` 是原始 PAA 字节数，`Width`、`Height` 为转换前的宽高，已有 PAA 可传 0。`Words` 为原始字节按小端顺序每四字节分组得到的有符号 32 位整数数组，末组不足四字节时补零。转换会增加传输体积，建议优先裁剪和缩小图片。
- 客户端分批写入 PAA，每批至多 4096 个整数。客户端生成本地文件名。清单模式复用已提交的纹理，普通 HTML 模式使用 `$profile:DZWebView\page_N_ca.paa` 并在释放时清理。图片数据须来自可信服务。
- 每份 HTML、CSS、动作 JSON 上限为 1 MiB。添加外链时已收集的样式块及样式或动作链接总数须少于 48。每页最多 48 个不同图片地址，每个图片 JSON 最多 6 MiB，单张 PAA 最多 2 MiB，每页 PAA 合计最多 8 MiB。
- 示例服务支持 PNG、JPEG、WebP 及已有的 DXT1/DXT5 PAA。转换时源图最多 16 兆像素，纹理以 2 的幂次尺寸保存，最长边不超过 2048，基础层不超过 1024 × 1024 个像素。透明图使用 DXT5。
- 示例使用本地 HTTP 和模拟路线数据，未覆盖公网 TLS、登录会话、多人服鉴权或签名联机。远程页面只支持本手册列出的 HTML、CSS 和动作，无法作为通用网页浏览器使用。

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

# 排错与开发边界

## 页面没有出现时

先区分脚本编译、资源加载、标记解析和画面输出四个阶段。脚本编译错误发生在创建 WebView 之前。`GetLastError()` 只能报告组件实际记录的错误。载入失败时应立刻打印错误，避免下一次调用清掉信息。

```cpp
if (!m_WebView.LoadFile("FieldPanel/gui/pages/duty/index.html"))
{
    Print("[FieldPanel] " + m_WebView.GetLastError());
    return;
}
m_WebView.Refresh();
float width, height;
m_WebView.GetRoot().GetScreenSize(width, height);
Print(string.Format("[FieldPanel] viewport %1 x %2", width, height));
```

| 症状或原始错误片段 | 常见原因及操作 |
| --- | --- |
| `Can't compile "Game" script module` | 看第一条带路径和行号的 SCRIPT 错误。核心在 3_Game，菜单在 5_Mission。确认仅加载一份核心、依赖顺序正确，Enforce 代码未混入 JavaScript 语法 |
| `Cannot read` | 检查 PBO 前缀与虚拟路径，确认打包器保留 .html 和 .css 文件。若报错路径指向样式表，检查 href 是否从页面目录算起 |
| `HTML line ... Unexpected`、`Missing </...>`、`Unclosed` | 按行找多余闭标签、未闭合属性引号和嵌套错误。文本中的小于号写为实体。style、template 和 title 精确写小写结束标签 |
| `Duplicate id`、`Missing or duplicate template id` | 保证文档 ID 和模板名均唯一。循环项的 ID、label 的 for 都应包含 `$index`。追加片段不能复用旧节点的 ID |
| `Malformed {{key}} binding` | 键为空或缺少结束花括号。显示空白但没报错时，检查 `SetData` 是否拼出了相同的完整键 |
| `Expected a named action with at most one string argument` | 优先改用 data-action 和 data-value。onclick 仅接受动作名、空括号或单个字符串实参 |
| `Page resources must be declared outside the fragment` | 把 style、template 等资源放回主页面。只替换容器的内容 |
| `Expected a container`、`Invalid repeat count or template` | 先完成页面加载，再按裸 ID 查容器和模板。检查 count 非负，容器不能是 input、img、item-preview、player-preview、dayz-map、canvas、video、br、hr |
| `Canvas width and height must be positive integers` | HTML 属性用 `width="600" height="240"`。单位、百分比和 auto 写在 CSS 里，canvas 标签内留空 |
| `GetVideo` 返回 null | 升级核心和 PBO，检查视频 ID 与页面加载结果。视频标签要闭合且内容为空，宽高属性写正整数。控件资源为 `gui/video.layout` 和 `gui/video-seek.layout` |
| 视频停在封面、时长为零 | `preload="none"` 要先点播放或调用 `Play()`。查看 `player.GetLastError()`。核对 PBO 内是否有 MP4、用户档案可否写入，优先用 H.264 yuv420p 的片源 |
| 远程页面能打开但视频无法播放 | 检查同源 `.mp4` 清单、`.mp4.dzw.json` 和完整查询参数。更新服务时包含 `dzw_video.py`。换源时在 HTML 中先声明目标视频。HTTP 409 需要重新打开页面，413 表示整文件协议超出整数范围 |
| 大视频还要下载完才播 | 确认核心提供 `IsStreaming()`，服务进程的 PATH 能找到 FFmpeg、FFprobe，并转发 `__dzw_stream`、`__dzw_part`、`__dzw_offset`。默认自动分段要求源文件大于 2 MiB 且时长超过一段。用 `--video-mode segments` 明确启用，首包应为 Version 2 |
| 播放到某个时间停顿或离线报缺段 | `GetBufferedUntil()` 返回连续缓存末端。检查转码耗时、服务目录写权限、网速和站点日志。未下载的片段无法离线播放。恢复网络后重新加载页面 |
| `Invalid dayz-map attribute` | `data-center` 用空格分隔的 X Z 或 X Y Z，`data-scale` 为大于 0 且不超过 1 的小数，`data-interactive` 用 true 或 false。标签内部留空 |
| `item-preview is only available in local documents` 或 `player-preview is only available in local documents` | 将预览放在 `LoadFile` 或 `LoadHTML` 加载的本地页。`LoadURL` 的片段和模板展开也受同样限制，远程页可使用图片 |
| `Stylesheet links require LoadFile` | 字符串页面使用内嵌样式。LoadFile 接受本地样式表，LoadURL 接受同源样式表 |
| `CSS: Invalid selector`、`CSS: Unsupported rule` | 移除未实现的伪类、浏览器专用 at 规则、普通 CSS 嵌套。一个无效分组可以导致整份页面解析失败 |
| `CSS: Invalid declaration`、`Missing value for` | 每条声明写完属性和值，检查括号、引号与花括号。SetStyle 只传声明列表，SetStyleProperty 仅传一条属性 |
| `Invalid or undeclared image`、`Cannot load image` | 检查 PAA 或图集是否存在。远程页支持 set: 图集和同源图片，动态换图需要在加载阶段预先声明对应资源 |
| `REST timeout`、`REST error`、`Empty HTTP response` | 先分清 LoadURL 的立即失败和异步失败。完成回调读取 reason。换页或主动取消后原回调不会继续执行 |
| 加载停在骨架屏，或刷新仍为旧内容 | 查看 `IsLoading()`、完成回调的 `reason` 和访问日志。HTML、样式表、JSON、图片全部就绪后才会切换 |
| 重开或重启后仍全量下载 | 确认核心包含 DZWPageCache，服务已重启且保留查询参数。直接请求入口加 `__dzw_manifest=1` 应返回 DZWCache 为 1 的 JSON。检查客户端 profile、完整 URL、索引和资源文件是否保持不变 |
| `Invalid DZWebView manifest` 或 `Missing resource revision` | 检查清单是否包含入口与所有引用的源文件，使用相对站点根的键、64 个小写十六进制字符的版本。图片键使用原图路径 |
| 页面恢复了旧内容 | 查游戏日志中的 `Using previous complete page`。确认站点可达、版本和依赖发布完整后重新 LoadURL。仅调用 Refresh 不会请求清单 |
| `Invalid texture transport` 或图片请求 404 | 确认图片路径依据对应 HTML 或 CSS 的目录解析，并且服务器提供 `.dzw.json` 响应，详见 远程页面 |
| `Invalid step` | 按从 0 开始的步骤序号核对 op、目标 ID、开关值和 emit 位置 |
| 加载成功但看不到页面 | 检查菜单内持有的 ref、宿主实际宽高、视口和祖先可见性、hidden、display、关闭的 details、opacity 和 scale。页面解析成功不保证外层菜单可见 |
| 上一页还在 | 解析失败会保留旧页面。记录新页面加载的返回值。换页时重新执行 Repeat，并恢复需要的输入状态 |

## 内容和交互异常时

| 现象 | 优先检查 |
| --- | --- |
| 菜单被列表截断，调大 `z-index` 仍无效 | 需要越过父级裁剪时用 `position: fixed`。检查最终命中的媒体查询、祖先的显隐和宿主范围。列表行回收后浮层也会释放，常驻菜单放在行外 |
| `MoveLayer` 返回 false 或 `PlaceLayerAt` 无效 | 核对实际加载的核心是否提供接口。传裸 ID，先显示固定浮层。锚点和浮层须同时可见。仅修改 `position: absolute` 的层级不会使其成为固定浮层 |
| 提示位置偏移、贴边或恢复 CSS 后仍不动 | `MoveLayer` 接受相对 WebView 左上角的物理像素，屏幕坐标应减去 `GetRoot().GetScreenPos` 的结果。默认约束在视口内，取消手动定位用 `ResetLayerPosition`。`PlaceLayerAt` 不会持续跟踪锚点 |
| 置顶没有越过对话框，或原生地图盖住提示 | `BringLayerToFront` 只在相同非负层级内置顶。让提示成为独立固定浮层，使用 `var(--dzw-layer-tooltip)`。避免三个带原生预览的窗口互相遮挡。不要直接改原生 `SetSort` |
| 能查到 ID，GetWidgetById 却为空 | QueryIDs 查询文档。先检查是否隐藏，展开外层 details，再用 ScrollIntoView。普通更新后需要立即测量时调用 Refresh，避免缓存旧页面 Widget |
| 地图空白或 `GetMapWidget` 返回 null | 在已加载世界的游戏客户端中查看，核对核心 PBO 内 `gui/map.layout` 和地图内容区尺寸。等待远程加载成功，窗口化列表先滚入视口。`GetWidgetById` 取得的是外层 Frame |
| 地图刚显示时投影偏移，或中文标记显示方框 | 确认客户端只加载一份最新核心。初始化视野用 `SetMapView`，等待原生控件按内容区大小更新投影后再读取屏幕坐标。中文标记使用 `AddMapMarker` 和 `ClearMapMarkers`，直接调用原生 `AddUserMark` 会使用游戏地图字体 |
| `GetCanvas` 返回 null 或图表不见了 | 检查标签和裸 ID，先完成页面加载或模板展开。换页、替换节点后重新获取画布并绘制。颜色使用包含 Alpha 的 ARGB。远程图片需事先声明 |
| 圆变成椭圆或画布点击坐标不准 | CSS 内容区与 HTML 宽高保持相同比例，或用 `width:100%;height:auto`。直接使用 `e.CanvasPosition` 的前两项。不要重复除以缩放值。精确选点时避免旋转画布或祖先 |
| 圆弧或折线有锯齿 | 新版核心默认平滑几何图形。进度环可先用 `DrawCircle` 画底轨，再用一次 `DrawArc` 画进度。折线用 `DrawPolygon(points, width, color, false)` 一次提交。若图形来自 `DrawImage`，检查图片本身及缩放比例 |
| 画布刷新越来越慢 | 重画整张图前调用 `Clear()`，只增量追加新点时定期清理历史。连续图形之间穿插文字、图片会增加原生层数 |
| 地图不能选点，或中心和缩放读数没变 | 检查 `disabled`、`data-interactive`、遮挡层和 `pointer-events`。把动作绑在地图本身，用鼠标单击，检查 `e.HasMapPosition`。用原生 `GetMapPos()` 和 `GetScale()` 读取当前视野 |
| 预览方法未定义或脚本重复定义 | 确认只加载一份含预览的 `DZWebView.pbo`，移除旧 `DZWebViewItemPreview.pbo` 及其依赖名。`RefreshPlayerPreview` 和 `GetPlayerPreviewWidget` 仅在客户端编译 |
| `SetItemPreview` 返回 true 但没有模型 | 检查游戏中是否加载对应物品 Mod，参数应为可创建的类名。`data-item="{{kind}}"` 不会绑定属性。检查核心中的 `gui/item.layout` 和内容区尺寸 |
| `GetPlayerPreviewWidget` 返回 null | 检查 `gui/player.layout`、角色是否已创建、节点与宿主是否可见。指定角色离开后可用 `SetAttribute(id, "data-player", "self")` 切回本机。列表项滚入后重新获取 |
| 角色无法旋转或缩放 | 在 `player-preview` 上写 `data-interactive="true"`，检查模型是否已显示、是否禁用、是否有上层控件遮挡或 `pointer-events: none`。物品模型的朝向由脚本设置 |
| 按钮没有响应 | HTML 动作名和 RegisterAction 的字符串应完全相同。确认回调对象仍存活、没有被同名注册覆盖。检查 disabled、pointer-events、遮挡和视图显示状态。Click 返回 true 也可能是禁用节点消费了激活 |
| 提交按钮点击后没进 onsubmit | 在 form 上注册 onsubmit，按钮写 type=submit 且移除显式 click。普通按钮加 type=button。GetFormValues 需要 input 的 name，按表单 ID 和 name 查 |
| 选中样式和数据不一致 | `[checked]` 读初始标记，`:checked` 读当前状态。API 赋值不自动触发 change，控制器要同步更新派生数据 |
| 微软雅黑没有生效 | 确认两端加载了同版 `DZFonts.pbo` 和新版 `DZWebView.pbo`。检查核心的 `gui/yahei/text.layout`、`input.layout` 与字体包的 `gui/fonts/dz_ms_yahei.fnt`、`.edds`。单独声明 `font-family: "Microsoft YaHei", sans-serif;`，把通用字体放在末尾。检查子级是否覆盖了继承值，画布和地图标记另用原生字体。 |
| 中文不显示、底部被裁或省略失效 | 检查 UTF-8 和字体资源。避免写死小于文字行高、内边距、边框总和的高度。逐层核对 overflow 和可用宽度。单行省略同时需要 nowrap、裁剪和 text-overflow |
| 圆角图片露出直角 | 父级不会把整棵子树裁成圆角。给贴边的本地 img 对应圆角，或加内边距。图集不能按本地图片那样切条 |
| 动效不动或反复跳回开头 | 核对动画名、有效时长、选择器、目标是否能插值。只在状态改变时更新类，避免每帧重建元素。检查视口是否隐藏。重播时先移除动画名并同步刷新一次 |
| 浏览器预览正常，DayZ 没有效果 | 先查 CSS 支持表和路径规则。浏览器不会运行 Enforce 逻辑，组件也不会执行浏览器脚本。中文字体、控件尺寸、混排、透明叠加和裁剪可能存在差异 |

## 范围与诊断约定

开发时优先选择本地可信模板，玩家输入作为文字或控件值传入。界面展示和点击不能替代服务端对物资、金钱或权限的判断。没有浏览器开发者工具、JavaScript 注入、Cookie 管理 API、任意网页导航、流媒体播放器、iframe、WebGL 或任意图床原图解码接口。

如开发者要求进行游戏诊断，客户端分辨率统一为 **1920×1080**，用游戏内 `GetScreenSize()` 区分实际客户端尺寸和宿主控件尺寸。响应式检查仅调整宿主。使用离线任务、游戏日志、窗口内录与截图。SDK 中的 `tools/diagnostic` 服务于原演示和组件诊断，不会自动加载 FieldPanel 示例。具体已覆盖和未覆盖的项目见 SDK 根 README。

# FieldPanel

## FieldPanel/$PBOPREFIX$

```
FieldPanel
```

## FieldPanel/config.cpp

```cpp
class CfgPatches
{
    class FieldPanel
    {
        units[] = {};
        weapons[] = {};
        requiredVersion = 0.1;
        requiredAddons[] = {"DZWebView"};
    };
};

class CfgMods
{
    class FieldPanel
    {
        dir = "FieldPanel";
        name = "Field Panel";
        type = "mod";
        dependencies[] = {"Game", "World", "Mission"};
        class defs
        {
            class missionScriptModule
            {
                value = "";
                files[] = {"FieldPanel/Scripts/5_Mission"};
            };
        };
    };
};
```

## FieldPanel/gui/layouts/webview.layout

```layout
FrameWidgetClass FieldPanelRoot {
 clipchildren 1
 position 0 0
 size 1 1
 hexactpos 0
 vexactpos 0
 hexactsize 0
 vexactsize 0
 priority 50
 {
  FrameWidgetClass FieldHost {
   position 0 0
   size 0.92 0.9
   halign center_ref
   valign center_ref
   hexactpos 0
   vexactpos 0
   hexactsize 0
   vexactsize 0
  }
 }
}
```

## FieldPanel/gui/pages/duty/index.html

```html
<!doctype html>
<html lang="zh-CN">
<head>
  <meta charset="utf-8">
  <title>值班登记</title>
  <link rel="stylesheet" href="../../shared/css/base.css">
  <link rel="stylesheet" href="../../shared/css/theme.css">
  <link rel="stylesheet" href="../../shared/css/components.css">
  <link rel="stylesheet" href="../../shared/css/animations.css">
  <link rel="stylesheet" href="style.css">
</head>
<body>
  <template id="shift-row">
    <div class="shift-row">
      <input type="checkbox" id="shift-$index" name="shift" value="$index" onchange="editDuty">
      <label for="shift-$index">{{shift.$index.name}}</label>
    </div>
  </template>

  <form id="schedule" class="card duty-page" onsubmit="submitDuty">
    <header class="duty-header">
      <h1>值班登记</h1>
      <button id="exit" class="btn" type="button" data-action="closePanel">关闭</button>
    </header>
    <label for="alias">呼号</label>
    <input id="alias" class="text-input" type="text" name="alias"
           placeholder="请输入呼号" maxlength="16" oninput="editDuty">
    <h2>可选班次</h2>
    <section id="shifts"></section>
    <p id="status">{{duty.status}}</p>
    <footer class="duty-footer">
      <button id="clear" class="btn" type="button" data-action="resetDuty">重置</button>
      <button id="save" class="btn btn-primary" type="submit">确认登记</button>
    </footer>
  </form>
</body>
</html>
```

## FieldPanel/gui/pages/duty/style.css

```css
.duty-page {
  width: 100%;
  max-width: 500px;
  margin: 0 auto;
}

.duty-header, .duty-footer, .shift-row {
  display: flex;
  align-items: center;
  gap: 12px;
}

.duty-header { justify-content: space-between; margin-bottom: 20px; }
.duty-footer { justify-content: flex-end; }
.duty-page h1 { font-size: var(--font-title); }
.duty-page h2 { font-size: var(--font-body); margin: 18px 0 var(--spacing-small); }
#alias { display: block; width: 100%; margin-top: 6px; }
#shifts { max-height: 160px; overflow-y: auto; }
.shift-row { padding: var(--spacing-small) 0; }
.shift-row input:checked + label, #status { color: var(--color-accent); }
#status { margin: 18px 0; }

@media (max-width: 420px) {
  body { padding: 0; }
  .duty-page { padding: 14px; }
  .duty-page h1 { font-size: 22px; }
}
```

## FieldPanel/gui/shared/css/animations.css

```css
.btn {
  transition: background-color 150ms ease-out;
}

.text-input {
  transition: border-color 150ms ease-out;
}
```

## FieldPanel/gui/shared/css/base.css

```css
* {
  box-sizing: border-box;
  margin: 0;
}

body {
  padding: var(--spacing-medium);
  color: var(--color-text);
  font-size: var(--font-body);
  line-height: 1.5;
}
```

## FieldPanel/gui/shared/css/components.css

```css
.card {
  padding: var(--spacing-large);
  background: var(--color-panel);
  border: 1px solid var(--color-border);
  border-radius: var(--radius-large);
}

.btn, .text-input {
  color: var(--color-text);
  padding: 9px 14px;
  background: var(--color-control);
  border-radius: var(--radius-medium);
}

.btn:hover { background: var(--color-control-hover); }
.btn-primary { background: var(--color-primary); }
.btn-primary:hover { background: var(--color-primary-hover); }

.text-input { border: 1px solid var(--color-border); }
.text-input:focus { border-color: var(--color-accent); }
```

## FieldPanel/gui/shared/css/theme.css

```css
:root {
  --color-text: #eaf3ed;
  --color-accent: #83ecc2;
  --color-panel: #14232a;
  --color-border: #45606a;
  --color-control: #29404a;
  --color-control-hover: #3b5965;
  --color-primary: #176450;
  --color-primary-hover: #218368;

  --font-body: 18px;
  --font-title: 26px;
  --radius-medium: 8px;
  --radius-large: 16px;
  --spacing-small: 8px;
  --spacing-medium: 16px;
  --spacing-large: 24px;
}
```

## FieldPanel/Scripts/5_Mission/MissionGameplay.c

```cpp
modded class MissionGameplay
{
    override UIScriptedMenu CreateScriptedMenu(int id)
    {
        if (id != FieldPanelDutyMenu.MENU_ID)
            return super.CreateScriptedMenu(id);

        FieldPanelDutyMenu menu = new FieldPanelDutyMenu;
        menu.SetID(id);
        return menu;
    }

    // 从现有客户端入口调用一次，例如由当前 Mod 的按键处理器触发。
    void OpenFieldPanel()
    {
        if (!g_Game.IsHeadlessOrDedicatedServer() && !IsPaused() && !GetUIManager().GetMenu() && !GetUIManager().IsDialogVisible())
            GetUIManager().EnterScriptedMenu(FieldPanelDutyMenu.MENU_ID, null);
    }
}
```

## FieldPanel/Scripts/5_Mission/UI/Duty/FieldPanelDutyMenu.c

```cpp
class FieldPanelDutyMenu extends UIScriptedMenu
{
    static const int MENU_ID = 82370142;
    protected ref DZWebView m_WebView;

    override Widget Init()
    {
        layoutRoot = g_Game.GetWorkspace().CreateWidgets("FieldPanel/gui/layouts/webview.layout");
        m_WebView = new DZWebView(layoutRoot.FindAnyWidget("FieldHost"));
        ScriptCaller handler = ScriptCaller.Create(Handle);
        m_WebView.RegisterAction("closePanel", handler);
        m_WebView.RegisterAction("editDuty", handler);
        m_WebView.RegisterAction("submitDuty", handler);
        m_WebView.RegisterAction("resetDuty", handler);
        m_WebView.SetData("shift.0.name", "清晨  06:00–10:00");
        m_WebView.SetData("shift.1.name", "午后  14:00–18:00");
        m_WebView.SetData("shift.2.name", "夜间  22:00–02:00");
        m_WebView.SetData("duty.status", "填写呼号，至少选择一个班次。");

        if (!m_WebView.LoadFile("FieldPanel/gui/pages/duty/index.html") || !m_WebView.Repeat("shifts", "shift-row", 3))
        {
            string reason = m_WebView.GetLastError();
            Print("[FieldPanel] " + reason);
            m_WebView.SetData("page.error", reason);
            m_WebView.LoadHTML("<p>{{page.error}}</p><button type='button' data-action='closePanel'>关闭</button>");
        }
        return layoutRoot;
    }

    void Handle(DZWebEvent e)
    {
        if (e.Action == "closePanel")
        {
            Close();
            return;
        }

        if (e.Action == "resetDuty")
        {
            m_WebView.ResetForm("schedule");
            m_WebView.SetData("duty.status", "已重置，请重新填写。");
            m_WebView.Focus("alias");
            return;
        }

        array<string> shifts = m_WebView.GetFormValues("schedule", "shift");
        string count = shifts.Count().ToString();
        if (e.Action == "editDuty")
        {
            m_WebView.SetData("duty.status", "已选择 " + count + " 个班次。");
            return;
        }

        if (e.Action != "submitDuty")
            return;

        string callSign = m_WebView.GetValue("alias").Trim();
        if (callSign == "")
        {
            m_WebView.SetData("duty.status", "请填写呼号。");
            m_WebView.Focus("alias");
            return;
        }
        if (shifts.Count() == 0)
        {
            m_WebView.SetData("duty.status", "请至少选择一个班次。");
            m_WebView.Focus("shift-0");
            return;
        }

        // 仅展示确认信息。实际登记由业务层另行处理。
        m_WebView.SetData("duty.status", callSign + " 已确认 " + count + " 个班次。");
    }

    override void OnShow()
    {
        super.OnShow();
        g_Game.GetMission().AddActiveInputExcludes({"menu"});
        m_WebView.Refresh();
    }

    override void OnHide()
    {
        Mission mission = g_Game.GetMission();
        if (mission)
            mission.RemoveActiveInputExcludes({"menu"}, true);
        super.OnHide();
    }

    override bool OnKeyDown(Widget w, int x, int y, int key)
    {
        if (key == KeyCode.KC_ESCAPE)
        {
            Close();
            return true;
        }
        return super.OnKeyDown(w, x, y, key);
    }

    override void Cleanup()
    {
        m_WebView = null;
        super.Cleanup();
    }
}
```
