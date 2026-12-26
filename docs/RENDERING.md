# 绘制与性能

## 渐变与动画开销

每个渐变背景使用一个 `CanvasWidget`。引擎解析 `linear-gradient()` 的方向和色标，用预乘透明度插值。纵向和横向渐变按行或列绘制并合并连续同色带，斜向渐变沿垂直于渐变轴的方向画色带。边框与圆角在同一张画布处理。静态背景复用画布，透明度改变时沿用色标位置。尺寸或实际颜色变化仍会触发重画，大面积渐变连续缩放比移动一张现成图片耗时。

动画使用 DayZ GUI 更新队列，每帧按实际经过的秒数采样。普通图片的常用适配模式和动态纯色圆点保留小数坐标，圆点和圆形光晕使用共享的灰度距离遮罩。按钮命中与裁剪边界按像素对齐。宿主进入后台或游戏帧率下降时，连续两次绘制之间的距离会变大。

## 画布的绘制顺序与开销

`DZWebCanvas` 记录逻辑坐标下的图元。连续图形共享一个 `CanvasWidget`。文字使用中日韩字体的 `TextWidget`，图片使用 `ImageWidget`。例如先画折线、再画文字、最后画高亮点，会按相同顺序得到两层原生画布和一个文字控件。把能放在一起的图形连续绘制，可以减少控件数。

圆环、圆弧、实心圆、直线、折线和三次贝塞尔曲线默认抗锯齿。每行沿纵向取 8 个样本，横向按实际覆盖宽度计算透明度，再把同色相邻像素合成一段。一次 `DrawPolygon` 或 `DrawBezier` 内重叠的线段先合并，半透明转角只着色一次。多次独立绘制仍按调用顺序叠加。抗锯齿作用于画布图形，`DrawImage` 的清晰度取决于原图和显示尺寸。

可见画布追加指令时只绘制新内容。显示尺寸、透明度、文字缩放改变或窗口化列表重建时，自动按原顺序重绘。`Clear()` 清空逻辑指令、原生线条并隐藏文字和图片，同类控件可在下一次绘制中复用。动态图表按数据变化清空重绘，避免每帧反复追加历史数据。长折线优先用一次 `DrawPolygon(points, width, color, false)`。

## 原生地图的视野与标记

每个渲染出的 `dayz-map` 使用一个原生 `MapWidget`。地图由引擎绘制，普通重排、动画和窗口尺寸变化只更新内容区几何和交互状态，不重设中心或重复添加标记。隐藏节点保留控件，窗口化列表回收行前保存视野，行重新显示时恢复视野并重放 `AddMapMarker` 记录的标记。直接调用原生 `AddUserMark` 添加的标记不在这份记录中。

初次显示或尺寸变化后，原生地图可能暂时沿用旧的投影范围。组件等原生投影与新的内容区中心对齐后恢复视野。需要在加载回调中定位时使用 `SetMapView`，在画面稳定后再通过原生 `MapToScreen` 读取屏幕位置。中文等非 ASCII 标记文字用中日韩字体单独绘制，按原生图标的投影定位。清理时调用 `ClearMapMarkers`，可同时移除图标和文字。

## 原生预览的开销与释放

物品预览按类名创建一个仅在本机使用、禁用模拟且不持久化的展示实体。旋转同类物品时复用该实体，换类、清空、隐藏节点或释放视图时清理。物资清单可以只给选中项保留一个预览，其他行用名称和图标。

角色预览用原生 `PlayerPreviewWidget` 引用已有玩家。只在有角色预览的页面上检查手持物和直接穿戴的装备，间隔约 0.2 秒。隐藏节点或调用 `Show(false)` 时释放角色控件并保留绑定，显示后按需重建。列表回收行会释放对应控件，重新滚入后按节点状态恢复。请保存节点 ID，避免长期持有原生控件。

## 可复用写法

下面的卡片布局会随宿主宽度改变列数。只给滚动容器的直接子项加 `content-visibility: auto` 即可按可视范围建立和释放 Widget，保留节点、布局、选择器和输入值。该优化减少屏幕外控件数量，完整 DOM 和布局仍有成本。

```css
.products {
  display: grid;
  grid-template-columns: repeat(auto-fit, minmax(160px, 1fr));
  grid-auto-rows: 180px;
  gap: 12px;
  max-height: 70vh;
  overflow-y: auto;
}
.products > article {
  content-visibility: auto;
  padding: 14px;
  border: 1px solid #41615b;
  border-radius: 8px 20px 8px 20px;
  background: linear-gradient(135deg, #142c34, #185747);
}
.products > article::before {
  display: block;
  content: attr(data-count) " 件";
  color: #ffcf85;
}
@media screen and (max-width: 420px) {
  .products { grid-template-columns: 1fr; }
}
```

```cpp
m_View.SetAttribute("item0", "data-count", "5");
m_View.SetStyleProperty("item0", "border-color", "#ffd28b");
m_View.ScrollIntoView("item0", "center");
```

## 与桌面浏览器的差异

- 目标是游戏内的菜单、公告、列表、图文和表单。没有 JavaScript、浏览器 DOM、任意网页导航、网页字体、视频、iframe 或第三方前端框架运行环境。
- `<item-preview>` 与 `<player-preview>` 依赖 DayZ 客户端。浏览器只能对照布局，可用 `display: inline-block` 和明确宽高为模型留位。
- 不支持完整 CSS 规范。没有通用 CSS 嵌套规则、@import、:has()、命名网格区域、rowspan、固定定位、横向滚动、多层背景、滤镜或任意变换矩阵。暂未实现 select、textarea 和完整 HTML5 表单校验。
- 默认样式针对游戏 UI 设置。要与浏览器对照，建议显式设置 `* { box-sizing: border-box; margin: 0; padding: 0; }`，并写清行高、间距、控件颜色和尺寸。建议页面文件使用 UTF-8，外部 CSS 使用小写关键字。
- 文字使用 DayZ 的 `sdf_NotoSansCJK-Light28`，根据屏幕高度校正原生字号。字体粗细、字宽、按钮尺寸、插入光标和浏览器会有差异。非零字距为逐字定位，避免给长段落设置大范围字距。单行编辑依赖原生 EditBox。
- 圆角使用圆弧和透明覆盖率，半径上限为短边的一半，未实现椭圆半径。斜向渐变使用近似的像素方向。子元素溢出区域仍由原生矩形裁剪，建议给铺满容器的本地图片设置对应圆角。DayZ 的 `set:` 图集保留原生 UV，不做分条圆角。阴影和半透明子树采用近似绘制。
- 初次加载会解析、测量和绘制。后续更改合并处理，未改变的背景会复用绘制结果。动画更新活动节点和受影响的后代，不逐帧重排兄弟元素。大图圆角会增加图片条带控件，建议限制同屏大半径图片数量。
