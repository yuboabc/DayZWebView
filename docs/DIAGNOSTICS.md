# 实机验证与源码导航

## 固定浮层与原生预览

DayZ 1.30 离线诊断客户端使用 1920×1080 窗口，初始 WebView 为 1600×900。脚本驱动的 162 项检查通过，包含浮层定位和回收 49 项、事件和动态样式 49 项、布局和原生窗口顺序 64 项。检查了超出父级裁剪的菜单、锚点上下翻转、视口变化、虚拟列表回收、物品与地图窗口互换置顶。最终版的双窗口画面中，提示始终在两个窗口上方。另两组场景最后一次窗口采集为黑帧，以脚本核对控件位置、可见性和排序。未覆盖人工鼠标操作或正式联机。

同一提示框每轮移动 100 次，三次运行去掉各自首轮后取 21 轮中位数。`MoveLayer` 的 `TickCount` 计数为 7,692，修改 `left` 并立即 `Refresh` 为 124,891。普通 72 行列表与此前版本均为 237 个 Widget。计数只用于同机比较，不能换算成游戏帧率。接口和 CSS 用法见[浮层接口](API.md#浮层接口)与[固定浮层](CSS.md#固定浮层)。

## 1.4.0 字体注册与回退

使用 DayZ 1.30.164484.93 诊断客户端离线检查 CSS 字体别名、本地资源路径、输入框、未挂载字体包时的回退和旧版单字体包。苹方和旧版微软雅黑各检查 13 种语言、5 档字号和两种显示宽度，共 260 组。

[DayZHandbook](https://steamcommunity.com/sharedfiles/filedetails/?id=3866425360) 的 13 套语言各含 123 篇文章。用 1920×1080 和 960×540 两种尺寸检查 3,198 个页面，核对了文本、两行描述、省略、原生物品预览和旋转。此次验证范围为离线 UI。下方的联机记录对应较早的微软雅黑版本。

## 微软雅黑的本机联机验证

DayZ 1.30.164484.93 的独立 ChernarusPlus 专服完成初始化并监听 UDP 2302 后，通过 DayZ_BE 启动正式客户端，连接 `127.0.0.1:2302`。专服记录到玩家进服，客户端 `GetScreenSize` 返回 1920×1080，`multiplayer=1`、`DZFonts=1`。双方从同一目录加载新版 `DZWebView.pbo` 和 `DZFonts.pbo`。

临时探针通过 `LoadFile` 显示同一页面中的两种字体，并通过 `SetStyleProperty` 切换字体。下表中宽度来自这次测试的文本和字号。

| 场景 | 客户端观测 |
| --- | --- |
| 32px 中英混排 | 同一行在默认 Noto Sans CJK 下宽 513 px，微软雅黑下宽 538 px。两次测量宽度都与实际 TextWidget 字宽相同 |
| 继承和重置 | 父容器使用 `var(--cn)` 指向 `"Microsoft YaHei", sans-serif`，子元素继承。局部 `initial` 恢复 513 px |
| 动态切换 | 中文名 `"微软雅黑"`、`initial`、短名 `YaHei` 依次得到 538、513、538 px。清除父级的行内覆盖后重新继承样式表中的微软雅黑 |
| 自动换行 | 430 px 宽容器内的 24px 中文排成两行，每行宽 408 px |
| 输入框和列表 | 输入值“已输入中文 123”在切换后保留。实机画面可见中文占位符、按钮和有序列表编号 |

成功进服这一轮的双端日志未发现脚本编译错误、`SCRIPT (E)` 或虚拟机异常。该场景由脚本驱动，未覆盖手动输入法操作、卸载字体包后的启动、公网签名联机或远程字体页面。

## 大文件分段播放与整文件兼容

DayZ 1.30.164484.93 正式客户端通过 DayZ_BE 连接本机 ChernarusPlus 独立专服。客户端两次进服均报告 `multiplayer=1`、1920×1080，远程资源服务单独使用 `127.0.0.1:18648`。双端使用同一个核心 PBO，SHA-256 为 `9A221E13695FE4A9BC5583FAD418E684FC759C5D5C01EA7E42717656076122B2`。测试代码放在独立模组。两次进服共通过 44 项检查，客户端和专服脚本日志没有错误。

在此之前，另用带 faststart 的 8 秒 MP4 直接试过追加写入。先交给 `VideoWidget` 262144 字节，开启播放后继续写入剩余内容。播放器停在 2842 毫秒，完整文件对照组播放到 8000 毫秒。因此组件按需请求可独立播放的 MP4 片段，每段写完再打开。

下表使用同一条仅放在 HTTP 站点的无声测试片。源文件为 79,913,485 字节，约 76.21 MiB，80 秒，960×540，H.264 Baseline，24 fps，共 1920 帧。时间取自游戏脚本的 `LoadURL` 请求和播放器 `play` 事件，包含页面准备时间。对应同机两次实际请求，不能视作公网性能保证。

| 模式 | 从页面请求到播放 | 实际观察 |
| --- | --- | --- |
| 自动分段，4 秒一段 | 2634 毫秒 | 20 段中仅首段就绪时起播，覆盖 5%。在 4 秒、8 秒及跳转后的 60 秒处换段。开头连续播放至 9.3 秒，时间未回退，未报告等待或重复加载、播放、结束 |
| 整文件兼容 | 61981 毫秒 | 610 个数据块，末次偏移 79822848。解码器读到总时长 80000 毫秒，暂停定位到 76000 毫秒。客户端缓存去除尾部 3 个补零字节后与源文件 SHA-256 一致 |

- 分段阶段站点收到 1 次时间轴和 72 次数据块请求。首块请求的段号顺序为 `0, 1, 2, 3, 14, 15, 16, 19`。拖动回调先预览后松开，跳过 4 至 13 段，暂停定位到 57500 毫秒。继续播放、整片循环、关闭循环后单次结束、停止与重播均通过。
- 清空面板再加载，视频请求数保持 73，只重新请求清单。关闭客户端与资源服务，再用相同档案重启客户端连接专服。日志显示页面使用离线快照。缓存比例 40%，开头连续缓存至 16000 毫秒，实际播放跨过 4 秒边界后暂停。离线跳到 57500 毫秒，截图时间码一致，该位置连续缓存至 68000 毫秒。
- 重新启动 18648 并切换到整文件模式，版本改变，成功打开新文件后旧分段缓存回收。两种模式的视频 HTTP 请求全部成功。窗口截图由 FFmpeg 获取。播放条由测试脚本调用实际控件回调。未用物理鼠标拖动，未测音轨衔接、字幕、公网 HTTPS 或签名服。

实现见 [按需转码和传输](../tools/remote/dzw_video.py)、[下载和缓存](../source/DZWebView/Scripts/3_Game/DZWVideoAsset.c)、[原生播放器回调](../source/DZWebView/Scripts/3_Game/DZWVideoSlot.c) 和 [整片时间轴](../source/DZWebView/Scripts/3_Game/DZWebVideo.c)。

## 视频组件的本机联机验证（早期整文件版本）

DayZ 1.30.164484.93，先启动本机 ChernarusPlus 独立专服，确认初始化完成及 UDP 2302 监听后，用 DayZ_BE 启动正式客户端。客户端报告 `multiplayer=1` 和 1920×1080。双端加载同一个 DZWebView.pbo，SHA-256 为 `A0CDDE6E89EE449CD5D46976D85D4DB9313589E501DD6A8A0197786DABE0469E`。测试逻辑在另一份模组内。最终控制与缓存场景 51 项检查通过，示例页三次进服共 18 项检查通过。双端未发现脚本错误。

- 直接向 `VideoWidget` 传虚拟 PBO 路径、测试用 Windows 绝对路径和 HTTP URL 均未能加载。复制到 `$profile:` 后画面正常。正式客户端的 `RestContext.FILE` 收到 HTTP 200 后写入 0 字节，因此视频使用分块 GET。原生 `ON_END` 在片尾持续上报，组件按播放轮次只分发一次结束事件。
- 使用 H.264 Baseline、yuv420p、640×360、24 fps 的无声测试片检查循环、暂停、50% 定位、CSS 调整大小、全屏、隐藏与恢复、停止、片尾、重播、按需播放、换源及删除。8 秒视频在暂停后定位到 4000 毫秒，进入 1920×1080 全屏后仍为 4000 毫秒。预加载关闭时，播放前请求的 3000 毫秒定位在加载后生效。
- 资源服务单独使用本机 18648。741527 字节的视频由 6 块组成，文件有效部分与源文件 SHA-256 一致，尾部补 1 个零。再次加载只请求清单。替换成 6 秒文件后只请求清单和 5 个视频块，旧文件回收。关闭站点后清空视图并重新加载，仍播放 6 秒版本。远程页面未能通过换源访问用户档案。
- 用 [北岭路线预览](../tools/remote/gui/pages/route-video/) 检查下载提示、海报和 1024×576 的成片。保留同一份测试档案，先只改 HTML 并重启客户端，仅重新请求清单和 HTML。再关闭资源站、退出并重启客户端，日志确认从缓存恢复，窗口截图确认播放。
- 用 FFmpeg 按游戏窗口截图。播放按钮、全屏和进度条通过测试脚本调用实际控件回调，未用物理鼠标拖动。客户端带 `-noSound`，没有验证音轨或字幕。未覆盖公网 HTTPS 和签名校验服。

实现入口为 [DZWebVideo](../source/DZWebView/Scripts/3_Game/DZWebVideo.c)、[原生控件和播放栏](../source/DZWebView/Scripts/3_Game/DZWVideoSurface.c) 和 [片源处理](../source/DZWebView/Scripts/3_Game/DZWVideoAsset.c)。

## 地图和画布的本机联机验证

DayZ 1.30.164484.93 正式客户端通过 DayZ_BE 启动，连接本机独立专服的 ChernarusPlus。两端使用同一份核心 PBO，测试脚本独立打包。客户端通过 `GetScreenSize()` 确认 1920×1080，专服记录了玩家连接。检查了本地页面、视野与尺寸变更、清空、隐藏恢复、HTTP 重载和保留标记的原生地图移动。六个阶段累计 84 次脚本断言通过，客户端和专服无脚本错误。

- **地图** 显示中文营地和补给点，检查中心及偏离中心的选点、标记替换与清空、静态模式和拖动位移过滤。地图从 814×528 缩至 750×450 再还原，视野符合设定。通过原生控件移动和缩放地图后，两个中文标签无需刷新页面即可跟随图标。
- **画布** 检查了 600×480 逻辑画布在两种 CSS 尺寸下的坐标转换、点击回调、图元顺序、透明度、清空和恢复。窗口截图中检查了 50%、63%、75% 的进度环、采样点、折线、三次贝塞尔曲线和中文文字。本地和 HTTP 页面绘制的同一进度环与曲线区域逐像素一致。远程图片通过预加载声明获取，未声明图片被拒绝。
- **范围** 选点和拖动过滤通过脚本调用控件事件回调验证。开发者另在正式客户端用鼠标连续拖动地图，未发现异常。本次联机未覆盖实体滚轮缩放、公网网络和启用签名校验的专服。客户端 RPT 记录了 `RscMapControl` 缺少配置项的警告，所测显示与选点正常。

## 离线诊断客户端

以下是核心库与电台演示在开发阶段的离线记录。该轮离线测试未覆盖物品和角色预览、每日签到的专服流程、FieldPanel 或技能安装。

[远程路书实机录屏](media/remote-1080p.mp4) · [四个加载阶段](media/remote-stages.png)

使用 DayZDiag_x64 1.30.164484.93 的本地离线任务。诊断客户端统一在 **1920×1080** 窗口运行，启动后由游戏内 `GetScreenSize()` 确认。响应式检查只改变宿主控件的大小。通过任务脚本驱动页面、读取日志，并使用 FFmpeg 的 gdigrab 窗口录屏与截图检查结果。诊断任务位于 PBO 之外，运行用的 PBO 不包含测试任务或事件日志插桩。

| 已覆盖 | 结果 |
| --- | --- |
| 编译与加载 | 加载本地 HTML、CSS、PAA 和四个页面。交付验证检查编译、空引用、图片和脚本异常 |
| 动画与缩放 | 200px 宽的父卡片反复缩放到 150 至 250px，140px 宽的按钮同步变化到 105 至 175px。原布局保持 200×100。测试包含缩到零再出现、分轴缩放、弹性与贝塞尔过冲、暂停继续、负延迟、往返播放、半次循环和结束填充 |
| 帧间隔 | 动画演示中分开记录前台与后台 4 秒样本。本机前台约 160 次 GUI 更新/秒，后台约 19 次/秒。数值取决于游戏、系统和窗口焦点，不代表其他机器的帧率或录制文件的帧率 |
| 中文和裁切 | 实际查看了中文标题、混排正文、表格、末条频道、复选框、按钮和底部圆角。修正了画布末行、文本余量、相邻列取整和居中面板多出一行的问题 |
| 鼠标操作 | 实际点击频道、收藏筛选、清单标签和末项、过夜选项、站点、表格、路书、关闭与返回。核对勾选计数、进度、切页状态、菜单重开和关闭后 HUD 恢复 |
| 诊断脚本调用 | 检查了中文检索、按字符限制输入、Tab 切焦点、提交与重置、动态片段、重复 ID 拒绝、伪元素内容、长文本、滚动窗口化、过渡中断和 Esc 菜单回调 |
| 本机 REST | 在 1920×1080 离线诊断任务检查同源 CSS、PAA / PNG / JPG / WebP、JSON 动作和宿主回调，观察慢速骨架屏、取消、失败保留旧页及刷新恢复 |
| 浏览器对照 | 清单和路线手册对照过相同视口的 Chrome 静态布局。地图、站点和主要分栏接近，字体、控件尺寸和折叠标记存在差异 |

尚未确认真实中文输入法选词、物理 Home/Esc 键完整输入链路、持续拖动滚动条的全过程、公网 HTTPS 和签名联机环境。已确认游戏读到 Home/Esc 键名和绑定，诊断任务直接打开菜单。原版诊断日志仍有启动时的 `PluginConfigDebugProfile` 注册提示和退出时的 `BunkerBroadcastManager` 泄漏记录。

### 远程资源缓存实测

用 1920×1080 的 DayZDiag 离线任务加载打包后的核心，在隔离端口运行示例服务。以游戏日志、HTTP 访问日志、客户端 profile 中的索引与纹理文件、窗口截图相互核对。

| 操作 | 结果 |
| --- | --- |
| 空缓存打开路书和签到页 | 路书 1 份清单加 8 个资源，签到 1 份清单加 23 个资源 |
| 销毁视图后重建，退出客户端后使用同一 profile 再启动 | 两页分别命中 8/8、23/23，各只请求 1 份清单 |
| 分别修改 HTML、CSS、JSON 和同名 PAA | 每次只请求清单和更新的 1 个文件。CSS 高度和实际图像跟随更新，动作文案在重启后保留 |
| 停止资源服务后重启 | 两页都从上次完整缓存恢复。恢复服务再修改动作配置，客户端只下载该配置 |
| 刷新时返回不支持的动作版本 | 报错并保留现有页面。恢复原配置后 23 个资源仍全部命中 |

此处签到页通过核心直接加载公开资源。领取、角色状态、资格校验和专服发奖未在本轮离线任务中测试。

复现时先启动资源服务，使用 `-Scenario Remote` 启动一个新编号的任务。打开后可在该次 `profiles` 下依次建立 `reopen.txt`、`daily.txt`、`reload.txt`、`query.txt`，分别重建路书视图、加载签到资源、重新加载路书和访问带查询参数的页面。每步等日志出现 `[DZWNET] reply`，查看 `[DZWebView] cache hits=… downloads=… fallback=…`。其中下载数不含清单。建立 `quit.txt` 后等待退出。第二次启动时用新 `-Run` 编号并指定 `-ProfileRun` 为第一次的编号，即可在原 profile 上检查跨重启缓存。自动远程任务还支持 `-RemotePort` 指定独立服务端口，演示菜单的地址仍为 18647。

### 可选的本地复现

[启动脚本](../tools/diagnostic/Start-DZWebView.ps1) 从 `dist/@DZWebView/Addons/` 取两份 PBO。请先在仓库根目录执行完整构建，或把 `runtime/@DZWebView/Addons/` 复制到这个输出位置。还需要安装好的 DayZ 及其诊断客户端。只在手动调用时启动，使用独立的任务和 profiles。每次选用新的运行编号。默认自动进入演示，加 `-Manual` 可改为自行打开。以下示例需要把安装目录替换为本机路径。

```powershell
.\tools\diagnostic\Start-DZWebView.ps1 -DayZPath 'D:\SteamLibrary\steamapps\common\DayZ' -Run v01 -Width 1920 -Height 1080
```

启动后可在 `workspace/diagnostic/v01/profiles` 创建空文件 `narrow.txt`、`phone.txt`、`shallow.txt`、`wide.txt` 切换宿主尺寸，`state.txt` 输出状态，`viaesc.txt` 调用退出菜单回调，`open.txt` 打开菜单，`quit.txt` 请求正常退出客户端。若显式指定 `-TraceUI -PboConsole 'D:\DayZTools\PBOConsole.exe'`，脚本会在独立副本中加入事件跟踪。

任务可直接使用交付包的演示菜单。向 `click.txt` 写入 `openMotion` 进入动画演示。等文件被读取后可依次写入 `frame0`、`frame50`、`frame100`、`pause`、`restart`、`radioBack` 操作页面。动作调用游戏内按钮处理函数，无需桌面输入。

远程测试先启动 [本机后端](../tools/remote/README.md)。在启动命令中加 `-Scenario Remote` 可自动测试 `LoadURL`。再加 `-Manual` 时启动演示菜单，可在该次 profiles 下依次创建 `open-remote.txt`、`north.txt`、`night.txt`、`confirm.txt`、`check.txt`、`refresh.txt`、`back.txt`。每次等前一操作完成再创建下一个文件。`quit.txt` 结束诊断。

- 在动画页创建空文件 `cadence.txt`，4 秒后日志中的 `ticks` 为 GUI 更新次数，`foreground` 为其中处于前台的次数。`lightDrift` 和 `imageDrift` 记录灯芯及指南针图片控件横向中心相对首帧的最大偏移，单位为像素。`held` 记录指南针宽度与上一帧相同的次数，暂停时属于正常现象。
- `animation.txt` 加载独立的缩放和曲线采样页并输出控件尺寸。`pseudo.txt`、`columns.txt`、`angle.txt`、`probe.txt`、`grid.txt`、`form.txt` 和 `type.txt` 也会切换诊断页。关闭并重开菜单即可恢复电台。

[任务脚本](../tools/diagnostic/init.c) 仅用于本地离线测试，会创建测试角色。请勿放进正式 PBO 或服务器任务。`workspace/diagnostic/run` 中存在指向游戏资源的目录联接。退出客户端后，使用以下命令只移除联接本身，再清理本轮的临时数据。切勿遍历或删除联接目标目录。

```powershell
.\tools\diagnostic\Remove-DZWebViewLinks.ps1 -DayZPath 'D:\SteamLibrary\steamapps\common\DayZ'
```

## 代码导航

- [浮层索引和原生排序](../source/DZWebView/Scripts/3_Game/DZWLayer.c) · [视图接口](../source/DZWebView/Scripts/3_Game/DZWebView.c)

- [可选字体包](https://steamcommunity.com/sharedfiles/filedetails/?id=3866425344) · [字体注册](../source/DZWebView/Scripts/3_Game/DZWFonts.c) · [苹方布局](../source/DZWebView/gui/pingfang/) · [微软雅黑布局](../source/DZWebView/gui/yahei/)

- [物品预览](../source/DZWebView/Scripts/3_Game/DZWItemPreview.c) · [物品布局](../source/DZWebView/gui/item.layout) · [角色预览](../source/DZWebView/Scripts/3_Game/DZWPlayerPreview.c) · [角色布局](../source/DZWebView/gui/player.layout)
- [原生地图](../source/DZWebView/Scripts/3_Game/DZWMap.c) · [地图布局](../source/DZWebView/gui/map.layout)
- [画布 API](../source/DZWebView/Scripts/3_Game/DZWebCanvas.c) · [绘图与图层](../source/DZWebView/Scripts/3_Game/DZWCanvasSurface.c) · [画布布局](../source/DZWebView/gui/canvas.layout)

- [变换](../source/DZWebView/Scripts/3_Game/DZWTransform.c) · [时序](../source/DZWebView/Scripts/3_Game/DZWTiming.c) · [贝塞尔与弹性](../source/DZWebView/Scripts/3_Game/DZWCurve.c) · [关键帧解析](../source/DZWebView/Scripts/3_Game/DZWKeyframes.c) · [动画播放](../source/DZWebView/Scripts/3_Game/DZWAnimation.c) · [属性插值](../source/DZWebView/Scripts/3_Game/DZWAppearance.c)

- [HTML 解析](../source/DZWebView/Scripts/3_Game/DZWHTMLParser.c) · [节点、文本和数据绑定](../source/DZWebView/Scripts/3_Game/DZWDocument.c) · [REST 与图片加载](../source/DZWebView/Scripts/3_Game/DZWPageRequest.c) · [资源路径](../source/DZWebView/Scripts/3_Game/DZWRemoteResources.c) · [文件版本与缓存](../source/DZWebView/Scripts/3_Game/DZWPageCache.c) · [动作配置](../source/DZWebView/Scripts/3_Game/DZWRemoteActions.c) · [骨架屏](../source/DZWebView/Scripts/3_Game/DZWLoading.c)
- [样式表与生成内容](../source/DZWebView/Scripts/3_Game/DZWStyleSheet.c) · [选择器](../source/DZWebView/Scripts/3_Game/DZWSelector.c) · [样式](../source/DZWebView/Scripts/3_Game/DZWStyle.c) · [单位与颜色](../source/DZWebView/Scripts/3_Game/DZWUnits.c) · [媒体条件](../source/DZWebView/Scripts/3_Game/DZWMedia.c)
- [布局](../source/DZWebView/Scripts/3_Game/DZWLayout.c) · [文字测量](../source/DZWebView/Scripts/3_Game/DZWMeasure.c) · [Flex](../source/DZWebView/Scripts/3_Game/DZWFlexLine.c) · [Grid](../source/DZWebView/Scripts/3_Game/DZWGrid.c) · [表格](../source/DZWebView/Scripts/3_Game/DZWTable.c)
- [原生控件](../source/DZWebView/Scripts/3_Game/DZWVisual.c) · [背景和圆角](../source/DZWebView/Scripts/3_Game/DZWBackground.c) · [渐变](../source/DZWebView/Scripts/3_Game/DZWGradient.c) · [图片](../source/DZWebView/Scripts/3_Game/DZWImage.c) · [阴影](../source/DZWebView/Scripts/3_Game/DZWShadow.c) · [过渡](../source/DZWebView/Scripts/3_Game/DZWTransition.c)
