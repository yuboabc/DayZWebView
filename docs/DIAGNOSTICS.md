# 实机验证与源码导航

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

- [物品预览](../source/DZWebView/Scripts/3_Game/DZWItemPreview.c) · [物品布局](../source/DZWebView/gui/item.layout) · [角色预览](../source/DZWebView/Scripts/3_Game/DZWPlayerPreview.c) · [角色布局](../source/DZWebView/gui/player.layout)
- [原生地图](../source/DZWebView/Scripts/3_Game/DZWMap.c) · [地图布局](../source/DZWebView/gui/map.layout)
- [画布 API](../source/DZWebView/Scripts/3_Game/DZWebCanvas.c) · [绘图与图层](../source/DZWebView/Scripts/3_Game/DZWCanvasSurface.c) · [画布布局](../source/DZWebView/gui/canvas.layout)

- [变换](../source/DZWebView/Scripts/3_Game/DZWTransform.c) · [时序](../source/DZWebView/Scripts/3_Game/DZWTiming.c) · [贝塞尔与弹性](../source/DZWebView/Scripts/3_Game/DZWCurve.c) · [关键帧解析](../source/DZWebView/Scripts/3_Game/DZWKeyframes.c) · [动画播放](../source/DZWebView/Scripts/3_Game/DZWAnimation.c) · [属性插值](../source/DZWebView/Scripts/3_Game/DZWAppearance.c)

- [HTML 解析](../source/DZWebView/Scripts/3_Game/DZWHTMLParser.c) · [节点、文本和数据绑定](../source/DZWebView/Scripts/3_Game/DZWDocument.c) · [REST 与图片加载](../source/DZWebView/Scripts/3_Game/DZWPageRequest.c) · [资源路径](../source/DZWebView/Scripts/3_Game/DZWRemoteResources.c) · [文件版本与缓存](../source/DZWebView/Scripts/3_Game/DZWPageCache.c) · [动作配置](../source/DZWebView/Scripts/3_Game/DZWRemoteActions.c) · [骨架屏](../source/DZWebView/Scripts/3_Game/DZWLoading.c)
- [样式表与生成内容](../source/DZWebView/Scripts/3_Game/DZWStyleSheet.c) · [选择器](../source/DZWebView/Scripts/3_Game/DZWSelector.c) · [样式](../source/DZWebView/Scripts/3_Game/DZWStyle.c) · [单位与颜色](../source/DZWebView/Scripts/3_Game/DZWUnits.c) · [媒体条件](../source/DZWebView/Scripts/3_Game/DZWMedia.c)
- [布局](../source/DZWebView/Scripts/3_Game/DZWLayout.c) · [文字测量](../source/DZWebView/Scripts/3_Game/DZWMeasure.c) · [Flex](../source/DZWebView/Scripts/3_Game/DZWFlexLine.c) · [Grid](../source/DZWebView/Scripts/3_Game/DZWGrid.c) · [表格](../source/DZWebView/Scripts/3_Game/DZWTable.c)
- [原生控件](../source/DZWebView/Scripts/3_Game/DZWVisual.c) · [背景和圆角](../source/DZWebView/Scripts/3_Game/DZWBackground.c) · [渐变](../source/DZWebView/Scripts/3_Game/DZWGradient.c) · [图片](../source/DZWebView/Scripts/3_Game/DZWImage.c) · [阴影](../source/DZWebView/Scripts/3_Game/DZWShadow.c) · [过渡](../source/DZWebView/Scripts/3_Game/DZWTransition.c)
