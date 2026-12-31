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
| 加载自己的页面 | `LoadFile` 读取带本地样式表的文件。小型弹窗用 `LoadHTML`。远程页面用 `LoadURL` 和 `GetOnURLLoaded`。配套服务支持[持久缓存与按文件更新](REMOTE.md#持久缓存和按文件更新)。保持页面 URL 稳定，重复调用 `LoadURL` 检查更新，`Refresh` 只重绘 |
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
