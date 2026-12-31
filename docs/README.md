# DZWebView 文档索引

第一次开发请读 [快速接入与 AI 提示词](START.md)。如果把资料发给另一个模型，优先给[单文件开发手册](../DZWebView-AI.md)，其中包含开发章节和 FieldPanel 的全部示例文件。需要工具按名称或参数检索时，再提供 [api.json](api.json)。

| 想解决的问题 | 推荐阅读 |
| --- | --- |
| 怎么接入现有菜单、加载第一张页面、让 AI 生成文件 | [快速接入](START.md) |
| 业务 PBO、公共样式、页面和控制器怎么放 | [目录与命名规范](PROJECT_STRUCTURE.md) |
| 具体方法的返回值、参数、默认值、失败条件和用法 | [完整 Enforce API](API.md) |
| 菜单跨越裁剪、鼠标提示、遮罩和窗口置顶 | [固定浮层与示例](CSS.md#固定浮层) · [浮层接口](API.md#浮层接口) · [浮层的输入与焦点](EVENTS.md#浮层的输入与焦点) · [原生控件遮挡](RENDERING.md#浮层与原生控件的绘制顺序) |
| 标签、属性、循环、数据绑定、动态片段和图片资源 | [HTML](HTML.md) |
| 本地物品模型、角色换装、旋转与缩放 | [物品与角色预览](HTML.md#物品与角色预览) · [原生预览接口](API.md#原生预览接口) · [预览开销与释放](RENDERING.md#原生预览的开销与释放) |
| 显示当前世界、设定视野、标记和鼠标选点 | [原生地图示例](HTML.md#原生地图) · [地图接口](API.md#原生地图接口) · [视野与标记](RENDERING.md#原生地图的视野与标记) |
| 自绘折线图、进度环、贝塞尔曲线和交互选点 | [可点击的图表](HTML.md#画布与点击坐标) · [画布接口](API.md#画布接口) · [绘制顺序与开销](RENDERING.md#画布的绘制顺序与开销) |
| 嵌入视频、播放控制、远程边下边播和缓存 | [视频播放](HTML.md#视频播放) · [视频接口](API.md#视频接口) · [远程视频](REMOTE.md#远程视频) |
| 注册回调、读取表单、焦点顺序、异步加载和切页 | [事件与表单](EVENTS.md) |
| 使用苹方、微软雅黑或自定义字体 | [CSS 字体注册](CSS.md#字体注册) |
| 选择器、媒体查询、单位、Flex、Grid、中文排版、渐变和圆角 | [CSS 支持表](CSS.md) |
| 缩放、呼吸灯、贝塞尔、弹性、暂停和重播 | [动画与过渡](ANIMATION.md) |
| LoadURL、骨架屏、外链 CSS、远程图片和 JSON 交互 | [远程页面](REMOTE.md) |
| 关闭后保留、重启复用、本地缓存目录、增量更新和离线回退 | [持久缓存和按文件更新](REMOTE.md#持久缓存和按文件更新) |
| 渐变、动画成本、浏览器差异 | [绘制与性能](RENDERING.md) |
| 按月普通和高级签到、远程换肤、专服发奖 | [每日签到接入](DAILY_CHECK_IN.md) |
| 实机记录、分辨率、离线诊断和各实现文件位置 | [诊断与源码导航](DIAGNOSTICS.md) |
| 编译、加载、控件、显示和交互问题 | [错误对照表](TROUBLESHOOTING.md) |
| 直接复用一个菜单 | [FieldPanel 示例目录](examples/FieldPanel/) · [菜单脚本](examples/FieldPanel/Scripts/5_Mission/UI/Duty/FieldPanelDutyMenu.c) · [页面](examples/FieldPanel/gui/pages/duty/index.html) · [样式](examples/FieldPanel/gui/pages/duty/style.css) |

## 给 AI 和工具使用的接口清单

可直接复制[接入提示词](START.md#直接交给其他-ai-的提示词)。若只需查一个方法，在 PowerShell 里从仓库根目录运行下列命令。换成 `SetData`、`Repeat` 或 `RegisterAction` 可以查其他方法。

```powershell
$api = Get-Content -LiteralPath .\docs\api.json -Raw -Encoding UTF8 | ConvertFrom-Json
$api.methods | Where-Object name -eq 'LoadURL' | Format-List signature,parameters,description,example,line
$api.methods | Where-Object name -clike '*Layer*' | Format-List signature,parameters,description,example,line
$api.canvas.methods | Where-Object name -eq 'DrawArc' | Format-List signature,parameters,description,example,line
$api.video.methods | Where-Object name -eq 'Seek' | Format-List signature,parameters,description,example,line
```

`api.json` 由 SDK 打包步骤从 `DZWebView.c`、`DZWebCanvas.c`、`DZWebVideo.c` 的签名和本目录的 `API.md` 生成。视图、画布和视频分别查 `methods`、`canvas.methods`、`video.methods`。按 `name` 搜索，再看 `signature`、`parameters`、`description` 和 `example`。`clientOnly: true` 标记仅在客户端使用的接口。`lifecycle` 独立列出构造与析构。`internalHooks` 只供识别底层调度入口，生成业务代码时排除。`event` 提供交互事件字段，`urlCallback` 是页面加载回调，`video.callback` 和 `video.events` 描述播放器事件。参数中 `defaultExpression` 保存 Enforce 源码形式的默认值，缺少此字段表示必传。

Markdown 手册包含 HTML 与 CSS 的实现边界。接口清单只描述脚本侧，不应据此推断任意浏览器功能可用。维护者若修改业务接口，请同步修改 `API.md` 中对应的方法标题、说明与示例，再在完整 SDK 根目录运行 `.\build.ps1 -SdkOnly` 更新清单和发行文档。
