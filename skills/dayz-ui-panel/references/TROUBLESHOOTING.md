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
| `Invalid texture transport` 或图片请求 404 | 确认图片路径依据对应 HTML 或 CSS 的目录解析，并且服务器提供 `.dzw.json` 响应，详见 [远程页面](REMOTE.md) |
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
