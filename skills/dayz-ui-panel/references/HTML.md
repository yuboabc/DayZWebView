# HTML、数据和页面资源

## 从哪种页面开始

| 入口 | 可用样式 | 图片与路径 | 完成通知 |
| --- | --- | --- | --- |
| `LoadFile("FieldPanel/gui/pages/duty/index.html")` | 同目录或其他本地路径的 `<link rel="stylesheet" href="style.css">`、style 块、行内样式 | HTML 相对页面目录，独立 CSS 中的 url 相对该 CSS 文件 | 同步 bool |
| `LoadHTML(html, css)` | 先解析传入的 CSS，再读取页面 style 块，支持行内样式 | 没有页面目录，建议 `/FieldPanel/gui/pages/duty/images/map_co.paa` 或图集 | 同步 bool |
| `LoadURL(url)` | 内嵌样式、行内样式和同源外部 CSS | 同源图片、图集、交互配置，详见 [远程页面](REMOTE.md) | 受理结果为 bool，加载结果用 ScriptInvoker |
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

远程长视频可边下边播，仍写单个 `src`。服务端按需切片时只需先取当前段。播放条的浅色部分表示连续缓冲，拖动时显示目标时间，松开后直接下载对应片段。用 `player.IsStreaming()` 查询当前模式，用 `player.GetBufferedUntil()` 读取已缓冲到的时间。服务部署及兼容模式见[远程视频](REMOTE.md#远程视频)。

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

- `LoadFile` 按页面目录解析相对路径，`LoadHTML` 用完整模组路径或 `$profile:`。PBO 内的视频先复制到用户档案的临时文件，释放后清理。已有的 `$profile:` 文件由宿主管理。`LoadURL` 页面从支持视频分块协议的同源服务取片，详见[远程视频](REMOTE.md#远程视频)。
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
