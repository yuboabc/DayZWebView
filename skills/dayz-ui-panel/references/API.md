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
