# DayZ UI 项目结构与命名规范

新建 DayZ UI 项目和独立面板时按此规范创建文件。目录树从业务 PBO 的 `config.cpp` 所在目录开始。沿用工程已有的源码工作区和打包输出位置。例如当工程使用 `source/YuTrader/` 时，以下 `YuTrader/` 就是这个目录。加载页面时不加 `source/`、`@Mod/Addons/` 或本地盘符。

## 标准目录

```text
YuTrader/
├── $PBOPREFIX$
├── config.cpp
├── inputs.xml
├── Scripts/
│   ├── 3_Game/
│   │   ├── Config/
│   │   ├── Data/
│   │   └── Constants/
│   ├── 4_World/
│   │   ├── Entities/
│   │   └── Actions/
│   └── 5_Mission/
│       ├── MissionGameplay.c
│       └── UI/
│           ├── Trader/YuTraderMenu.c
│           ├── Sell/YuSellMenu.c
│           └── History/YuHistoryMenu.c
└── gui/
    ├── layouts/
    │   └── webview.layout
    ├── shared/
    │   ├── css/
    │   │   ├── base.css
    │   │   ├── theme.css
    │   │   ├── components.css
    │   │   └── animations.css
    │   └── images/
    │       ├── icons/
    │       └── backgrounds/
    └── pages/
        ├── trader/
        │   ├── index.html
        │   ├── style.css
        │   └── images/
        ├── sell/
        │   ├── index.html
        │   ├── style.css
        │   └── images/
        └── history/
            ├── index.html
            ├── style.css
            └── images/
```

仅创建实际用到的目录和文件。单页项目也用 `gui/pages/<page>/index.html`、`style.css` 和对应控制器。增加第二页时复用已有的宿主布局、主题与通用控件。只有在需要自定义按键时才创建 `inputs.xml` 并在 CfgMods 中注册。没有图像、实体或动作时省去相应目录。项目中已有面板的小修保留原路径。

## 目录职责

| 文件或目录 | 职责 |
| --- | --- |
| `$PBOPREFIX$`、`config.cpp` | PBO 虚拟前缀与插件配置。业务插件在 `CfgPatches.requiredAddons[]` 的原依赖中追加 `"DZWebView"`，保留原有脚本注册。多业务 Mod 共用同一份核心依赖 |
| `Scripts/3_Game/` | 按需要拆分配置类型、共享数据结构和常量。避免在这里引用 5_Mission 的菜单类 |
| `Scripts/4_World/` | 按需要实现游戏实体与玩家交互动作。页面样式和控件只由界面层管理 |
| `Scripts/5_Mission/MissionGameplay.c` | 注册菜单、处理打开入口。已有入口就合并进去，复用其按键和打开条件 |
| `Scripts/5_Mission/UI/<Panel>/` | 每个独立业务面板有对应控制器。持有视图，协调加载、事件、数据绑定、既有业务接口和页面清理。一个菜单内的多个子页面可共用宿主和菜单 ID |
| `gui/layouts/webview.layout` | DayZ 原生宿主布局。给 WebView 提供有尺寸的 FrameWidget，按布局中的真实控件名查找 |
| `gui/shared/css/base.css` | 盒模型、默认边距、文字基础规则 |
| `gui/shared/css/theme.css` | 在 `:root` 上集中定义颜色、字号、圆角、间距变量。可用 `--ui-font: "Microsoft YaHei", sans-serif` 并在 `body` 设置 `font-family: var(--ui-font)`。显示微软雅黑需加载 `DZFonts.pbo` |
| `gui/shared/css/components.css` | 可复用的按钮、输入框、卡片、标签、列表外观和状态 |
| `gui/shared/css/animations.css` | 可复用过渡、关键帧、入场和呼吸动效。脚本切换状态类，避免逐帧重画页面 |
| `gui/pages/<page>/index.html` | 页面结构、模板、文本绑定和命名动作。正式页面单独保存为 UTF-8 文件，不在脚本中拼接整页或运行 JavaScript |
| `gui/pages/<page>/style.css` | 本页布局、局部样式与响应式调整。优先用本页根类限制选择器范围 |
| `gui/pages/<page>/images/` | 本页专用贴图。公共图标和背景分别归入 `gui/shared/images/icons/` 与 `gui/shared/images/backgrounds/` |

## 命名与对应关系

| 对象 | 格式 | 示例 |
| --- | --- | --- |
| 页面目录 | 小写短横线 | `trade-history` |
| CSS 类名 | 小写短横线 | `.product-card` |
| HTML ID 与模板 ID | 小写短横线，页内唯一 | `product-list`、`product-row`、`product-$index` |
| CSS 自定义属性 | 双短横线后接小写短横线 | `--color-primary`、`--radius-medium` |
| 动作键 | 小驼峰 | `purchaseItem` |
| 文本绑定键 | 点分层级 | `{{player.balance}}`、`{{item.$index.name}}` |
| 控制器目录 | 页面名对应的大驼峰 | `TradeHistory` |
| Enforce 类名与文件名 | 项目简称或前缀加大驼峰，文件名与类名一致 | `YuTradeHistoryMenu.c` |
| 脚本成员 | `m_` 加大驼峰 | `m_WebView` |
| 图片 | 小写下划线，保留 DayZ 贴图后缀 | `shop_banner_co.paa`、`close_icon_ca.paa` |

例如 `gui/pages/trade-history/index.html` 对应 `Scripts/5_Mission/UI/TradeHistory/YuTradeHistoryMenu.c`。沿用项目既有类名前缀，避免与其他 Mod 重名。控件标签的 for 与 input 的 ID、动作属性与 RegisterAction、文本占位符与 SetData 使用完全相同的键。

## 页面资源引用

`gui/pages/trader/index.html` 按下列顺序链接实际存在的样式表。页面样式最后加载。共享文件相对于页面上溯两层，避免使用 `@import`。未创建某个公共文件时同时省略对应的 link。

```html
<!doctype html>
<html lang="zh-CN">
<head>
  <meta charset="utf-8">
  <link rel="stylesheet" href="../../shared/css/base.css">
  <link rel="stylesheet" href="../../shared/css/theme.css">
  <link rel="stylesheet" href="../../shared/css/components.css">
  <link rel="stylesheet" href="../../shared/css/animations.css">
  <link rel="stylesheet" href="style.css">
</head>
<body>
  <main class="trader-page">
    <h1>交易市场</h1>
    <p>余额 {{player.balance}}</p>
    <section id="product-list"></section>
    <button type="button" class="btn btn-primary" data-action="purchaseItem">购买</button>
  </main>
</body>
</html>
```

在控制器中用 PBO 虚拟路径创建宿主并加载。以下片段使用示例中的 `FieldHost`，实际项目使用相应布局名。`OnPurchaseItem` 由控制器实现，签名为 `void OnPurchaseItem(DZWebEvent e)`。

```cpp
layoutRoot = g_Game.GetWorkspace().CreateWidgets("YuTrader/gui/layouts/webview.layout");
m_WebView = new DZWebView(layoutRoot.FindAnyWidget("FieldHost"));
m_WebView.RegisterAction("purchaseItem", ScriptCaller.Create(OnPurchaseItem));
if (!m_WebView.LoadFile("YuTrader/gui/pages/trader/index.html"))
    Print(m_WebView.GetLastError());
```

- 页面内 img 的路径相对 HTML，独立样式表的 `url()` 相对该 CSS 文件。页面自己的图用 `images/shop_banner_co.paa`。同一张公共图标在页面中写 `../../shared/images/icons/coin_ca.paa`，在 `gui/shared/css/components.css` 中写 `../images/icons/coin_ca.paa`。
- 页面短片放 `gui/pages/<page>/videos/`，共享短片放 `gui/shared/videos/`，海报沿用 `images/`。本地打包保留 `.mp4` 和同名可选 `.srt`。远程视频放入站点的同一相对目录。服务提供清单和视频分块响应，分段模式只需保留源 MP4，服务端按需生成可播放的片段。播放器控制留在宿主脚本。
- 页面只负责界面交互。状态和操作通过控制器接入真实业务层。仅将可信模板传给片段接口，外部数据用 `SetData`。常规布局和动效通过 CSS 实现。
- 打包规则要保留嵌套目录及 `.html`、`.css`、`.layout`、`.paa` 资源，确保脚本模块包含新控制器。内置 [FieldPanel](../assets/FieldPanel/) 展示了最小的实际目录和文件引用关系。

## 远程页面的目录

仅在需要远程下发时，将站点的 `gui/pages/<page>/` 和 `gui/shared/` 放进项目已有的 HTTP 服务根目录。保留上面的相对结构。公共样式按原顺序链接。没有既有服务时可以从 [后端模板](../assets/Remote/) 复制到项目的 `tools/remote/`。DayZ 菜单、`webview.layout`、权限和业务回调留在本地 Mod。

- 页面文件为 `index.html` 和 `style.css`，可选的 `actions.json` 也放在该页目录，由 `<link rel="dz-actions" href="actions.json">` 声明。远程页面内部使用 `ui.*` 数据键，宿主持有的数据用其他前缀。动作名与本地注册名冲突时，本地优先。
- 私有图片用 `images/`，共享图片用 `gui/shared/images/`。HTML 和 JSON 中的图片相对 HTML，独立 CSS 的 `url(...)` 相对对应的 CSS。标记保留 PNG、JPEG、WebP 或 PAA 原路径，站点提供附加 `.dzw.json` 的响应。建议明确图片宽高。需要运行时切换的图片先在页面、CSS、动作或 `preload` 中声明。
- 配套资源服务会按公开文件内容生成版本清单。入口 URL 保持固定，保留 `__dzw_manifest` 和 `__dzw_v` 查询参数。新的资源版本由 `LoadURL` 检查。客户端缓存写到 `$profile:DZWebView`，不进源码、PBO 或 HTTP 站点。详见[增量更新](REMOTE.md#持久缓存和按文件更新)。
- 控制器在初始化时订阅一次 `GetOnURLLoaded()`，再调用 `LoadURL`，完成后才查新页元素。加载中由核心显示骨架屏或刷新指示条，避免另建全白遮罩。仅开放所需的命名回调。协议、限制和示例见 [远程页面](REMOTE.md)。
