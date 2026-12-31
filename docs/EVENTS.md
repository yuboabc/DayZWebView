# 事件、表单与异步页面

## 动作注册

```html
<button id="east" type="button" data-action="choose" data-value="east">东岸</button>
<button id="west" type="button" onclick="choose('west')">西岸</button>
<p>{{selection}}</p>
```

```cpp
// 初始化时注册一次
m_WebView.RegisterAction("choose", ScriptCaller.Create(OnChoose));
```

```cpp
// 与 m_WebView 在同一个控制器中
void OnChoose(DZWebEvent e)
{
    m_WebView.SetData("selection", e.Argument);
}
```

回调必须是可调用的 Enforce Script 方法，签名为 `void 方法名(DZWebEvent e)`。先查当前视图的注册表。没有同名宿主动作时，再查本页的远程配置。非空 `data-action` 优先于 onclick。onclick 可以写 `choose`、`choose()` 或 `choose('east')`。最多一个带引号的字符串，参数会覆盖 data-value。不要使用分号、变量、函数体、多个参数、`this` 或 `event`。其余事件属性直接写动作键，如 `onchange="edit"`，括号会被视为名字的一部分。

| DZWebEvent 字段 | 类型 | 取值规则 |
| --- | --- | --- |
| `Type` | string | `click input change focus blur submit toggle` 之一，无 on 前缀 |
| `Action` | string | 实际查表的动作键。多个动作可以共用一个处理器 |
| `Id` | string | 分派动作的元素 ID，可能为空。提交时为 form，折叠切换时为 details。单击按钮内的文字时通常是按钮 |
| `Value` | string | 控件当前 value。勾选项未写 value 时为 `"on"`。按钮的文本和 data-value 另取 |
| `Argument` | string | data-value 或 onclick 的单个字符串实参。常用于行号、资源键。需要整数时再调用 `e.Argument.ToInt()` |
| `Checked` | bool | 勾选控件的当前状态，details 为是否展开。其他节点通常为 false |
| `HasMapPosition` | bool | 仅鼠标在 `dayz-map` 上完成选点时为 true。脚本调用 `Click(id)` 不带选点坐标 |
| `MapPosition` | vector | `HasMapPosition` 为 true 时读取。由原生 `ScreenToMap` 转换，水平坐标为 `[0]` 和 `[2]`，`Argument` 仍是原有动作参数 |
| `HasCanvasPosition` | bool | 点击 `canvas` 的绘图内容区时为 true，程序调用 `Click(id)` 或键盘激活时为 false |
| `CanvasPosition` | vector | 检查 `HasCanvasPosition` 后读取。`[0]` 为画布 X，`[1]` 为画布 Y，`[2]` 为 0。可以直接传给绘图方法，无需扣除页面偏移、内边距或缩放 |

## 哪个动作会先发生

| 场景 | 组件行为 |
| --- | --- |
| 普通点击 | 从目标上溯到第一个可处理节点，处理后停止。禁用节点消费激活。显式 click 动作优先于 summary、默认提交、重置和页内跳转。没有 DOM 捕获、通用冒泡监听或 preventDefault |
| 固定浮层 | 点击从目标上溯到最近的 `position: fixed` 根节点为止。浮层内的滚动区到达边界后，滚轮不会继续滚动浮层外的祖先。`ScrollIntoView` 也遵守该边界 |
| `label` | 有 for 时找对应 input，否则找标签内首个 input。文本输入尝试聚焦，勾选项转交给对应控件。事件绑定在实际控件上 |
| `checkbox` 与 `radio` | 更新勾选状态，依次发送已声明的 input、change、click。已选中的 radio 再次点击只执行显式 click。自动取消的同组项不单独发送 change |
| 文本输入 | 用户改变内容触发 input。编辑完成、Enter 或失焦会提交尚未提交的 change。失焦后发送 blur，之后新控件发送 focus。同一次已提交的修改不会重复发送 change |
| `details` | 点击直接子节点 summary 改变 open，再向 details 发送 toggle。非空同名的其他 details 被关闭，不额外派发 toggle |
| `player-preview` | `data-interactive="true"` 且角色已显示、节点未禁用时，左键横拖更新 `data-yaw`，滚轮每单位改变 `data-zoom` 0.1。缩放到限值后继续向外滚动，可交由滚动容器处理。旋转和缩放不发送 input 或 change |
| `dayz-map` | 默认由原生地图处理平移和滚轮缩放。用 `data-action` 或 `onclick` 注册选点动作。在同一张地图上左键按下和松开，起止位移不超过 4 个屏幕像素时发送一次 click。设 `data-interactive="false"` 后不接收鼠标选点 |
| `canvas` | 整张画布共用一个 `data-action` 或 `onclick`。边框和内边距不触发绘图选点。命中某条线或某个点的判定由控制器根据 `e.CanvasPosition` 处理。坐标换算支持平移和缩放，未处理 CSS 旋转 |
| `video` | `controls` 的播放、拖动和全屏由组件处理。自定义按钮用 `RegisterAction` 绑定。播放状态通过 `view.GetVideo("briefing").GetOnEvent()` 单独订阅，签名为 `void OnVideo(DZWebVideo player, string name)` |
| `form` | 普通提交按钮或单行输入按 Enter 触发 onsubmit。输入框 Enter 会先提交待处理的 change。type=reset 按钮恢复表单，不发送 reset 事件 |
| 程序更新 | `SetValue`、`SetChecked`、`SetOpen`、`ResetForm` 不主动发送对应编辑或切换事件。`Focus`、`Blur` 和隐藏当前正在编辑的节点可能触发焦点相关事件。`Click` 用于主动激活 |

同名 radio 以所属 form 和非空 name 分组，表单外的同名单选项也共享同一个空归属。初始标记只给组内一项写 checked。details 同名分组覆盖整个页面。表单内普通动作按钮显式写 `type="button"`，提交按钮用 `<button type="submit">`，并把 onsubmit 放到 form。不要在提交按钮上再注册同一个 click 动作。

需要保存当前视角时，在确认按钮的动作中读取 `m_WebView.GetAttribute("survivor", "data-yaw")` 和 `m_WebView.GetAttribute("survivor", "data-zoom")`。没有写过属性时会得到空串，角度和倍率的显示默认值分别为 0 和 1。清单中的非交互预览建议省略 `data-interactive`，保留外层滚动。

## 浮层的输入与焦点

纯提示设置 `pointer-events: none`，避免浮层出现在鼠标下方后抢走悬停。可交互菜单应保留指针命中。要让点击空白处关闭对话框，把遮罩和对话框设为两个固定浮层，只给遮罩绑定关闭动作。`BringLayerToFront` 只改变绘制先后。需要限制 Tab、处理 Esc、恢复原输入焦点或屏蔽游戏操作时由宿主管理。

## 可复制的表单片段

```html
<form id="pack" onsubmit="confirm">
  <input type="hidden" name="route" value="east">
  <label for="alias">呼号</label>
  <input id="alias" name="alias" placeholder="输入呼号" maxlength="16">
  <div>
    <input id="water" type="checkbox" name="item" value="water" checked>
    <label for="water">水壶</label>
    <input id="bandage" type="checkbox" name="item" value="bandage">
    <label for="bandage">绷带</label>
  </div>
  <button type="reset">恢复初始值</button>
  <button type="submit">确定</button>
  <p>{{answer}}</p>
</form>
```

注册 `m_WebView.RegisterAction("confirm", ScriptCaller.Create(OnConfirm));` 后，在控制器中实现以下方法。

```cpp
void OnConfirm(DZWebEvent e)
{
    string callSign = m_WebView.GetValue("alias").Trim();
    if (callSign == "")
    {
        m_WebView.SetData("answer", "先填写呼号");
        m_WebView.Focus("alias");
        return;
    }

    array<string> selected = m_WebView.GetFormValues(e.Id, "item");
    m_WebView.SetData("answer", callSign + " 已选 " + selected.Count().ToString() + " 项");
}
```

- 仅收集该 form 内的 input。相同 name 返回多值，禁用和未勾选项跳过，隐藏和只读项仍可返回。checked 对应初始标记，`:checked` 对应当前状态。提交时读取实际值，不能根据按钮文字推断值。
- 文本框基于原生单行 EditBox，支持 placeholder、非负 maxlength 和 readonly。maxlength 在用户编辑时按 UTF-8 字符截断。`SetValue` 可写入更长的值。密码掩码、日期、文件、数字控件、select、textarea、required、pattern 和 HTML5 校验没有相应的浏览器实现。
- Tab 与 Shift+Tab 按文档顺序循环。非负 tabindex 不改变排序。负值退出顺序导航，直接 `Focus` 仍可尝试。只读、禁用和不可见目标无法获得正常编辑焦点。Enter 激活按钮或提交输入，Space 在勾选控件和 summary 上有专门处理。宿主仍管理退出按键、输入锁、光标和 HUD。
- `SubmitForm` 只分派动作。保存、网络同步、权限检查和业务校验由 Mod 实现。`ResetForm` 不清空数据绑定。需要同时重置提示文字时，在明确的重置动作里调用两个 API，见 FieldPanel 示例。

## 异步加载和切页

```cpp
// 以下方法放入持有 ref DZWebView m_WebView 的控制器。
// 在创建视图后调用一次 BindRemote，后续用 OpenRemote 选择受控地址。
void BindRemote()
{
    m_WebView.GetOnURLLoaded().Insert(OnPageLoaded);
}

void OpenRemote(string url)
{
    if (!m_WebView.LoadURL(url))
        Print("[Panel] " + m_WebView.GetLastError());
}

void OnPageLoaded(bool success, string reason)
{
    if (!success)
    {
        Print("[Panel] " + reason);
        return;
    }
    m_WebView.SetData("network.state", "页面已就绪");
}

void UnbindRemote()
{
    m_WebView.CancelLoad();
    m_WebView.GetOnURLLoaded().Remove(OnPageLoaded);
}
```

`LoadURL` 通过 DayZ REST 发起 GET。若调用立即返回 false，请直接读取错误。打开受清单管理的页面时，优先读取服务端版本。失败时若能恢复该地址的完整本地缓存，会回调 `success=true`。同一页面原地刷新失败，或打开时无可用版本，会回调 `success=false`，保留原界面。业务数据仍由宿主单独同步。主动取消、发起新加载或销毁会解绑原请求，不再给该视图回调。不要在每次点击时重复 Insert。手动退订要在销毁视图前完成，直接销毁也会清空订阅。

只从业务代码选择可信地址，远程页面能调用该实例注册过的动作，换页后这些动作仍然存在。将非可信内容视为数据传给本地模板的 `SetData`。对业务有影响的动作在服务端校验。远程 HTML 可带同源样式表、图片和 [JSON 交互配置](REMOTE.md)。同名宿主动作优先。配置中的 `emit` 只能调用已注册的动作。页面不执行下载的代码。此接口没有浏览器历史、重定向管理界面或页面导航栈。

在点击回调中切换整页时，可复用演示菜单的 GUI 队列方式。控制器负责相应资源路径，下面的两个方法都属于宿主。

```cpp
void OnBack(DZWebEvent e)
{
    g_Game.GetCallQueue(CALL_CATEGORY_GUI).Call(OpenMain);
}

void OpenMain()
{
    if (!m_WebView.LoadFile("FieldPanel/gui/pages/duty/index.html"))
    {
        Print(m_WebView.GetLastError());
        return;
    }
    if (!m_WebView.Repeat("shifts", "shift-row", 3))
        Print(m_WebView.GetLastError());
}
```

在旧页面释放前保存需要保留的输入值和滚动偏移，加载成功后重建模板、恢复状态，再滚动。若宿主可能在排队后立刻关闭，关闭时移除自己排队的 `OpenMain`。组件仅管理自己注册的 GUI 工作。
