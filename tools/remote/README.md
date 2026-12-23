# DZWebView 本机资源服务

山野路书和每日签到共用一个只监听本机的 Python 服务。网页文件放在 `gui` 目录，游戏客户端使用 DZWebView 的 `LoadURL` 获取 HTML、CSS、交互配置和图片。

## 运行

在有 Python 3.10 或更高版本的电脑上，进入本文件所在目录。山野路书中的 PNG、JPG 和 WebP 需要 Pillow 12 或更高版本。只使用每日签到时无需安装 Pillow，直接运行 `python -B serve.py`。

```powershell
python -m pip install -r requirements.txt
python -B serve.py
```

同一个服务进程在 `127.0.0.1:18647` 提供以下两张页面。不要重复启动。

## 每日签到

- 专服和客户端加载新版 `DailyCheckIn` 与 `DZWebView`，在客户端按 **左 Alt + J**。签到页地址为 `http://127.0.0.1:18647/gui/pages/daily-check-in/index.html`。山野路书的 Home 入口与签到独立。
- 修改 [签到 HTML](gui/pages/daily-check-in/index.html)、[页面 CSS](gui/pages/daily-check-in/style.css)、[动作配置](gui/pages/daily-check-in/actions.json) 或 [签到公共样式](gui/shared/css/daily-check-in/) 后，点击面板中的“刷新”。新图标需使用 `preload` 声明。使用现有图片时，服务自动响应 `.paa.dzw.json` 请求。
- 对外部署时，将完整页面 URL 写入专服 `$profile:DailyCheckIn\settings.json` 的 `PageURL` 后重启专服。资格、记录和领奖由 DayZ 专服处理。本站只发送页面资源。
- 在没有配套签到 Mod 的情况下，浏览器会显示未填充的文本和日历占位。签到交互依赖 DayZ 的数据与回调。

## 山野路书

- 在同一台电脑加载新版 `@DZWebView`，进入游戏按 **Home**，在野外电台右下角选 **远程路书**。默认请求 `http://127.0.0.1:18647/gui/pages/expedition/index.html`。
- 点击“北岭瞭望塔”，观察地图背景和山峰图标。勾选“夜间出发”显示提示。点击“确认路线”会触发本地演示回调，角色位置、物品和存档不变。
- 编辑 `gui/pages/expedition/style.css` 或 `actions.json`，保存后点“刷新”。“返回电台”会释放当前远程视图。按 Ctrl+C 关闭本地服务。

## 资源服务选项

- 观察慢网加载时可用 `python -B serve.py --delay 2`。参数以秒为单位，延迟 HTML 和每个图片响应。`--port` 可改端口，演示 PBO 中的端口固定为 18647。
- 服务只在本机回环地址监听。正式服需要将页面和图片转换服务部署到玩家可访问的可信站点。每日签到使用 `PageURL` 配置，演示路书使用菜单内的固定地址。每个玩家电脑上的 `127.0.0.1` 都指向自己。

运行时图片接口在源文件路径后附加 `.dzw.json`，例如 `/gui/shared/images/compass.png.dzw.json`。开发者在页面中只写原图路径。目录内已带齐两张页面所需的共享图，可以单独复制整个后端目录。协议、动作和限制详见 `REMOTE.md`，SDK 中位于 `docs/REMOTE.md`。
