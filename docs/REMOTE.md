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
