# 动画、过渡与变换

希望鼠标移上按钮时变大、移开时恢复，用 `transition`。希望灯自动呼吸、图标反复运动、面板按多个时间点入场，用 `@keyframes` 配合 `animation`。二者都由 DayZ GUI 更新队列按经过的时间采样，不需要在 Enforce Script 里写逐帧循环。

## 三个可以直接用的效果

```html
<div id="lamp"></div>
<button id="tune" type="button">切换频道</button>
<div id="card" class="enter">已连接</div>
```

```css
/* 每两秒呼吸一次。0 秒和 2 秒相同，1 秒时最大最亮。 */
@keyframes breathe {
  0%, 100% { transform: scale(.75); opacity: .35; }
  50%      { transform: scale(1.2); opacity: 1; }
}
#lamp {
  width: 22px; height: 22px; margin: 12px;
  border-radius: 50%; background: #77ebc2;
  box-shadow: 0 0 10px #70ffc8aa;
  animation: breathe 2s ease-in-out infinite;
}
#lamp.paused { animation-play-state: paused; }
#lamp.reset { animation-name: none; }

/* 可中断的贝塞尔过渡。 */
#tune {
  transform-origin: center;
  background: #156354;
  transition: transform 320ms cubic-bezier(.34, 1.56, .64, 1),
              background-color 150ms ease-out;
}
#tune:hover { transform: scale(1.06); background: #248970; }
#tune:active { transform: scale(.97); }

/* 先给浏览器可理解的标准缓动，再给组件的弹性曲线。 */
@keyframes arrive {
  from { scale: .65; opacity: 0; }
  to   { scale: 1; opacity: 1; }
}
#card.enter {
  animation: arrive 700ms ease-out both;
  animation-timing-function: elastic(2.5, 6);
}
```

关键帧百分比表示一轮经过的时间比例。上例灯的 50% 是第 1 秒，和显示器帧率无关。渲染器分别计算每个属性的中间值。一个只声明 opacity 的中间点不会截断 transform 的插值。`from`、`to` 分别等价于 0%、100%。位置可写 0 到 100 的小数百分比，可逗号分组。相同位置的声明按顺序合并，缺失端点取基础样式，关键帧中的 `!important` 声明会被忽略。

## 属性、时序和默认值

| 属性 | 支持范围 |
| --- | --- |
| `transform` | `translate(x, y)`、translateX、translateY、rotate、rotateZ、scale、scaleX、scaleY。多个函数以空格分隔。位移百分比参照本元素宽高。角度支持 deg、rad、turn。translate3d 和 scale3d 仅取平面分量 |
| `scale` | 单值或两个空格分隔的值，如 `1.1`、`120% 80%`。与 transform 中的缩放相乘。负数压到零，零隐藏绘制并保持动画计时。无负比例镜像 |
| `transform-origin` | 默认中心。可写 `left top`、`center`、`50% 50%`、`8px 20px`。影响缩放和旋转。没有透视、斜切和通用矩阵插值 |
| `transition` | 一组按“属性 时长 曲线 延迟”书写，多组逗号分隔。长属性为 transition-property、transition-duration、transition-timing-function、transition-delay。默认 all、0s、ease、0s。none 停用。多条命中时后项优先，可用显式 0s 排除某属性 |
| `animation` | 推荐“名称 时长 曲线 延迟 次数 方向 填充 播放状态”。长属性可分开覆盖。多组用逗号分隔，短列表循环匹配，避免把方向或缓动关键字作为动画名 |
| `animation-name` | 默认 none。必须有同名且媒体条件匹配的关键帧定义，同名规则取最后一个匹配项。多个有效动画写同一属性时后项覆盖前项 |
| `animation-duration animation-delay` | 默认均为 0s。s、ms 均可。第一个时间为时长，第二个为延迟。负延迟提前进入播放进度，如 2s 动画配 -1s 从中点开始 |
| `animation-timing-function` | 默认 ease。可以在某个关键帧中设置从该点开始的下一段曲线 |
| `animation-iteration-count` | 默认 1，支持 0、非负整数、小数、infinite。`2.5` 表示两轮后再播放半轮 |
| `animation-direction` | 默认 normal。reverse 反向，alternate 正反往返，alternate-reverse 从反向起步 |
| `animation-fill-mode` | 默认 none。backwards 在延迟期间应用起始姿态，forwards 在有限轮次结束后保持结束姿态，both 同时开启。方向和小数轮次会影响结束姿态 |
| `animation-play-state` | 默认 running，paused 暂停并保留进度。相同名称的动画在重新计算样式时可延续进度 |

## 能插值的属性

| 改动 | 条件 |
| --- | --- |
| `transform scale opacity color` | 常规平移动画优先用 transform。几何值可过冲，颜色通道和透明度受限。透明度限定在 0 到 1 |
| `background-color border-color` | 纯色背景与已存在的边框，可用 1 至 4 个边框色。background 可以写纯色。无法逐帧插值渐变色标、贴图、圆角、阴影或边框宽度 |
| `left top` | 关键帧支持 `position: absolute` 和 `position: fixed`。百分比分别参照直接父级内容区和 WebView 视口。过渡读取前后位置，常规流移动优先用 translate |
| `width height` | 仅适合无文字、无子盒、非 input 的叶子，如独立进度条。受最小最大尺寸限制。需要缩放整个面板时改用 scale |

`transition: all` 只覆盖已实现的插值属性。没有对 display、布局间隙、网格轨道、font-size 或 CSS 自定义属性本身做通用插值。`transform` 和独立 `scale` 可分别占用不同动画通道，便于同时实现悬停和持续运动。过渡被中途改变目标时从当前画面继续。

固定浮层的 `width` 和 `height` 关键帧同样以视口为百分比基准，仍受上表的叶子节点限制。持续跟随鼠标用 `MoveLayer`，无需逐帧切换 CSS。要从手动位置回到样式指定的位置，先调用 `ResetLayerPosition`。窗口置顶使用 `BringLayerToFront`，`z-index` 不做插值。

## 曲线和控制

- 标准曲线有 linear、ease、ease-in、ease-out、ease-in-out 和 `cubic-bezier(x1, y1, x2, y2)`。x1 和 x2 在 0 到 1 内，y 可以超出区间形成过冲。没有 steps()。
- DZWebView 额外支持 elastic、elastic-out、elastic-in、elastic-in-out 和 `elastic(振荡次数, 衰减次数)`。默认 2.5 次振荡、7 次振幅减半。第二个数越大，回弹越快平息。普通浏览器可使用前一条标准声明作为回退。

```cpp
void PauseLamp(bool paused)
{
    m_WebView.SetClass("lamp", "paused", paused);
}

void ReplayLamp()
{
    m_WebView.SetClass("lamp", "reset", true);
    m_WebView.Refresh();
    m_WebView.SetClass("lamp", "reset", false);
    m_WebView.SetClass("lamp", "paused", false);
}

void PreviewLampMiddle()
{
    m_WebView.SetClass("lamp", "reset", true);
    m_WebView.Refresh();
    m_WebView.SetClass("lamp", "reset", false);
    m_WebView.SetStyleProperty("lamp", "animation-delay", "-1s");
    m_WebView.SetClass("lamp", "paused", true);
}
```

从预览回到正常开头前，先用 `m_WebView.SetStyleProperty("lamp", "animation-delay", "");` 移除负延迟，再调用 `ReplayLamp()`。中间的一次 Refresh 让渲染器真正看到动画被移除。连续两次改类而不刷新会被合并。无限循环恰好跨过 100% 时进入下一轮，要查看单轮末帧可临时改为一次播放配 forwards。

## 平滑度与成本

- 缩放保留原有换行和布局，父级会带动子项，周围兄弟不会逐帧让位。给放大的内容预留边距。原生命中、裁剪和字形存在像素取整，文字按较小缩放轴取字号，编辑框受原生控件限制。
- 平移或缩放简单元素通常比不断重绘大面积渐变、圆角贴图和改变布局尺寸更合适。避免在每次 GUI 更新中重建 HTML、重复调用 Refresh，或让多个动画竞争同一属性。
- 失去前台焦点或帧间隔变长时，连续画面之间的变化会增大。视口隐藏会停止正常动画更新。`IsAnimating()` 包含远程加载动效和页面活动队列，不能作为 FPS 计数器，也没有 animationend 或 transitionend 脚本事件。
