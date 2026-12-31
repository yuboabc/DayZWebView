# CSS 兼容性与布局

本章按当前渲染器实际读取的声明列出能力。可以画出来的属性、只能解析的字符串、浏览器提供的功能要分开判断。未知属性可能静默无效。无效选择器、不支持的规则或声明语法错误可能让整个页面加载失败。写小写属性和值，简写各项以空格分隔。

## 选择器、层叠与媒体条件

| 类别 | 可用写法和边界 |
| --- | --- |
| 基础 | `*`、标签、`.item`、`#job0`，例如 `button.item#job0`。多个选择器用逗号分隔 |
| 组合 | 空格表示后代，`>` 直接子代，`+` 紧邻的下一个元素，`~` 后续兄弟。文本节点不占元素序号 |
| 属性 | `[hidden]` 检查存在。`[type="text"]` 精确匹配，`[class~="busy"]` 词匹配，`[data-id^="a"]` 前缀，`[data-id$="7"]` 后缀，`[title*="岸"]` 子串。另有竖线加等号的语言前缀匹配，见下方示例。属性值按原字符串匹配 |
| 交互 | `:hover`、`:active`、`:focus`、`:focus-within`、`:placeholder-shown`、`:disabled`、`:enabled`、`:checked`。enabled 针对未禁用的输入或可激活节点。placeholder-shown 检查有 placeholder 且值为空的 input |
| 位置 | `:root` 匹配文档下的顶层元素，`:empty` 检查没有子节点且自身文本为空。`:first-child`、`:last-child`、`:only-child`、`:nth-child()`、`:nth-last-child()` 及 `:first-of-type`、`:last-of-type`、`:only-of-type`、`:nth-of-type()`、`:nth-last-of-type()`。从 1 计数，支持整数、odd、even 和 `2n+1` 等表达式 |
| 条件 | `:is(.a, .b)`、`:not([disabled], .busy)`、`:where(button, input)` 接收复合选择器列表。参数中避免放后代或兄弟关系。:where 参数权重为零，:is 和 :not 取参数中最高权重 |
| 生成内容 | 样式表末尾可用 `::before`、`::after`，也识别单冒号形式。`content` 支持引号字符串、空字符串、`attr(data-count)` 及其拼接。none 和 normal 关闭生成。不能用 QueryIDs 取得生成盒 |

```css
:root { --accent: #80e9c7; }
[lang|="zh"] .title { color: var(--accent, var(--fallback, white)); }
#jobs > button:nth-child(odd):not(:disabled) { background: #183036; }
#jobs > button::after { content: "  ·  " attr(data-count) " 件"; }
input:checked + label { color: var(--accent); }
```

- 相同优先级后写覆盖先写。先应用匹配规则，再应用行内样式，`!important` 可覆盖普通声明。自定义属性 `--name` 区分大小写并沿祖先查找，`var()` 支持嵌套回退，无法解析的值会跳过。使用 `SetStyleProperty("page", "--accent", "#f0cf8a")` 可更新一个子树的主题。
- 默认继承多项文字样式、列表标记、visibility 和 pointer-events。部分字体声明支持显式 inherit。避免将 initial、unset、revert 或 inherit 当作所有属性通用的重置方式，需撤销行内覆盖时用 `SetStyleProperty(id, name, "")`。
- 伪元素可以参与普通流、Flex、Grid、绝对定位或固定定位。生成文字不会解析成 HTML，不计入 GetText 和结构序号。img、item-preview、player-preview、dayz-map、canvas、video、input、br、hr 及 display 为 table、table-row、table-row-group 的节点不生成。需装饰时放到外层容器。
- 识别 `/* 注释 */`、`@media`、`@font-face`、`@keyframes`、`@-webkit-keyframes`，跳过 `@charset`。不使用 `@import`、`@supports`、`@layer`、通用 CSS 嵌套、`:has()`、`:focus-visible`、`::placeholder` 或 `::marker`。

```css
.panel { width: min(92vw, 880px); margin: 0 auto; padding: clamp(12px, 2vw, 28px); }
@media screen and (max-width: 640px), (max-height: 400px) {
  .panel { width: 100%; padding: 10px; }
}
@media (orientation: landscape) and (min-width: 900px) {
  .panel { display: grid; grid-template-columns: 1fr 2fr; gap: 16px; }
}
```

媒体查询测量 **WebView 宿主视口**。支持 screen、all、only、and、逗号分组和嵌套 @media，条件包括 width、height、min-width、max-width、min-height、max-height、orientation。媒体长度用 px、em、rem 或 0，其中 em 和 rem 固定为 16px。宽大于高为 landscape，其余为 portrait。不会读取浏览器设备特性、系统主题或 prefers-reduced-motion，需自行切换类名。

## 数值、单位和颜色

| 内容 | 写法 |
| --- | --- |
| 长度 | `px % em rem vw vh vmin vmax`，许多长度也可写无单位像素。em 跟随字号，rem 以顶层 html 的字号计算，初始为 16px。视口单位以宿主大小计算 |
| 计算 | `calc((100% - 24px) / 2)`、`min(80vw, 600px)`、`max(14px, 1.2vw)`、`clamp(14px, 2vw, 22px)`。四则运算符两边均留空格，乘除用无单位系数。百分比高度需要可确定的参照高度 |
| 颜色 | `#RGB`、`#RGBA`、`#RRGGBB`、`#RRGGBBAA`，透明度写在最后。`rgb(32, 64, 96)`、`rgba(32, 64, 96, .8)`、`rgb(20% 40% 60% / 70%)`、`hsl(160deg 60% 50%)`、`hsla(.5turn, 60%, 50%, .8)` |
| 颜色关键字 | `transparent currentcolor black white red green blue gray grey yellow silver orange lime navy maroon purple olive aqua cyan teal fuchsia magenta`。currentcolor 取该位置传入的回退颜色，复杂主题建议用显式颜色或变量 |
| 其他单位 | 时长使用 s 或 ms，角度常用 deg、rad 和 turn，网格剩余空间用 fr。避免 pt、ch、ex、dvh、完整浏览器颜色库或其他未列出的单位 |

## 盒模型、定位和滚动

| 属性 | 实现范围 |
| --- | --- |
| `display` | block、inline、inline-block、none、flex、inline-flex、grid、inline-grid、list-item、table、table-row-group、table-row、table-cell。简单行内文本可连续排版，复杂行内控件作为整体。列表和表格优先使用对应 HTML 标签 |
| `box-sizing` | 默认 border-box，也可用 content-box。内容区还要扣除内边距与边框，过小的声明尺寸可能被撑大 |
| `width height min-width min-height max-width max-height aspect-ratio` | 可用长度、百分比、auto 及数值函数。aspect-ratio 写 `16 / 9` 或单个正数，保留一轴自动尺寸。百分比高度不要依赖高度尚未确定的祖先 |
| `margin padding` | 1 至 4 值和四向长属性，后缀为 top、right、bottom、left。百分比参照父宽。块级水平居中用明确宽度配 `margin: 0 auto`。无外边距折叠，内边距非负 |
| `position left top right bottom inset` | 常规流为默认。relative 只应用 left/top 偏移。sticky 用 top 吸附。absolute 相对直接父级内容区，fixed 相对当前 WebView 视口。后两者均支持四向偏移，左右或上下同时给出可拉伸自动尺寸。inset 按上右下左展开 |
| `z-index visibility pointer-events` | 普通节点在同父控件间按整数排序，固定浮层在当前视图内跨容器排序。`visibility: hidden` 保留布局，visible 恢复。装饰和提示可用 `pointer-events: none`，auto 恢复 |
| `overflow overflow-y` | overflow 映射为单值 overflow-y。visible、hidden、clip、auto、scroll。后两种启用纵向滚动，先限制 height 或 max-height。根文档默认允许纵向滚动。无横向滚动 |
| `scroll-snap-type scroll-snap-align` | 容器支持 `y mandatory` 或 `block mandatory`。直接子项可取 start、center、end。配合 `scroll-padding-top` 和 `scroll-margin-top` 留出顶部空间 |
| `content-visibility` | 在滚动容器的**直接子项**上用 auto。当前保留可视区上下各约四分之一视口的缓冲以及持有焦点的子树。离屏节点可能释放 Widget，文档节点、输入状态和布局计算仍保留 |

```css
#jobs { max-height: 55vh; overflow-y: auto; scroll-padding-top: 36px; }
#jobs > header { position: sticky; top: 0; z-index: 2; background: #152227; }
#jobs > article { content-visibility: auto; scroll-margin-top: 4px; }
```

```cpp
m_WebView.ScrollIntoView("job18", "start");
float offset = m_WebView.GetScrollTop("jobs");
m_WebView.ScrollTo("jobs", 0);
```

## 固定浮层

让角标随卡片滚动时用 `position: absolute`。要让菜单脱离列表裁剪、提示覆盖地图，或让两个不同容器里的窗口互相置顶，用 `position: fixed`。定位范围是当前 WebView，外部宿主、其他视图和游戏菜单的顺序由宿主控制。

固定元素以视口宽高计算定位偏移和尺寸百分比，不占父级布局空间，不增加滚动范围或吸附点。祖先的滚动、裁剪与缩放不会移动或缩放浮层。DOM 归属、样式继承、祖先显隐和透明度仍生效。放在 `content-visibility: auto` 列表行内的浮层会随行回收，需要常驻的菜单可放到列表外并用按钮 ID 定位。

### 预设层级

使用 `z-index: var(--dzw-layer-dialog)` 或整数。非负固定浮层在普通页面上方，负值在内容后方。数值越大越靠前，同值默认后挂载者在前。仅需要在同级中切换前后时调用 `BringLayerToFront`。

| CSS 变量 | 默认值 | 典型用途 |
| --- | ---: | --- |
| `--dzw-layer-background` | 0 | 固定层背景 |
| `--dzw-layer-content` | 100 | 内容与预览 |
| `--dzw-layer-navigation` | 1000 | 导航 |
| `--dzw-layer-popup` | 5000 | 普通弹窗 |
| `--dzw-layer-backdrop` | 6000 | 对话框遮罩 |
| `--dzw-layer-dialog` | 7000 | 对话框 |
| `--dzw-layer-dropdown` | 8000 | 下拉菜单 |
| `--dzw-layer-context-menu` | 9000 | 右键菜单 |
| `--dzw-layer-tooltip` | 10000 | 悬停提示 |

省略固定层的 `z-index` 或写 `auto` 时取 5000。内置变量在 `var()` 查找不到页面声明时生效。例如在 `:root` 覆盖 `--dzw-layer-popup`，只影响显式引用该变量的声明。组件未实现浏览器完整的层叠上下文。不要直接修改原生 Widget 的 `SetSort` 或把 `GetSort()` 当成 CSS 数值。

### 在有裁剪的工具栏里打开菜单

```html
<div id="toolbar">
  <button type="button" id="more" data-action="openMenu">更多</button>
  <div id="menu" hidden>
    <button type="button" id="close-menu" data-action="closeMenu">关闭</button>
  </div>
</div>
<div id="tip" hidden>查看物品详情</div>
```

```css
#toolbar { height: 48px; overflow: hidden; }
#menu, #tip {
  position: fixed;
  padding: 10px;
  background: #202938;
  color: #fff;
  border-radius: 6px;
}
#menu { width: 220px; z-index: var(--dzw-layer-dropdown); }
#tip { width: 180px; z-index: var(--dzw-layer-tooltip); pointer-events: none; }
```

在持有 `ref DZWebView m_View` 的控制器内，创建视图后调用一次 `RegisterMenuActions()`。按钮激活时显示并定位菜单。下方空间不足且上方更宽裕时，菜单会向上展开。

```cpp
void RegisterMenuActions()
{
    m_View.RegisterAction("openMenu", ScriptCaller.Create(OpenMenu));
    m_View.RegisterAction("closeMenu", ScriptCaller.Create(CloseMenu));
}

void OpenMenu(DZWebEvent e)
{
    m_View.SetVisible("menu", true);
    if (!m_View.PlaceLayerAt("menu", "more", 6))
        m_View.SetVisible("menu", false);
}

void CloseMenu(DZWebEvent e)
{
    m_View.SetVisible("menu", false);
}
```

`PlaceLayerAt` 只定位一次，滚动或移动锚点后按需重调。跟随鼠标的 `tip` 使用“浮层接口”中的 `MoveTip` 示例。模态对话框可分别给遮罩和窗口设置 `position: fixed`，遮罩用 `inset: 0` 与 `var(--dzw-layer-backdrop)`，窗口用 `var(--dzw-layer-dialog)`。宿主处理焦点限制、Esc 和游戏输入。

## Flex、Grid、列表和表格

| 属性 | 用法与差异 |
| --- | --- |
| `flex-direction flex-wrap flex-flow` | row、row-reverse、column、column-reverse。nowrap、wrap、wrap-reverse。可组合成 `flex-flow: row wrap` |
| `flex flex-grow flex-shrink flex-basis` | 默认 grow 0、shrink 1、basis 自动。可写 `flex: 1`、`flex: 0 0 180px`、auto、none、initial。复杂 basis 宜写长属性。grow 和 shrink 不取负值 |
| `gap row-gap column-gap order` | gap 的第一个值是行间距，第二个是列间距，仅给一值则相同。order 用整数控制 Flex/Grid 子项布局次序，不改查询与键盘导航顺序 |
| `justify-content align-content` | 常用 start、end、center、space-between、space-around、space-evenly。Flex 可写 flex-start、flex-end，align-content 还可用 stretch。分配剩余空间需要可确定尺寸 |
| `align-items align-self` | start、end、center、stretch，Flex 也可用 flex-start、flex-end。子项 auto 使用父容器规则。Flex 支持 auto 外边距。没有完整基线对齐 |
| `justify-items justify-self` | Grid 内使用 start、center、end、stretch，子项覆盖容器默认值。Flex 主轴用 justify-content 或自动外边距 |
| `place-items place-self place-content` | 依次展开为 align-* 和 justify-*。单值复制到两轴，双值先纵向对齐再横向对齐的写法适合 Grid |
| `grid-template-columns grid-template-rows grid-auto-rows` | 长度、百分比、fr、auto、`repeat(3, 1fr)`、`repeat(auto-fit, minmax(160px, 1fr))`、auto-fill。省略列模板时为单列 1fr。min-content、max-content 走简化的自动轨道测量。minmax 建议用确定的最小长度与 fr 上限 |
| `grid-auto-flow` | 按行放置。dense 或 row dense 从头回填空格。没有按列自动流。auto-fit 还受项目数量限制，repeat 的次数上限为 1000 |
| `grid-column grid-row` | 行列从 1 起，支持负线号、单独起点、`1 / 3`、`span 2`、`2 / span 2`。长属性为 grid-column-start、grid-column-end、grid-row-start、grid-row-end。没有命名区域、subgrid 或隐式自动扩列 |
| `list-style list-style-type` | list-style 映射到标记类型。li 可用 disc、circle、square、decimal、none。summary 自带开合标记，none 隐藏，必要时另改 padding-left |
| `table-layout border-spacing border-collapse` | table-layout 用 auto 或 fixed。border-spacing 一值或水平、垂直两值。collapse 把间距设为零，不合并冲突边框。td/th 的 colspan 支持正整数，同一行按最高单元格排版，未实现跨行 |

```css
.cards {
  display: grid;
  grid-template-columns: repeat(auto-fit, minmax(180px, 1fr));
  grid-auto-rows: 132px;
  gap: 12px;
}
.cards > article { display: flex; flex-direction: column; gap: 8px; padding: 14px; }
.cards button { margin-top: auto; }
.cards .wide { grid-column: 1 / -1; }
@media (max-width: 420px) {
  .cards { grid-template-columns: 1fr; grid-auto-rows: auto; }
}
```

## 中文、排版与文字装饰

| 属性 | 用法与差异 |
| --- | --- |
| `color font-size line-height` | 初始白色、16px、1.35。字号和最终行高取整。normal 约为 1.35 倍。无单位行高随子元素字号变化，有单位的行高按已计算值继承 |
| `font-weight font-style font` | normal、bold、bolder 和 600 及以上字重切换原生粗体。斜体写 italic。简写如 `font: italic 700 18px/1.5 sans-serif`，只解析字重、样式、大小和行高。字体名请单独写 `font-family` |
| `font-family` | 默认 `sdf_NotoSansCJK-Light28`。支持 DZFonts 资源名、[页面字体注册](#字体注册)、继承、逗号列表和 `var()` |
| `text-align vertical-align` | 常用 left、center、right、end。普通文本居中可用 vertical-align: middle，按钮文字与表格单元格有居中处理。容器内多个子控件的垂直对齐优先用 Flex |
| `white-space word-break` | normal、nowrap、pre、pre-wrap、pre-line、break-spaces。`word-break: break-all` 允许词内截断。中文有标点避让。需要完全保留空白的文本优先放在 pre 中 |
| `text-overflow line-clamp -webkit-line-clamp` | 单行省略需 nowrap、裁剪和有限宽度。多行用正整数限行，-webkit-line-clamp 同时存在时优先。把声明放在实际文本叶子上 |
| `letter-spacing text-transform text-decoration` | 字距取整，非零时逐字排布。英文支持 uppercase、lowercase。装饰支持 none、underline、line-through 和两者组合 |
| `text-shadow -webkit-text-stroke` | 单层文字阴影如 `0 1px 2px #0008`，描边如 `1px #101820`。效果受原生文字控件限制，避免紧贴裁剪边缘 |

```css
.title { white-space: nowrap; overflow: hidden; text-overflow: ellipsis; }
.description { line-height: 1.5; line-clamp: 3; }
```

### 字体注册

将同名的 `.fnt` 和 `.edds` 放在已挂载的 `DZFonts/gui/fonts/` 下。核心首次使用字体时扫描这一层目录，之后按文件名直接查找。例如 `extra_ui.fnt` 和 `extra_ui.edds` 可用 `font-family: extra_ui`。通过 `DZWFonts.Available()` 取得按名称排序的文件名列表，不含扩展名和别名。更新字体包后重启客户端。

| 资源名 | 可直接写入 `font-family` 或 `local()` 的名称 |
| --- | --- |
| `dz_pingfang` | `dz_pingfang`、`PingFang SC`、`PingFang`、`苹方`、`苹方-简`、`平方` |
| `dz_ms_yahei` | `dz_ms_yahei`、`Microsoft YaHei`、`微软雅黑`、`YaHei`、`msyh` |

以下示例为正文指定苹方，缺少资源时使用微软雅黑。别名只在当前页面中生效。每条规则依次尝试 `src` 中的来源。重名时取最后一条匹配当前 `@media` 条件且资源可用的规则。

```css
@font-face {
  font-family: "Panel Body";
  src: url("/DZFonts/gui/fonts/dz_pingfang.fnt"), local("Microsoft YaHei");
}
@font-face {
  font-family: "Panel Title";
  src: url("../fonts/heading.fnt");
}
:root { --ui-font: "Panel Body", sans-serif; }
body, input { font-family: var(--ui-font); }
.title { font-family: "Panel Title", var(--ui-font); font-size: 24px; }
.system-text { font-family: initial; }
```

- `url()` 使用已挂载模组的资源路径，可省略 `.fnt`。例如 `/MyMod/gui/fonts/heading.fnt` 需要与 `heading.edds` 在同一目录。以 `/` 开头表示 PBO 根路径，`./` 和 `../` 按声明所在样式表的目录解析。无前导斜杠的路径优先尝试完整虚拟路径，再尝试相对路径。
- `local()` 查找已加载的 DZFonts 文件名或别名。远程页面只可引用该目录已识别的资源。组件不读取 Windows 已安装的字体、磁盘绝对路径或网络字体。TTF、OTF 和 WOFF 需要事先制作为 DayZ 字体资源。
- 原生控件在创建时确定字体。核心自带苹方和雅黑的文字与输入框布局。首次使用其他资源时，会在 `$profile:DZWebViewFonts/` 下按路径生成两份布局文件，后续控件复用它们。无法写入时继续匹配后续字体族。字形表和贴图始终留在原模组中。
- 使用独立的 `font-family` 声明。注册只读取 `font-family` 和 `src`。粗体与斜体由控件渲染，如需单独指定某款字重的资源，可为其注册独立名称。普通文本、按钮文字、输入框、占位符和有序列表编号都可以使用。画布指令、地图标记和原生视频控件使用各自的字体。
- 未声明时继承父级。`inherit` 和 `unset` 也继承父级，`initial` 恢复游戏原字体。字体列表从左向右匹配，跳过未知名称。`Noto Sans CJK`、`sans-serif`、`system-ui`、`serif` 和 `monospace` 都选用游戏原字体。没有匹配名称时同样回退到原字体。切换以整个元素为单位，不会逐字补齐字库缺字。
- 运行时可以调用 `view.SetStyleProperty("title", "font-family", "PingFang SC");`。传空字符串移除行内声明，重新应用样式表和继承规则。

### 微软雅黑

已有 `.panel { font-family: "微软雅黑"; }` 继续生效。加载的 `DZFonts.pbo` 只提供雅黑时，可沿用上述带回退的注册方式。原生布局也可直接引用 `font "DZFonts/gui/fonts/dz_ms_yahei"`，不用加扩展名。

## 背景、贴图、边框与圆角

| 属性 | 用法与差异 |
| --- | --- |
| `background background-color background-image` | 单层纯色、linear-gradient 或 url。纯色 background 会清除背景图。单层 url 可用 `background: url(images/map_co.paa) center / cover no-repeat`。要分别控制颜色和图像时写长属性，不做平铺 |
| `background-size background-position` | 推荐 cover 或 contain，位置用 center、left、right、top、bottom、百分比或 px，可写两轴。不实现浏览器多背景和通用长度型尺寸语法 |
| `object-fit object-position` | img 支持 fill、contain、cover、none、scale-down。位置按剩余空间计算，默认居中。建议给图像预留明确宽高。img 的 color 会乘到原图上 |
| `border border-top border-right border-bottom border-left` | 例如 `1px solid #527572`。实线，可用 none 或 hidden 关闭。无虚线、点线或双线绘制 |
| `border-width border-style border-color` | 1 至 4 值按上右下左展开。可用四向长属性，如 `border-left-width`、`border-bottom-style`、`border-top-color`。边宽取整 |
| `border-radius` | 1 至 4 值，顺序为左上、右上、右下、左下。也可写 border-top-left-radius、border-top-right-radius、border-bottom-right-radius、border-bottom-left-radius。百分比按短边计算，单角最大为短边一半，不支持斜杠分轴椭圆 |
| `box-shadow` | 一层外阴影，偏移 X、偏移 Y、模糊、扩展、颜色，如 `0 4px 12px 0 #0005`。不支持 inset 和多层阴影 |
| `opacity accent-color` | opacity 可用 0 至 1 或百分比，与父级按绘制项相乘。accent-color 设置选中控件底色，显式 background-color 可覆盖它 |

```css
.panel {
  background: linear-gradient(135deg, #16232c 0%, #214a44 55%, #142e2c 100%);
  border: 1px solid #46746a;
  border-radius: 12px 24px 12px 24px;
  box-shadow: 0 5px 14px #0005;
}
.bar { background: linear-gradient(to right, #74dab3 0% 65%, #35424b 65% 100%); }
```

`linear-gradient()` 至少需要两个色标，可省略方向，或用 `to right`、`to bottom left` 这类方向及 deg、rad、turn。色标位置支持百分比和 0，也可给单个色标两个位置。中间未指定的位置会均分。没有径向渐变、锥形渐变和重复渐变。

一个渐变背景使用一张 CanvasWidget，在画布内插值绘制色带并合并相邻同色区域。边框和底色圆角可在该画布完成。静态画面可复用，尺寸和颜色不断变化时可能重画。斜向渐变、阴影、透明叠加与浏览器存在差异。

父级圆角不会对所有子控件做圆角裁剪。贴边图片需要相应圆角，本地图片的圆角显示可能增加条带控件。`set:` 图集保留原始 UV。文字、编辑框和命中区域仍受原生控件及像素取整影响。

`item-preview` 和 `player-preview` 按扣除边框和内边距后的内容区定位，跟随元素缩放和透明度。模型按矩形裁剪，`border-radius` 负责背景与边框。建议用 `padding` 为圆角留出空间。调整角色模型大小用 `data-zoom`，水平朝向用 `data-yaw`。

`video` 按 HTML 宽高计算比例，CSS 负责实际显示区域。默认等比完整显示。`object-fit` 可选 `contain`、`cover`、`fill`、`none`、`scale-down`，用 `object-position` 对齐。画面按内容区矩形裁剪。游戏内全屏强制等比居中，退出后恢复页面设置。

`dayz-map` 同样使用矩形内容区，可直接作为 Flex 或 Grid 子项。用 `width` 和 `height` 控制地图在面板中占用的尺寸，用 `data-scale` 控制地图内显示的范围。地图上方的纯装饰层建议设置 `pointer-events:none`，以保留选点和拖动。

`canvas` 的绘制区域扣除内边距和边框，按矩形裁剪。HTML 的正整数宽高确定逻辑坐标，CSS 宽高确定显示区域。两者宽高比不同时，图形坐标沿两轴独立缩放，线宽和文字按较小倍率缩放。CSS `opacity` 同时影响图形、图片和文字。圆角背景需要为绘图留白。

## 变换和动效入口

`transform`、`scale`、`transform-origin`、`transition`、`animation` 与相应长属性见“动画、过渡与变换”章节。静态布局可用的属性多于动画能插值的属性。未列出的 CSS 功能先查实现，再决定是否使用。不要直接复制浏览器框架生成的整份样式表。
