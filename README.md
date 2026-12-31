# DZWebView

[Steam 创意工坊 · 1.4.0](https://steamcommunity.com/sharedfiles/filedetails/?id=3861626672) · [可选字体包 DZFonts](https://steamcommunity.com/sharedfiles/filedetails/?id=3866425344) · [应用示例 DayZHandbook](https://steamcommunity.com/sharedfiles/filedetails/?id=3866425360)

**DayZ 的半 WebView 实现。** 用 HTML 写菜单结构，用 CSS 控制布局与动效，用 DayZ 的 Enforce Script 处理数据和交互。

[快速体验](#快速体验) · [字体注册](docs/CSS.md#字体注册) · [开发文档](docs/README.md) · [让 AI 查文档](#让-ai-查文档) · [安装技能](#安装-dayz-ui-panel-技能) · [每日签到](source/DailyCheckIn/README.md) · [资源缓存](#远程资源缓存) · [构建](#从源码构建)

![DayZ 游戏内录屏，切换山野路书、确认路线并展示远程加载骨架屏](docs/media/remote-preview.webp)

*DayZ 1.30 诊断客户端实录。动图裁剪了游戏窗口并缩短了等待时间。* [完整 1920×1080 录屏](docs/media/remote-1080p.mp4) · [加载过程分解图](docs/media/remote-stages.png)

## 为什么叫半 WebView

DZWebView 在游戏内自行解析 HTML 和 CSS，计算元素尺寸与位置，再用原生 Widget 和 Canvas 绘制。它没有内嵌 Chromium、JavaScript 解释器或浏览器 DOM。页面按钮通过命名动作调用你在 Mod 中注册的 Enforce Script 回调。

| 你想做的事 | 当前实现 |
| --- | --- |
| 设计中文面板 | 支持 UTF-8 文本、Flex、Grid、表格、媒体查询、滚动、渐变、圆角和阴影等[样式子集](docs/CSS.md) |
| 预览物品和角色 | 在本地页面嵌入 [DayZ 原生预览](docs/HTML.md#物品与角色预览)，显示物品模型、玩家装备和手持物，支持拖动角色旋转和滚轮缩放 |
| 显示世界地图 | 在本地或远程页面嵌入 [DayZ 原生地图](docs/HTML.md#原生地图)，支持平移、缩放、添加标记和点击选点 |
| 绘制图表和路线 | 在 [画布](docs/HTML.md#画布与点击坐标) 上用 Enforce 绘制图形、曲线、中文文字和图片，支持点击选点 |
| 在面板里播放视频 | 用 [视频组件](docs/HTML.md#视频播放) 播放 PBO、本地档案或[同源远程服务](docs/REMOTE.md#远程视频)里的 MP4。支持远程边下边播、按需跳转、缓存、海报、播放栏、循环和游戏内全屏 |
| 更新动态列表与表单 | 用 `{{key}}` 绑定文本，`template` 和 `Repeat` 展开列表，`RegisterAction` 处理[按钮与表单事件](docs/EVENTS.md) |
| 制作动效 | 支持过渡、关键帧、缩放、循环呼吸灯、贝塞尔与弹性曲线，详见[动画手册](docs/ANIMATION.md) |
| 更新界面而不重打 PBO | `LoadURL` 异步获取受信任站点的 HTML、同源 CSS、图片和 JSON 动作配置。首次加载显示骨架屏，刷新时保留原页面 |
| 打开普通网站或运行网页应用 | 只支持手册列出的 HTML/CSS 和动作。`<script>` 会导致解析失败，依赖 JS、网页框架或 iframe 的页面无法直接运行 |

## 快速体验

仓库的 [runtime](runtime/) 已提供未签名 PBO。先根据需要选择插件，同一进程只加载一份 `DZWebView.pbo`。

| 目标 | 需要的文件 | 如何打开 |
| --- | --- | --- |
| 给自己的 Mod 加 UI | [DZWebView.pbo](runtime/@DZWebView/Addons/DZWebView.pbo) | 在自己的菜单创建视图，核心不会注册演示按键 |
| 使用苹方或微软雅黑 | 核心 + [DZFonts](https://steamcommunity.com/sharedfiles/filedetails/?id=3866425344) | 用 `font-family` 选择，未指定的页面保持原样 |
| 体验四张本地页面与远程路书 | 核心 + [DZWebViewDemo.pbo](runtime/@DZWebView/Addons/DZWebViewDemo.pbo) | 游戏内按 **Home**，按 **Esc** 退出 |
| 体验普通与高级签到 | 核心 + [DailyCheckIn.pbo](runtime/@DailyCheckIn/Addons/DailyCheckIn.pbo) | 客户端和专服都加载，连接后按 **左 Alt + J** |

### 本地演示

把 [runtime/@DZWebView](runtime/@DZWebView/) 复制到本地 Mod 目录，在 DayZ Launcher 中添加并启用。角色存活且清醒、其他菜单关闭时按 **Home**。可离线查看野外电台、行前清单、路线手册和动画演示。四张页面使用演示数据。只需要核心时移出 `DZWebViewDemo.pbo` 即可。

### 远程路书、视频与签到

在游戏客户端所在电脑上，从仓库根目录运行以下命令。使用 Python 3.10+，路书的 PNG、JPEG 和 WebP 转换需要 Pillow 12+。只看签到时可以跳过安装依赖。

```powershell
python -m pip install -r .\tools\remote\requirements.txt
python -B .\tools\remote\serve.py
```

一个服务同时提供路书、视频和签到页面。运行期间保持终端打开，按 Ctrl+C 停止。已有同一套服务占用 18647 时可直接复用。想观察骨架屏时，改用 `python -B .\tools\remote\serve.py --delay 2` 启动。

- **山野路书**　按 **Home → 远程路书**，选择“北岭瞭望塔”，勾选“夜间出发”，点击“确认路线”。修改[样式](tools/remote/gui/pages/expedition/style.css)或[动作](tools/remote/gui/pages/expedition/actions.json)后，在游戏内点击“刷新”。[查看本机页面](http://127.0.0.1:18647/gui/pages/expedition/index.html)
- **北岭路线预览**　从宿主调用 `m_WebView.LoadURL("http://127.0.0.1:18647/gui/pages/route-video/index.html");`。用服务参数 `--video-mode segments` 可在 6 秒示例上观察分段播放。参见[部署和试播](docs/REMOTE.md#部署和试播)。
- **每日签到**　按[部署说明](source/DailyCheckIn/README.md)加载客户端和专服插件。按 **左 Alt + J** 打开月历，切换普通和高级奖励。资格、日期、物品发放和月度记录由专服处理。**领取成功会实际发放物品并写入存档。** [查看本机页面](http://127.0.0.1:18647/gui/pages/daily-check-in/index.html)

> 浏览器只能预览静态页面。日历数据、动作和游戏内控件需要 DayZ 宿主。资源服务只监听 `127.0.0.1:18647`，每位玩家的回环地址都指向自己的电脑。正式部署请使用玩家能访问的可信站点，并更新专服的 `PageURL`。

图片由服务提供同源 `.dzw.json` 响应。例如页面写 `images/ridge.jpg`，组件请求 `images/ridge.jpg.dzw.json`。直接把原图放到普通静态站点还缺少此响应。可复制整个 [tools/remote](tools/remote/) 作为本机示例，详见[资源服务说明](tools/remote/README.md)与[远程协议](docs/REMOTE.md)。

### 远程资源缓存

将新版 `DZWebView.pbo` 和新版 Python 资源服务一起使用。现有菜单继续调用 `LoadURL(url)`。**关闭菜单或重启游戏后，同一客户端 profile 可以复用本地文件。** 每次打开或点示例中的“刷新”都会先检查服务端版本，只有新增、修改或本地缺失的资源才会下载。菜单保持打开时没有定时轮询。`Refresh()` 只重绘界面。

| 每日签到页面 | 实测 HTTP 请求 |
| --- | --- |
| 首次加载 | 24 次，含清单和 23 个资源 |
| 重新打开或重启游戏，内容未变 | 1 次，仅请求清单 |
| 只改 `actions.json` | 2 次，清单和更新后的 JSON |

网络不可用时，重新打开可读取上次完整缓存，原地刷新失败会保留当前界面。缓存位于客户端 `$profile:DZWebView`。只用于可信、公开的界面资源，URL 不应含有凭据。签到状态与奖励仍由专服处理。未实现清单协议的站点继续按原方式加载 HTML。详见[缓存与增量更新协议](docs/REMOTE.md#持久缓存和按文件更新)。

## 让 AI 查文档

| AI 能访问什么 | 交给它的内容 |
| --- | --- |
| 整个仓库 | 先读 [llms.txt](llms.txt) 和 [docs/README.md](docs/README.md)，新建面板再读[目录规范](docs/PROJECT_STRUCTURE.md)，按需加载相关章节 |
| 只能上传附件 | 上传 [DZWebView-AI.md](DZWebView-AI.md)。包含接入、API、HTML、CSS、事件、动画、远程协议、签到接入和完整的 FieldPanel 源码 |
| 要解决提示被裁剪、菜单定位或窗口置顶 | 读取[固定浮层](docs/CSS.md#固定浮层)、[浮层接口](docs/API.md#浮层接口)和[原生控件遮挡限制](docs/RENDERING.md#浮层与原生控件的绘制顺序)。使用带浮层接口的核心，如[技能随附的未签名 PBO](skills/dayz-ui-panel/assets/DZWebView.pbo) |
| 能用工具查找接口 | 用 [docs/api.json](docs/api.json) 的 `methods`、`canvas.methods`、`video.methods` 分别查视图、画布和视频方法，按[详细说明](docs/API.md)核对用途。`clientOnly: true` 表示仅在客户端使用。构造与析构见 `lifecycle`，不要调用 `internalHooks` |

**只给 AI 一个 GitHub 链接时**，在仓库中打开 [llms.txt](llms.txt)，点击 **Raw** 并复制完整地址。让 AI 以该地址所在目录为根，读取索引里的相对路径。开发已发布的旧版 Mod 时，先在 GitHub 切换到对应的标签或提交，再复制链接。无法访问仓库的 AI 可以直接使用单文件手册。

例如在仓库根目录查 `LoadURL` 的参数、返回值、用法和源码行号。

```powershell
$api = Get-Content -LiteralPath .\docs\api.json -Raw -Encoding UTF8 | ConvertFrom-Json
$api.methods | Where-Object name -eq 'LoadURL' | Format-List signature,parameters,description,example,line
```

`LoadURL` 返回 `true` 只表示开始加载。从磁盘恢复完整页面也会报告成功。完成结果从 `GetOnURLLoaded()` 接收，签名见 `urlCallback`。普通按钮事件使用 `DZWebEvent`，字段在 `event.fields`。项目已有旧版核心时，先核对[实际源码](source/DZWebView/Scripts/3_Game/DZWebView.c)。

**可直接复制给 AI 的提示词**

```text
请用 DZWebView 为我的 DayZ Mod 开发【面板名称和需求】。
先读 llms.txt、docs/START.md 和 docs/PROJECT_STRUCTURE.md。
如果只收到 DZWebView-AI.md，使用里面的相应章节和末尾的 FieldPanel 示例。
先确认 PBO 前缀、菜单入口、宿主控件、数据来源和现有业务回调。
有仓库时用 docs/api.json 的 methods 和 docs/API.md 核对接口，只有附件时查手册的 API 章节。
按 HTML、CSS、EVENTS 的范围实现，先报告不支持的属性或能力。
跨容器的菜单、提示与遮罩使用 position: fixed。用 PlaceLayerAt 贴靠按钮，用 MoveLayer 跟随鼠标，用 ResetLayerPosition 恢复样式位置，同级置顶用 BringLayerToFront。
使用 Enforce Script 处理交互，不写 JavaScript。远程页面额外遵循 REMOTE 章节。
需要原生物品或角色模型时查 HTML 和 API 的预览章节，仅在本地页面使用预览标签。
需要地图时查 HTML 的原生地图章节和 API 的原生地图接口，使用 <dayz-map> 和 Enforce 的标记与选点回调。
需要绘图时通过 GetCanvas 取得 DZWebCanvas，绘图方法查 api.json 的 canvas.methods。
需要播放 MP4 时查 HTML 的视频播放、API 的视频接口和 REMOTE 的远程视频章节，用 GetVideo 获取播放器。video.methods 的时间单位为毫秒。
请交付完整目录、HTML、CSS、布局、控制器、依赖和打开方式。
列出 ID、动作名、绑定键与脚本回调的对应关系，注明还需要接入的业务接口。
```

## 安装 dayz-ui-panel 技能

[dayz-ui-panel](skills/dayz-ui-panel/SKILL.md) 给 Codex 提供开发规范、接口参考、本地菜单模板、远程路书模板和核心 PBO。安装技能只影响 AI 的开发工作，DayZ 仍需要单独加载对应的 Mod。

**全局安装**　下载并解压完整仓库，在仓库根目录打开 PowerShell，执行一次[安装脚本](tools/Install-Skill.ps1)。

```powershell
.\tools\Install-Skill.ps1
```

默认复制到 `$CODEX_HOME/skills/dayz-ui-panel`。未设置 `CODEX_HOME` 时使用 `~/.codex/skills/dayz-ui-panel`。如果客户端从 `~/.agents/skills` 发现用户技能，或只想给某个项目启用，任选以下一种方式。

```powershell
# 安装到指定的用户技能目录
.\tools\Install-Skill.ps1 -SkillsRoot "$HOME\.agents\skills"

# 仅对指定项目安装，写入该项目的 .agents/skills/dayz-ui-panel
.\tools\Install-Skill.ps1 -ProjectRoot 'D:\MyDayZMod'
```

**手动安装**　也可直接复制整个 [skills/dayz-ui-panel](skills/dayz-ui-panel/) 到技能目录。确保 `dayz-ui-panel/SKILL.md` 直接存在，并保留 `agents/`、`references/` 和 `assets/`。脚本遇到同名目录会停止并保留旧版。升级前先把旧版备份到技能扫描目录之外。

重启 Codex 并打开新会话。可直接说“给我的 DayZ Mod 新建一个交易面板”，支持隐式调用的客户端会根据技能描述匹配。要明确指定技能，可以输入以下内容。

```text
$dayz-ui-panel 为我的 DayZ Mod 创建一个任务面板，使用本地 HTML 和 CSS，
按现有菜单规范接入，使用 Enforce Script 绑定任务列表和领取按钮。
```

## 在自己的 Mod 中接入

1. 在调用方已有的 `CfgPatches.requiredAddons[]` 中追加 `"DZWebView"`。保留其他依赖。
2. 在宿主布局中放一个有实际宽高的 `FrameWidgetClass`。菜单用成员 `ref DZWebView` 保持视图存活。
3. 先注册动作并写入初始数据，再调用 `LoadFile`、`LoadHTML` 或 `LoadURL`。菜单关闭时解除订阅并释放视图。

下面的文件片段演示一个按钮怎样更新中文文案。完整的菜单注册、布局、样式和清理可以直接参考 [FieldPanel](docs/examples/FieldPanel/)。

```html
<!-- Camp/gui/pages/notice/index.html -->
<link rel="stylesheet" href="style.css">
<section>
  <p>{{camp.status}}</p>
  <button type="button" id="accept" data-action="acknowledge">收到</button>
</section>
```

```css
/* Camp/gui/pages/notice/style.css */
section { padding: 20px; color: #f1f6ec; background: #10272b; border-radius: 12px; }
button { margin-top: 12px; padding: 8px 20px; background: #226459; }
button:disabled { opacity: .5; }
```

```cpp
// Camp 的 5_Mission 菜单类。创建宿主后调用 MountNotice(host)。
protected ref DZWebView m_WebView;

void MountNotice(Widget host)
{
    m_WebView = new DZWebView(host);
    m_WebView.RegisterAction("acknowledge", ScriptCaller.Create(OnAcknowledge));
    m_WebView.SetData("camp.status", "北岸渡口今天开放");
    if (!m_WebView.LoadFile("Camp/gui/pages/notice/index.html"))
        Print(m_WebView.GetLastError());
}

void OnAcknowledge(DZWebEvent e)
{
    m_WebView.SetData("camp.status", "已确认");
    m_WebView.SetDisabled(e.Id, true);
}
// 在菜单 Cleanup 中、释放宿主之前执行 m_WebView = null;
```

新面板的页面与私有样式放在 `gui/pages/<page>/`，共享样式和图片放在 `gui/shared/`，宿主布局放在 `gui/layouts/`，面板控制器放在 `Scripts/5_Mission/UI/<Panel>/`。详见[命名和目录规范](docs/PROJECT_STRUCTURE.md)。

### 在页面中使用微软雅黑

将 [DZFonts](https://steamcommunity.com/sharedfiles/filedetails/?id=3866425344) 与 `@DZWebView` 一起加载，联机时客户端与专服使用同版文件。字体选择已内置到核心，升级时移除旧的 `DCR_Fonts_WebView.pbo` 和 `DCR_Fonts.pbo`。业务面板保留 `"DZWebView"` 依赖。

```css
body { font-family: "Microsoft YaHei", sans-serif; }
.system-text { font-family: initial; }
```

只想改标题时，把 `body` 换成 `.title`。子元素会继承字体，未加载字体包时使用原版 Noto Sans CJK。也可写 `"微软雅黑"` 或 `YaHei`。详见 [CSS 字体选择](docs/CSS.md#微软雅黑)。

### 使用苹方和其他游戏字体

使用含 `dz_pingfang.fnt` 和 `dz_pingfang.edds` 的 DZFonts 包即可写 `font-family: "PingFang SC", "Microsoft YaHei", sans-serif;`。加载的字体包决定可用字库。已有的单字体包也可继续使用。

```css
@font-face {
  font-family: "Handbook Sans";
  src: url("/DZFonts/gui/fonts/dz_pingfang.fnt");
}
body, input { font-family: "Handbook Sans", "Microsoft YaHei", sans-serif; }
```

核心会识别 `DZFonts/gui/fonts/` 下的同名资源对，允许直接用文件名指定字体。其他模组的本地资源可在 `src` 里填写自己的 PBO 路径或相对路径。详见 [字体注册](docs/CSS.md#字体注册)。

### 在本地页面预览物品与角色

`LoadFile` 和 `LoadHTML` 加载的页面可以直接使用 `ItemPreviewWidget` 和 `PlayerPreviewWidget`。以下示例显示急救包和本机角色。按住鼠标左键横向拖动可旋转角色，滚轮可缩放。移除 `data-interactive` 即可关闭交互。

```html
<item-preview id="supply" data-item="FirstAidKit" width="128" height="128"></item-preview>
<player-preview id="survivor" data-player="self" data-interactive="true"
                width="270" height="480"></player-preview>
```

页面加载后，可以直接修改预览内容。下面的调用将物品换成绷带，并让角色转向 30 度。

```cpp
m_WebView.SetItemPreview("supply", "BandageDressing", 45);
m_WebView.SetAttribute("survivor", "data-yaw", "30");
```

`self` 会跟随本机角色重生。固定显示某个 `DayZPlayer` 用 `SetPlayerPreview`，立即刷新外观用 `RefreshPlayerPreview`，获取原生控件用 `GetPlayerPreviewWidget`。用法见[标签与属性](docs/HTML.md#物品与角色预览)和[脚本接口](docs/API.md#原生预览接口)。`LoadURL` 页面不接受这两个标签。

两种预览已合并到 `DZWebView.pbo`。从旧版升级时，移除独立的 `DZWebViewItemPreview.pbo` 和同名依赖，保留 `"DZWebView"` 及其他业务依赖。客户端和专服使用同一版核心。

### 在面板中嵌入世界地图

`<dayz-map>` 使用客户端当前世界的 `MapWidget`。本地和 `LoadURL` 页面都支持，省略中心时采用当前世界的默认中心。可以直接放进现有的 Flex 或 Grid 容器。

```html
<dayz-map id="routeMap" data-scale="0.33" data-action="pickRally"
          style="width:100%;height:360px"></dayz-map>
```

```cpp
// 在页面加载成功后设置视野并添加营地
m_WebView.SetMapView("routeMap", Vector(7500, 0, 7600), 0.20);
m_WebView.AddMapMarker("routeMap", Vector(7500, 0, 7600), "营地");
```

默认可拖动和滚轮缩放。注册 `pickRally` 后，鼠标选点时从 `e.MapPosition` 读取世界坐标。只需静态展示时加 `data-interactive="false"`。详见[点击选择集合点](docs/HTML.md#原生地图)和[地图接口](docs/API.md#原生地图接口)。

### 在面板中播放视频

把短片放在业务 PBO 的页面目录下，使用相对路径。加 `controls` 即可使用内置播放栏。

```html
<video id="briefing" src="videos/intro.mp4" width="1024" height="576"
       controls loop preload="none"></video>
```

```cpp
DZWebVideo player = m_WebView.GetVideo("briefing");
if (player)
{
    player.Seek(3000);
    player.Play();
}
```

使用配套[资源服务](tools/remote/)时，调用 `m_WebView.LoadURL("http://127.0.0.1:18647/gui/pages/route-video/index.html");` 可打开[北岭路线预览](tools/remote/gui/pages/route-video/)。示例包含一段 6 秒无声动画。

远程长视频支持**边下边播**。服务端安装 FFmpeg 和 FFprobe，客户端沿用同一个 `<video>`。默认 `auto` 对大于 2 MiB 且长于一段的 MP4 按需分段。首段就绪即播，后台预取下一段，拖动时直接取目标段。没有转码工具时采用整文件下载。要用上面的短片体验分段，在 `tools/remote` 目录运行 `python -B serve.py --port 18647 --video-mode segments`。详见[标签与控件](docs/HTML.md#视频播放)、[脚本 API](docs/API.md#视频接口)和[远程视频](docs/REMOTE.md#远程视频)。

### 在画布上绘制进度环

`<canvas>` 自带固定的逻辑坐标系。HTML 设置绘图宽高，CSS 控制实际显示尺寸。下面用一条圆弧和一行文字绘制 75% 的进度环。

```html
<canvas id="charge" width="160" height="160" style="width:120px;height:120px"></canvas>
```

```cpp
DZWebCanvas canvas = m_WebView.GetCanvas("charge");
if (canvas)
{
    canvas.Clear();
    canvas.DrawCircle(80, 80, 64, 10, 0xff263b45);
    canvas.DrawArc(80, 80, 64, -90, 180, 10, 0xff53dfbf);
    canvas.DrawText("75%", 56, 66, 24, 0xffffffff);
}
```

`LoadURL` 页面在加载成功后绘制。画布会随尺寸和透明度变化自动重绘。详见[可点击的在线人数图](docs/HTML.md#画布与点击坐标)、[画布接口](docs/API.md#画布接口)和[绘制开销](docs/RENDERING.md#画布的绘制顺序与开销)。

## 每日签到示例

[业务源码与服主配置](source/DailyCheckIn/README.md) · [远程页面](tools/remote/gui/pages/daily-check-in/) · [页面和回调对应表](docs/DAILY_CHECK_IN.md) · [服务端发奖](source/DailyCheckIn/Scripts/4_World/DCRCheckInService.c)

- 根据专服的本地年月生成日历，按月从头轮换奖励。普通和高级档当天分别领取，过期不能补签。
- 首次启动专服会生成 `$profile:DailyCheckIn\settings.json`。`PremiumUntil` 默认空，`Normal` 和 `Premium` 定义两档奖励。`PageURL` 是玩家可访问的完整页面地址。修改配置后重启专服。
- Web 服务只发送公开页面资源。签到数据通过 DayZ RPC 传递，专服校验后发放奖励。仓库不含真实名单、玩家存档、日志或签名私钥。

## 从源码构建

仅体验现有页面可直接使用 `runtime/`。重新构建时，在 Windows PowerShell 或 PowerShell 7 中进入仓库根目录。完整构建需要自行准备支持 `-pack` 的 PBOConsole 和同目录的 PBOLib.DLL。

```powershell
# 重新生成接口索引、单文件手册、文档包、资源服务包和 SDK
.\build.ps1 -SdkOnly

# 额外从 source 的三个插件生成运行用 PBO 与独立安装包
.\build.ps1 -PboConsole 'D:\DayZTools\PBOConsole.exe'
```

完整构建的输出在 `dist/`。`DZWebView.zip` 包含核心和演示，`DailyCheckIn.zip` 包含核心和签到。字体资源由独立的 [DZFonts 工坊条目](https://steamcommunity.com/sharedfiles/filedetails/?id=3866425344) 提供。两套一起用时保留一份核心。远程资源另见 `DZWebView-Remote.zip`。`DZWebView-Docs.zip` 包含手册、API 索引和 FieldPanel，`DZWebView-SDK.zip` 另附源码、工具、技能和运行文件。构建会更新仓库中的 `docs/api.json` 与 `DZWebView-AI.md`，保留 `runtime/` 下的预编译快照。

手动打包自己的字体资源时，保留 `gui/fonts` 下的 `.fnt` 和 `.edds`。核心需保留 `gui/yahei` 与 `gui/pingfang` 中用于文字和输入框的布局。其他插件分别以 [DZWebView](source/DZWebView/)、[DZWebViewDemo](source/DZWebViewDemo/) 和 [DailyCheckIn](source/DailyCheckIn/) 为根，保留同名 PBO 前缀、脚本、布局、按键和需要的页面与贴图。

## 实测范围

[诊断记录与源码导航](docs/DIAGNOSTICS.md) 包含离线渲染记录，以及 DayZ 1.30 正式客户端连接本机专服的字体、地图、画布和视频验证。1920×1080 下检查了中文地图标记、视野变化、坐标回调、抗锯齿图表、视频定位与全屏、远程增量更新及重启后的离线播放。开发者还用鼠标连续拖动地图，未发现异常。视频用控件回调和无声片源验证。物理鼠标拖动进度条、音轨、字幕、实体滚轮缩放、合并后的物品和角色预览、FieldPanel、每日签到多人专服流程、公网 HTTPS 和签名联机仍需在目标环境验证。正式联机前请按服务器要求签名。
