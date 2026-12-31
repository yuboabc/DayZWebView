# DZWebView 接入已有 Mod 与独立菜单示例

先按 [项目结构与命名规范](PROJECT_STRUCTURE.md) 确认业务 PBO 的根目录、页面目录和控制器。下列链接指向本技能内可直接改用的文件。

## 在现有 Mod 中增加面板

1. 在现有 `CfgPatches.requiredAddons[]` 中追加 `"DZWebView"`，保留其他依赖。核心注册在 3_Game。确认调用方的 `missionScriptModule.files[]` 已包含 `Scripts/5_Mission` 对应的 PBO 虚拟路径。参见 [config.cpp](../assets/FieldPanel/config.cpp)。
2. 复用已有的非零尺寸 FrameWidget，或创建 [gui/layouts/webview.layout](../assets/FieldPanel/gui/layouts/webview.layout)。本例的宿主名为 `FieldHost`。复用其他布局时使 `FindAnyWidget` 和实际控件名一致。
3. 将 [index.html](../assets/FieldPanel/gui/pages/duty/index.html) 和 [style.css](../assets/FieldPanel/gui/pages/duty/style.css) 放在同一个独立页面目录里。优先复用项目的公共样式，缺少时参考 [gui/shared/css/](../assets/FieldPanel/gui/shared/css/)。保留 HTML、CSS、layout、图片和子目录结构。
4. 将视图逻辑放进 [UI/Duty/FieldPanelDutyMenu.c](../assets/FieldPanel/Scripts/5_Mission/UI/Duty/FieldPanelDutyMenu.c) 对应的控制器。用成员 `ref DZWebView m_WebView` 持有实例。先注册动作与设置初始数据，再加载页面，成功后才调用 `Repeat` 等节点 API。普通更新只改变键值、类名或状态。
5. 将菜单注册和打开入口合并进 [MissionGameplay.c](../assets/FieldPanel/Scripts/5_Mission/MissionGameplay.c) 对应的脚本。宿主管理输入锁、光标、HUD 和菜单生命周期。清理菜单时释放视图引用。复用既有菜单时无需重复创建菜单 ID 或注册第二套按键。

在本例的 `Init()` 里，路径和操作次序如下。完整控制器还包含动作、数据、错误提示与清理代码。

```cpp
layoutRoot = g_Game.GetWorkspace().CreateWidgets("FieldPanel/gui/layouts/webview.layout");
m_WebView = new DZWebView(layoutRoot.FindAnyWidget("FieldHost"));
// 在这里完成 RegisterAction 和 SetData，具体内容见 FieldPanelDutyMenu.c。
if (!m_WebView.LoadFile("FieldPanel/gui/pages/duty/index.html") || !m_WebView.Repeat("shifts", "shift-row", 3))
    Print(m_WebView.GetLastError());
```

## 独立核心的图标

单独部署 `@DZWebView` 时，把 [DZWebView.pbo](../assets/DZWebView.pbo) 放进 `@DZWebView/Addons/`，把 [mod.cpp](../assets/mod.cpp) 放在 `@DZWebView/` 根目录，与 `Addons` 同级。`mod.cpp` 由 DayZ 在列出已加载模组时读取，不打入 PBO。普通与悬停图标、用于提示和详情的 `stringtable.csv` 已随核心打包。如果看到翻译键名，检查这两个文件是否来自同一版本。

如果只是给业务菜单添加 `"DZWebView"` 依赖，沿用原有的业务 `mod.cpp`。不要用核心的元数据覆盖业务模组的信息。随附的 PBO 未签名，启用签名校验时按目标服务器的发布流程处理。

## 按任务选接口

| 需求 | 使用方式 |
| --- | --- |
| 加载自己的页面 | `LoadFile` 读取带本地样式表的文件。独立弹窗同样按页面目录组织。`LoadHTML` 可用于极简错误提示。受控远程页面用 `LoadURL` 和 `GetOnURLLoaded`，见 [远程页面](REMOTE.md) |
| 修改中文和动态列表 | `SetData` 配合 `{{key}}`。普通叶子用 `SetText`。`<template>` 配合 `Repeat` 和 `$index`，片段替换用 `SetInnerHTML` |
| 查节点、改样式 | `QueryIDs(".item")` 返回 ID 数组。`SetClass("item0", "selected", true)` 只改一个类。`SetStyleProperty` 更新一个声明。需要读取原生外框时才用 `GetWidgetById` |
| 菜单、提示、遮罩、对话框 | [固定浮层示例](CSS.md#固定浮层)展示裁剪容器里的菜单。`position: fixed` 相对 WebView 视口，普通角标仍用 `absolute`。菜单显示后调用 `PlaceLayerAt("menu", "more")`。鼠标跟随先减去视口的屏幕坐标，见[浮层接口](API.md#浮层接口) |
| 响应点击 | `data-action="save"` 配合 `RegisterAction("save", ScriptCaller.Create(OnSave))`。读取 `e.Argument` 获取 data-value，`e.Value` 获取控件值 |
| 收集表单 | form 上写 `onsubmit="save"`，按钮写 `type="submit"`。`GetFormValues` 收集同名输入，`GetValue` 取单值。提交和校验由控制器完成 |
| 切换状态 | `SetVisible` 控制节点，`Show` 控制整张视图。`SetDisabled`、`SetOpen`、`SetChecked` 处理专有状态。`Focus`、`ScrollIntoView` 处理导航 |
| 播放动画 | CSS 定义 transition 或 animation，脚本用 `SetClass` 改状态。暂停用 animation-play-state，重播要先移除动画并 Refresh |
| 从现有工程改造 | 看完整 FieldPanel 文件和 SDK 的 `source/DZWebViewDemo`。`radio` 有搜索和列表，`checklist` 有表单，`route` 有地图和表格，`motion` 有动效和进度控制 |

**通用约定**　`QueryIDs("#ok")` 接受选择器，其他带节点 ID 的调用写 `"ok"`。模板名、ID、动作名、数据键要分别对齐。`GetElementById`、`SetHTML`、`ExecuteJavaScript`、`AddEventListener`、`AddClass`、`SetCSS` 都没有对应的同名方法。需要的操作从业务 API 章节选取。

## 接入固定浮层

检查目标项目实际加载的 `DZWebView.pbo` 版本。源码可查 `Scripts/3_Game/DZWLayer.c` 和 `DZWebView.c` 的四个浮层方法。仅有旧版核心时，不要直接写入它没有的调用。技能内的 [DZWebView.pbo](../assets/DZWebView.pbo) 已提供这些方法，部署时保证只加载一份核心。

同一视图中的弹窗可按[预设层级](CSS.md#预设层级)区分遮罩、窗口与提示。窗口被选中时用 `BringLayerToFront` 在同一非负层级内置顶。需要回到 CSS 坐标时对已显示的浮层调用 `ResetLayerPosition`。详见[原生控件的遮挡限制](RENDERING.md#浮层与原生控件的绘制顺序)。

## 使用苹方或微软雅黑

加载新版 `DZWebView.pbo` 和独立的 `DZFonts.pbo`。字体选择已内置在核心里。将 `font-family: "PingFang SC", "Microsoft YaHei", sans-serif;` 写入页面的 `body` 或目标选择器。子级自动继承，`initial` 恢复原字体。随技能提供的核心不含字体资源，未加载 DZFonts 时保留默认字体。详见 [CSS 字体注册](CSS.md#字体注册) 和 [DZFonts](https://steamcommunity.com/sharedfiles/filedetails/?id=3866425344)。

## 接入原生预览

先确认项目加载的核心有 `SetItemPreview` 和 `SetPlayerPreview`。两者都在[随附核心](../assets/DZWebView.pbo)内。升级独立扩展时移除 `DZWebViewItemPreview.pbo` 及其同名依赖，保留 `"DZWebView"` 和已有业务依赖。手动打包时保留核心的 `gui/item.layout` 和 `gui/player.layout`。

用 `LoadFile` 或 `LoadHTML` 加载[预览标签](HTML.md#物品与角色预览)，在页面就绪或 `Repeat` 成功后按 ID 调用[预览接口](API.md#原生预览接口)。清单可以只为选中项创建一个 `<item-preview>`，用 `SetItemPreview` 切换类名，另用 `SetData` 显示数量和耐久。`<player-preview>` 默认跟随本机角色重生。要求展示其他玩家时传入已有的 `DayZPlayer`，不能用字符串 ID 代替。角色控件由核心管理，隐藏或换页后重新获取。

## 接入原生地图

先确认当前核心有 `SetMapView`。把空的 `<dayz-map id="routeMap" data-action="pickRally"></dayz-map>` 放在面板中，给它明确的宽高。注册选点回调后，检查 `e.HasMapPosition`，用 `e.MapPosition` 取得世界坐标。远程页在加载成功后添加标记。详见[原生地图示例](HTML.md#原生地图)和[接口说明](API.md#原生地图接口)。

## 使用画布

确认项目的核心提供 `GetCanvas`。页面里放 `<canvas id="chart" width="600" height="240"></canvas>`，用 CSS 控制显示尺寸。加载成功后调用 `DZWebCanvas chart = m_WebView.GetCanvas("chart");`。绘图接口查 `api.json` 中的 `canvas.methods`，示例见[画布与点击坐标](HTML.md#画布与点击坐标)。同一节点会保留绘图指令。换页、替换节点后重新取得画布并绘制。

## 播放短片

先确认核心有 `GetVideo`，手动打包保留 `gui/video.layout` 和 `gui/video-seek.layout`。本地片源放在页面 `videos/` 下并打入业务 PBO。远程片源使用配套服务的同源清单和分块接口。用 `GetOnEvent()` 接收 `loaded`、`play`、`ended`、`error` 等事件，页面加载成功后再绑定。分段播放需要同时部署 `serve.py`、`dzw_video.py`、`texture.py`，在服务端 PATH 提供带 libx264 的 FFmpeg 和 FFprobe。`IsStreaming()` 查询模式，`GetBufferedUntil()` 查询连续缓冲末端。未启用分段时下载完整 MP4 后交给原生播放器。需要无声播放时使用不带音轨的视频。

## 远程面板

核对所用版本。外链与图片需要 `DZWRemoteResources`，自动骨架屏需要 `DZWLoading`，跨重启缓存和增量更新还需要 `DZWPageCache` 与服务端清单。需要远程资源时使用配套核心，确保只加载一份。用独立视图加载宿主指定的可信地址。入口示例、同源 CSS、纹理响应和动作协议见 [远程页面](REMOTE.md)。按项目实际 URL 配置，`127.0.0.1` 只适用于同机调试。

每次需要检查服务端资源更新时，用稳定的入口地址重新调用 `LoadURL`。新服务会先返回 `__dzw_manifest=1` 清单，客户端只下载新增、修改或本地缺失的文件。回调 `success=true` 也可能表示旧缓存已恢复，不能据此认定业务数据已更新。保留服务端状态请求，避免把玩家数据或凭据放入缓存。详见[持久缓存和按文件更新](REMOTE.md#持久缓存和按文件更新)。

## 使用完整 FieldPanel 示例

[FieldPanel 目录](../assets/FieldPanel/) 可作为独立 PBO 的源目录，前缀为 `FieldPanel`。加载核心及示例后，在现有客户端 `MissionGameplay` 的按键处理或入口中调用一次 `OpenFieldPanel();`。如果从其他 5_Mission 控制器调用，可使用下方写法。

```cpp
void ShowDutyPanel()
{
    MissionGameplay mission = MissionGameplay.Cast(g_Game.GetMission());
    if (mission)
        mission.OpenFieldPanel();
}
```

示例使用菜单 ID `82370142`，不绑定新快捷键。有其他菜单或对话框时不会叠加打开。改用于自己的 Mod 时同步更换 PBO 前缀、类名、页面名、动作与菜单 ID，沿用已有菜单时保留该菜单自己的注册和生命周期。

| 页面约定 | 控制器行为 |
| --- | --- |
| `shift-row`、`shifts`、`shift-0` 至 `shift-2` | `Repeat("shifts", "shift-row", 3)` 生成行，数据键为 `shift.0.name` 至 `shift.2.name` |
| `alias` 和同名 input 组 `shift` | `GetValue("alias")` 取呼号，`GetFormValues("schedule", "shift")` 取选中班次的字符串序号 |
| `editDuty`、`submitDuty`、`resetDuty`、`closePanel` | 共用 `Handle(DZWebEvent e)`，分别处理编辑、提交、重置、关闭 |
| `{{duty.status}}` | `SetData("duty.status", text)` 更新提示。出现加载错误时通过 `page.error` 展示原因 |

本例只在当前菜单中演示交互，无联网或存档。技能内的目录版本尚未单独进行诊断客户端实测。需要实机诊断时按技能入口的 1920×1080 约定执行。
