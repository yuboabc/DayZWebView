# DZWebView 本机资源服务

山野路书、北岭路线预览和每日签到共用一个只监听本机的 Python 服务。网页文件放在 `gui` 目录，游戏客户端使用 DZWebView 的 `LoadURL` 获取 HTML、CSS、交互配置、图片和视频。

使用微软雅黑时在远程 CSS 中声明 `font-family: "Microsoft YaHei", sans-serif;`，游戏端加载独立的 `DZFonts.pbo`。字体无需上传到资源服务。

## 运行

在有 Python 3.10 或更高版本的电脑上，进入本文件所在目录。山野路书中的 PNG、JPG 和 WebP 需要 Pillow 12 或更高版本。只使用每日签到时无需安装 Pillow，直接运行 `python -B serve.py`。

```powershell
python -m pip install -r requirements.txt
python -B serve.py
```

同一个服务进程在 `127.0.0.1:18647` 提供以下页面。不要重复启动。

## 北岭路线预览

在已经创建的 DZWebView 上打开[视频示例](gui/pages/route-video/index.html)。封面为 JPG，需要先安装上面的依赖。页面包含原创无声 MP4，用于演示路线，距离和海拔为示意数据。

```cpp
m_WebView.LoadURL("http://127.0.0.1:18647/gui/pages/route-video/index.html");
```

用播放栏暂停、定位或切换全屏。替换 `gui/pages/route-video/videos/ridge.mp4` 后，重新加载页面即可获取新版本。更新服务程序时同时部署 `serve.py`、`dzw_video.py`、`texture.py` 并重启进程。游戏客户端要使用支持 `IsStreaming()` 的 DZWebView 核心 PBO。

### MP4 边下边播

在服务端 PATH 安装 FFmpeg（含 libx264）和 FFprobe。以下命令也会把示例的 6 秒短片分成两段，便于直接试用。

```powershell
python -B serve.py --port 18647 --video-mode segments --video-seconds 4
```

- `auto` 是默认模式，文件大于 2 MiB 且时长超过一段时按需转码。找不到工具时自动使用整文件模式。`segments` 对长于一段的片源启用分段，缺工具时明确报错。`file` 始终先下载完整文件。
- `--video-seconds` 默认 4，可取 2 到 30 的整数。每段独立解码，播放期间预取下一段，跳转时直接取目标段。转码会短暂使用服务目录，运行账号需有写权限。段缓存保存在客户端，重启后按版本复用。分段时整片大小无需放入 Enforce 整数。整文件模式最大 2,147,483,647 字节。
- 每次 HTTP 传输最多携带 128 KiB 二进制数据，JSON 编码会增加流量。代理需要转发 `.mp4.dzw.json` 和完整查询参数 `__dzw_manifest`、`__dzw_v`、`__dzw_stream`、`__dzw_part`、`__dzw_offset`。客户端只需一个同源 MP4 相对路径，不支持直接播放 HLS 或直播。

## 每日签到

- 专服和客户端加载新版 `DailyCheckIn` 与 `DZWebView`，在客户端按 **左 Alt + J**。签到页地址为 `http://127.0.0.1:18647/gui/pages/daily-check-in/index.html`。山野路书的 Home 入口与签到独立。
- 修改 [签到 HTML](gui/pages/daily-check-in/index.html)、[页面 CSS](gui/pages/daily-check-in/style.css)、[动作配置](gui/pages/daily-check-in/actions.json) 或 [签到公共样式](gui/shared/css/daily-check-in/) 后，点击面板中的“刷新”。新图标需使用 `preload` 声明。使用现有图片时，服务自动响应 `.paa.dzw.json` 请求。
- 对外部署时，将完整页面 URL 写入专服 `$profile:DailyCheckIn\settings.json` 的 `PageURL` 后重启专服。资格、记录和领奖由 DayZ 专服处理。本站只发送页面资源。
- 在没有配套签到 Mod 的情况下，浏览器会显示未填充的文本和日历占位。签到交互依赖 DayZ 的数据与回调。

## 山野路书

- 在同一台电脑加载新版 `@DZWebView`，进入游戏按 **Home**，在野外电台右下角选 **远程路书**。默认请求 `http://127.0.0.1:18647/gui/pages/expedition/index.html`。
- 点击“北岭瞭望塔”，观察地图背景和山峰图标。勾选“夜间出发”显示提示。点击“确认路线”会触发本地演示回调，角色位置、物品和存档不变。
- 编辑 `gui/pages/expedition/style.css` 或 `actions.json`，保存后点“刷新”。“返回电台”会释放当前远程视图。按 Ctrl+C 关闭本地服务。

## 本地缓存与更新

新版核心在每次 `LoadURL` 时向原入口追加 `__dzw_manifest=1` 请求公开资源清单。服务按文件内容自动生成，无需手写清单、修改 HTML 版本号或重启服务。清单会列出公开 `gui/` 文件的路径和版本，只在该目录放可公开的资源。

```powershell
$manifest = Invoke-RestMethod 'http://127.0.0.1:18647/gui/pages/expedition/index.html?__dzw_manifest=1'
$manifest.Files.'gui/pages/expedition/style.css'
```

首次打开会下载实际依赖，后续打开若无变化只请求清单。客户端在同一个 `$profile:DZWebView` 下跨关闭、跨重启复用文本和 PAA。编辑单个文件再点击菜单中的“刷新”，日志应只出现清单和该文件的 `__dzw_v` 请求。若资源在清单生成后变化，HTTP 409 表示需要重新加载。已有完整缓存时，关闭服务后重新打开可以回退。初次使用没有离线副本。

部署自己的 HTTP 服务时需保留 `__dzw_manifest` 和 `__dzw_v` 查询参数。升级示例服务请一起复制 `serve.py`、`dzw_video.py` 和 `texture.py` 并重启旧进程。未实现清单的普通 HTML 服务仍按旧方式加载。不要把身份信息或私有数据写入入口 URL 或公开 GUI。

## 资源服务选项

- 观察慢网加载时可用 `python -B serve.py --delay 2`。参数以秒为单位，延迟清单或普通 HTML，以及实际请求的图片和视频块响应。`--port` 可改端口，演示 PBO 中的端口固定为 18647。
- 服务只在本机回环地址监听。正式服需要将页面和图片转换服务部署到玩家可访问的可信站点。每日签到使用 `PageURL` 配置，演示路书使用菜单内的固定地址。每个玩家电脑上的 `127.0.0.1` 都指向自己。

运行时图片接口在源文件路径后附加 `.dzw.json`，例如 `/gui/shared/images/compass.png.dzw.json`。开发者在页面中只写原图路径。目录内已带齐示例资源，可以单独复制整个后端目录。协议、动作和限制详见 `REMOTE.md`，SDK 中位于 `docs/REMOTE.md`。
