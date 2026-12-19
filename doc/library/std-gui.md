# std::gui — 桌面图形界面

<!-- LANGUAGE NAVIGATION -->
[English（中文原文）](std-gui.md) · **简体中文**
<!-- END LANGUAGE NAVIGATION -->

[返回库目录](README.md) · [全部符号](symbols.md)

## 引入

```lepus
import std::gui;
```

## 公共约定与错误边界

窗口、控件、绘图和事件操作在创建窗口的线程执行。用 beginFrame/endFrame 配对组织一帧；Widget.draw 每帧对同一控件调用一次并同步派发回调。窗口拥有控件和纹理，关闭窗口后旧句柄失效；用 isValid 检查创建结果。无图形会话时不能运行交互示例。原生服务随支持它的发行版内嵌，无需另行部署共享库。

## 参考代码

完整程序：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

```powershell
lepus run example/desktop-gui/demo.lep
```

交互示例需要图形会话或音频设备；音频示例的输入文件及参数见程序入口。

<details>
<summary>展开完整参考代码</summary>

```lepus
import std::gui;

fn main() {
    assert(openWindow(560, 380, "Lepus desktop", 1));
    let count = button("Count");
    let quit = button("Close");
    let enabled = checkBox("Enable counter");
    let input = textBox("Edit this text");
    let slider = slider("Value");
    let progress = progressBar("");
    assert(enabled.setChecked(true));
    assert(slider.setRange(0, 100)); assert(progress.setRange(0, 100));
    int64 clicks = 0;
    count.onClick(fn mut (Event event) -> void { clicks += 1; });
    quit.onClick(fn (Event event) -> void { requestClose(); });
    run(fn mut () -> void {
        label((int32)24, (int32)20, (int32)500, (int32)28, "Clicks: " + clicks.toString());
        enabled.draw(Rect::at(24, 64, 24, 24));
        count.setEnabled(enabled.checked());
        count.draw(Rect::at(24, 108, 152, 36));
        quit.draw(Rect::at(200, 108, 152, 36));
        input.draw(Rect::at(24, 168, 328, 32));
        slider.draw(Rect::at(80, 228, 272, 24));
        progress.setValue(slider.value());
        progress.draw(Rect::at(24, 284, 328, 24));
    });
    count.close(); quit.close(); enabled.close(); input.close(); slider.close(); progress.close();
    println("clicks={}", clicks);
}
```

</details>

聚合入口的具体操作参见对应子模块；本页类型/方法的调用形式列在下方。

## 类型、枚举、常量与字段

公开字段按源码原样列出；句柄和游标字段用于包装器状态，通常通过方法操作。枚举的括号表示变体载荷。

| 所属类型 | 声明 | 说明 |
| --- | --- | --- |
| 模块 | <a id="symbol-190"></a>`enum EventKind` | 窗口、输入、控件和自定义事件的分类。 |
| EventKind | `None, Opened, Closing, Resized, Focused, Blurred, KeyPressed, KeyReleased, TextEntered, MousePressed, MouseReleased, MouseMoved, MouseWheel, Control, Custom` | 窗口、输入、控件和自定义事件的分类。 变体及载荷见声明。 |
| 模块 | <a id="symbol-191"></a>`struct Event` | 独立拥有的事件快照；控件 code 保存组合标志。 |
| Event | <a id="symbol-192"></a>`int64 source` | 事件来源控件的身份编号。 |
| Event | <a id="symbol-193"></a>`int64 code` | 事件码；控件事件为组合标志，窗口输入为键码或按钮号。 |
| Event | <a id="symbol-194"></a>`float64 x` | 逻辑像素横坐标。 |
| Event | <a id="symbol-195"></a>`float64 y` | 逻辑像素纵坐标。 |
| Event | <a id="symbol-196"></a>`float64 delta_x` | 横向移动或滚轮增量。 |
| Event | <a id="symbol-197"></a>`float64 delta_y` | 纵向移动或滚轮增量。 |
| Event | <a id="symbol-198"></a>`String name` | 事件名称。 |
| Event | <a id="symbol-199"></a>`String text` | 独立拥有的事件文本。 |
| Event | <a id="symbol-200"></a>`float64 value` | 事件携带的浮点值。 |
| 模块 | <a id="symbol-201"></a>`struct Rect` | 使用逻辑像素坐标的矩形。 |
| Rect | <a id="symbol-202"></a>`float32 x` | 逻辑像素横坐标。 |
| Rect | <a id="symbol-203"></a>`float32 y` | 逻辑像素纵坐标。 |
| Rect | <a id="symbol-204"></a>`float32 width` | 逻辑像素宽度。 |
| Rect | <a id="symbol-205"></a>`float32 height` | 逻辑像素高度。 |
| 模块 | <a id="symbol-206"></a>`struct Point` | 位置、偏移或二维尺寸。 |
| Point | <a id="symbol-207"></a>`float64 x` | 逻辑像素横坐标。 |
| Point | <a id="symbol-208"></a>`float64 y` | 逻辑像素纵坐标。 |
| 模块 | <a id="symbol-209"></a>`struct Widget` | 由窗口拥有的控件句柄与同步回调模型。 |
| 模块 | <a id="symbol-210"></a>`struct Texture` | 由窗口拥有的 GPU 纹理句柄。 |
| 模块 | <a id="symbol-211"></a>`struct EventBus` | 同一线程中的事件订阅与延迟派发队列。 |
| 模块 | <a id="symbol-212"></a>`struct CustomWidget` | 持有绘图、命中检测与输入回调的自绘控件。 |

## 函数索引

| 名称 | 声明 |
| --- | --- |
| [shouldClose](#api-0) | `fn shouldClose() -> bool` |
| [beginFrame](#api-1) | `fn beginFrame() -> bool` |
| [endFrame](#api-2) | `fn endFrame()` |
| [close](#api-3) | `fn close()` |
| [open](#api-4) | `fn open(int32 width, int32 height, String title) -> bool` |
| [label](#api-5) | `fn label(int32 x, int32 y, int32 width, int32 height, String text)` |
| [button](#api-6) | `fn button(int32 x, int32 y, int32 width, int32 height, String text) -> bool` |
| [Event::isValid](#api-7) | `fn isValid() -> bool` |
| [Event::kind](#api-8) | `fn kind() -> EventKind` |
| [Event::changed](#api-9) | `fn changed() -> bool` |
| [Event::clicked](#api-10) | `fn clicked() -> bool` |
| [Event::submitted](#api-11) | `fn submitted() -> bool` |
| [Event::editingChanged](#api-12) | `fn editingChanged() -> bool` |
| [Event::closed](#api-13) | `fn closed() -> bool` |
| [Event::selectionChanged](#api-14) | `fn selectionChanged() -> bool` |
| [Event::scrolled](#api-15) | `fn scrolled() -> bool` |
| [Event::hovered](#api-16) | `fn hovered() -> bool` |
| [Event::focusChanged](#api-17) | `fn focusChanged() -> bool` |
| [Rect::at](#api-18) | `static fn at(float64 x, float64 y, float64 width, float64 height) -> Rect` |
| [Rect::contains](#api-19) | `fn contains(float64 x, float64 y) -> bool` |
| [Rect::intersection](#api-20) | `fn intersection(Rect other) -> Rect` |
| [Rect::isValid](#api-21) | `fn isValid() -> bool` |
| [Point::at](#api-22) | `static fn at(float64 x, float64 y) -> Point` |
| [requestClose](#api-23) | `fn requestClose()` |
| [setBackground](#api-24) | `fn setBackground(uint32 rgba)` |
| [endClip](#api-25) | `fn endClip()` |
| [setStyle](#api-26) | `fn setStyle(int32 control, int32 property, int32 value) -> bool` |
| [getStyle](#api-27) | `fn getStyle(int32 control, int32 property) -> int32` |
| [loadFont](#api-28) | `fn loadFont(String path, int32 size, String glyphs) -> bool` |
| [openWindow](#api-29) | `fn openWindow(int64 width, int64 height, String title, int64 options) -> bool` |
| [open](#api-30) | `fn open(int64 width, int64 height, String title) -> bool` |
| [setTitle](#api-31) | `fn setTitle(String text) -> bool` |
| [setTargetFps](#api-32) | `fn setTargetFps(int64 fps) -> bool` |
| [setExitKey](#api-33) | `fn setExitKey(int64 key) -> bool` |
| [setMinSize](#api-34) | `fn setMinSize(int64 width, int64 height) -> bool` |
| [setOpacity](#api-35) | `fn setOpacity(float64 value) -> bool` |
| [width](#api-36) | `fn width() -> int64` |
| [height](#api-37) | `fn height() -> int64` |
| [frameTime](#api-38) | `fn frameTime() -> float64` |
| [mousePosition](#api-39) | `fn mousePosition() -> Point` |
| [mouseWheel](#api-40) | `fn mouseWheel() -> Point` |
| [dpiScale](#api-41) | `fn dpiScale() -> Point` |
| [focused](#api-42) | `fn focused() -> bool` |
| [time](#api-43) | `fn time() -> float64` |
| [beginClip](#api-44) | `fn beginClip(Rect bounds) -> bool` |
| [enable](#api-45) | `fn enable(bool value) -> bool` |
| [lock](#api-46) | `fn lock(bool value) -> bool` |
| [setAlpha](#api-47) | `fn setAlpha(float64 value) -> bool` |
| [setState](#api-48) | `fn setState(int64 value) -> bool` |
| [enableTooltips](#api-49) | `fn enableTooltips(bool value) -> bool` |
| [resetStyle](#api-50) | `fn resetStyle() -> bool` |
| [setFontSize](#api-51) | `fn setFontSize(int64 value) -> bool` |
| [setTooltip](#api-52) | `fn setTooltip(String text) -> bool` |
| [rgba](#api-53) | `fn rgba(int64 red, int64 green, int64 blue, int64 alpha) -> uint32` |
| [pollEvent](#api-54) | `fn pollEvent() -> Event` |
| [Widget::isValid](#api-55) | `fn isValid() -> bool` |
| [Widget::id](#api-56) | `fn id() -> int64` |
| [Widget::clearCallbacks](#api-57) | `fn clearCallbacks()` |
| [Widget::close](#api-58) | `fn close()` |
| [Widget::onEvent](#api-59) | `fn onEvent(void fn(Event) callback)` |
| [Widget::onClick](#api-60) | `fn onClick(void fn(Event) callback)` |
| [Widget::onChange](#api-61) | `fn onChange(void fn(Event) callback)` |
| [Widget::onSubmit](#api-62) | `fn onSubmit(void fn(Event) callback)` |
| [Widget::onClose](#api-63) | `fn onClose(void fn(Event) callback)` |
| [Widget::draw](#api-64) | `fn draw(Rect bounds) -> Event` |
| [Widget::setText](#api-65) | `fn setText(String text) -> bool` |
| [Widget::text](#api-66) | `fn text() -> String` |
| [Widget::setLeftText](#api-67) | `fn setLeftText(String text) -> bool` |
| [Widget::setRightText](#api-68) | `fn setRightText(String text) -> bool` |
| [Widget::setMessage](#api-69) | `fn setMessage(String text) -> bool` |
| [Widget::setButtons](#api-70) | `fn setButtons(String text) -> bool` |
| [Widget::setItems](#api-71) | `fn setItems(List<String> items) -> bool` |
| [Widget::setTextCapacity](#api-72) | `fn setTextCapacity(int64 capacity) -> bool` |
| [Widget::setChecked](#api-73) | `fn setChecked(bool value) -> bool` |
| [Widget::checked](#api-74) | `fn checked() -> bool` |
| [Widget::setEditing](#api-75) | `fn setEditing(bool value) -> bool` |
| [Widget::editing](#api-76) | `fn editing() -> bool` |
| [Widget::setSecret](#api-77) | `fn setSecret(bool value) -> bool` |
| [Widget::secret](#api-78) | `fn secret() -> bool` |
| [Widget::setVisible](#api-79) | `fn setVisible(bool value) -> bool` |
| [Widget::visible](#api-80) | `fn visible() -> bool` |
| [Widget::setEnabled](#api-81) | `fn setEnabled(bool value) -> bool` |
| [Widget::enabled](#api-82) | `fn enabled() -> bool` |
| [Widget::setSelected](#api-83) | `fn setSelected(int64 value) -> bool` |
| [Widget::selected](#api-84) | `fn selected() -> int64` |
| [Widget::setNumber](#api-85) | `fn setNumber(int64 value) -> bool` |
| [Widget::number](#api-86) | `fn number() -> int64` |
| [Widget::result](#api-87) | `fn result() -> int64` |
| [Widget::setScrollIndex](#api-88) | `fn setScrollIndex(int64 value) -> bool` |
| [Widget::scrollIndex](#api-89) | `fn scrollIndex() -> int64` |
| [Widget::focusIndex](#api-90) | `fn focusIndex() -> int64` |
| [Widget::setRange](#api-91) | `fn setRange(float64 minimum, float64 maximum) -> bool` |
| [Widget::setValue](#api-92) | `fn setValue(float64 value) -> bool` |
| [Widget::value](#api-93) | `fn value() -> float64` |
| [Widget::setColor](#api-94) | `fn setColor(uint32 rgba) -> bool` |
| [Widget::color](#api-95) | `fn color() -> uint32` |
| [Widget::setHsv](#api-96) | `fn setHsv(float64 hue, float64 saturation, float64 brightness) -> bool` |
| [Widget::hue](#api-97) | `fn hue() -> float64` |
| [Widget::saturation](#api-98) | `fn saturation() -> float64` |
| [Widget::brightness](#api-99) | `fn brightness() -> float64` |
| [Widget::setSpacing](#api-100) | `fn setSpacing(float64 spacing, int64 subdivisions) -> bool` |
| [Widget::setContent](#api-101) | `fn setContent(Rect bounds) -> bool` |
| [Widget::viewport](#api-102) | `fn viewport() -> Rect` |
| [Widget::scrollOffset](#api-103) | `fn scrollOffset() -> Point` |
| [Widget::setScrollOffset](#api-104) | `fn setScrollOffset(float64 x, float64 y) -> bool` |
| [Widget::beginContent](#api-105) | `fn beginContent() -> bool` |
| [createControl](#api-106) | `fn createControl(int64 kind, String text) -> Widget` |
| [controlCount](#api-107) | `fn controlCount() -> int64` |
| [windowBox](#api-108) | `Widget windowBox(String text)` |
| [groupBox](#api-109) | `Widget groupBox(String text)` |
| [line](#api-110) | `Widget line(String text)` |
| [panel](#api-111) | `Widget panel(String text)` |
| [tabBar](#api-112) | `Widget tabBar(String text)` |
| [scrollPanel](#api-113) | `Widget scrollPanel(String text)` |
| [label](#api-114) | `Widget label(String text)` |
| [button](#api-115) | `Widget button(String text)` |
| [labelButton](#api-116) | `Widget labelButton(String text)` |
| [toggle](#api-117) | `Widget toggle(String text)` |
| [toggleGroup](#api-118) | `Widget toggleGroup(String text)` |
| [toggleSlider](#api-119) | `Widget toggleSlider(String text)` |
| [checkBox](#api-120) | `Widget checkBox(String text)` |
| [comboBox](#api-121) | `Widget comboBox(String text)` |
| [dropdownBox](#api-122) | `Widget dropdownBox(String text)` |
| [spinner](#api-123) | `Widget spinner(String text)` |
| [valueBox](#api-124) | `Widget valueBox(String text)` |
| [textBox](#api-125) | `Widget textBox(String text)` |
| [slider](#api-126) | `Widget slider(String text)` |
| [sliderBar](#api-127) | `Widget sliderBar(String text)` |
| [progressBar](#api-128) | `Widget progressBar(String text)` |
| [statusBar](#api-129) | `Widget statusBar(String text)` |
| [dummyRec](#api-130) | `Widget dummyRec(String text)` |
| [grid](#api-131) | `Widget grid(String text)` |
| [listView](#api-132) | `Widget listView(String text)` |
| [listViewEx](#api-133) | `Widget listViewEx(String text)` |
| [messageBox](#api-134) | `Widget messageBox(String text)` |
| [textInputBox](#api-135) | `Widget textInputBox(String text)` |
| [colorPicker](#api-136) | `Widget colorPicker(String text)` |
| [colorPanel](#api-137) | `Widget colorPanel(String text)` |
| [colorBarAlpha](#api-138) | `Widget colorBarAlpha(String text)` |
| [colorBarHue](#api-139) | `Widget colorBarHue(String text)` |
| [colorPickerHsv](#api-140) | `Widget colorPickerHsv(String text)` |
| [colorPanelHsv](#api-141) | `Widget colorPanelHsv(String text)` |
| [controlName](#api-142) | `fn controlName(int64 index) -> String` |
| [frameActive](#api-143) | `fn frameActive() -> bool` |
| [inputEnabled](#api-144) | `fn inputEnabled() -> bool` |
| [frameCount](#api-145) | `fn frameCount() -> uint64` |
| [clipBounds](#api-146) | `fn clipBounds() -> Rect` |
| [drawPixel](#api-147) | `fn drawPixel(Point point, uint32 color) -> bool` |
| [drawLine](#api-148) | `fn drawLine(Point start, Point end, float64 thickness, uint32 color) -> bool` |
| [drawRectangle](#api-149) | `fn drawRectangle(Rect bounds, uint32 color, float64 thickness = 0, float64 roundness = 0) -> bool` |
| [drawCircle](#api-150) | `fn drawCircle(Point center, float64 radius, uint32 color, float64 thickness = 0) -> bool` |
| [drawEllipse](#api-151) | `fn drawEllipse(Point center, Point radius, uint32 color, bool outline = false) -> bool` |
| [drawTriangle](#api-152) | `fn drawTriangle(Point a, Point b, Point c, uint32 color, bool outline = false) -> bool` |
| [drawPolygon](#api-153) | `fn drawPolygon(Point center, int64 sides, float64 radius, float64 rotation, uint32 color, float64 thickness = 0) -> bool` |
| [drawBezier](#api-154) | `fn drawBezier(Point start, Point first_control, Point second_control, Point end, float64 thickness, uint32 color) -> bool` |
| [drawRing](#api-155) | `fn drawRing(Point center, float64 inner_radius, float64 outer_radius, float64 start_angle, float64 end_angle, uint32 color) -> bool` |
| [drawText](#api-156) | `fn drawText(String text, Point position, float64 size, uint32 color, float64 spacing = 1) -> bool` |
| [measureText](#api-157) | `fn measureText(String text, float64 size, float64 spacing = 1) -> Point` |
| [Texture::isValid](#api-158) | `fn isValid() -> bool` |
| [Texture::close](#api-159) | `fn close()` |
| [Texture::size](#api-160) | `fn size() -> Point` |
| [Texture::draw](#api-161) | `fn draw(Rect destination, uint32 tint = (uint32)4294967295) -> bool` |
| [Texture::drawRegion](#api-162) | `fn drawRegion(Rect source, Rect destination, Point origin, float64 rotation, uint32 tint = (uint32)4294967295) -> bool` |
| [loadTexture](#api-163) | `fn loadTexture(String path) -> Texture` |
| [customEvent](#api-164) | `fn customEvent(String name, String text = "", int64 code = 0, float64 value = 0) -> Event` |
| [EventBus::on](#api-165) | `fn on(String name, void fn(Event) callback) -> int64` |
| [EventBus::once](#api-166) | `fn once(String name, void fn(Event) callback) -> int64` |
| [EventBus::off](#api-167) | `fn off(int64 id) -> bool` |
| [EventBus::clear](#api-168) | `fn clear()` |
| [EventBus::emit](#api-169) | `fn emit(Event event) -> int64` |
| [EventBus::post](#api-170) | `fn post(Event event) -> bool` |
| [EventBus::pending](#api-171) | `fn pending() -> int64` |
| [EventBus::pump](#api-172) | `fn pump(int64 maximum = 256) -> int64` |
| [CustomWidget::isValid](#api-173) | `fn isValid() -> bool` |
| [CustomWidget::id](#api-174) | `fn id() -> int64` |
| [CustomWidget::onDraw](#api-175) | `fn onDraw(void fn(Rect) callback)` |
| [CustomWidget::onEvent](#api-176) | `fn onEvent(void fn(Event) callback)` |
| [CustomWidget::on](#api-177) | `fn on(String name, void fn(Event) callback) -> int64` |
| [CustomWidget::once](#api-178) | `fn once(String name, void fn(Event) callback) -> int64` |
| [CustomWidget::off](#api-179) | `fn off(int64 id) -> bool` |
| [CustomWidget::clearCallbacks](#api-180) | `fn clearCallbacks()` |
| [CustomWidget::close](#api-181) | `fn close()` |
| [CustomWidget::focus](#api-182) | `fn focus() -> bool` |
| [CustomWidget::blur](#api-183) | `fn blur()` |
| [CustomWidget::hasFocus](#api-184) | `fn hasFocus() -> bool` |
| [CustomWidget::setVisible](#api-185) | `fn setVisible(bool visible) -> bool` |
| [CustomWidget::setEnabled](#api-186) | `fn setEnabled(bool enabled) -> bool` |
| [CustomWidget::visible](#api-187) | `fn visible() -> bool` |
| [CustomWidget::enabled](#api-188) | `fn enabled() -> bool` |
| [CustomWidget::setText](#api-189) | `fn setText(String text) -> bool` |
| [CustomWidget::text](#api-190) | `fn text() -> String` |
| [CustomWidget::setRange](#api-191) | `fn setRange(float64 minimum, float64 maximum) -> bool` |
| [CustomWidget::setValue](#api-192) | `fn setValue(float64 value) -> bool` |
| [CustomWidget::value](#api-193) | `fn value() -> float64` |
| [CustomWidget::setNumber](#api-194) | `fn setNumber(int64 value) -> bool` |
| [CustomWidget::number](#api-195) | `fn number() -> int64` |
| [CustomWidget::setChecked](#api-196) | `fn setChecked(bool value) -> bool` |
| [CustomWidget::checked](#api-197) | `fn checked() -> bool` |
| [CustomWidget::bounds](#api-198) | `fn bounds() -> Rect` |
| [CustomWidget::setClipping](#api-199) | `fn setClipping(bool enabled)` |
| [CustomWidget::draw](#api-200) | `fn draw(Rect bounds) -> bool` |
| [CustomWidget::handle](#api-201) | `fn handle(Event event) -> bool` |
| [CustomWidget::emit](#api-202) | `fn emit(Event event) -> bool` |
| [customWidget](#api-203) | `fn customWidget() -> CustomWidget` |
| [run](#api-204) | `fn run(void fn() draw, void fn(Event) onEvent)` |
| [run](#api-205) | `fn run(void fn() draw)` |

<a id="api-0"></a>

### shouldClose（1）

**声明**

```lepus
fn shouldClose() -> bool;
```

**行为**

查询窗口是否已收到关闭请求。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。查询窗口是否已收到关闭请求。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
shouldClose();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:8](../../library/desktop_gui/desktop_gui.lep.in#L8)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-1"></a>

### beginFrame（2）

**声明**

```lepus
fn beginFrame() -> bool;
```

**行为**

开始一帧，失败时返回 false。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。开始一帧，失败时返回 false。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
beginFrame();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:11](../../library/desktop_gui/desktop_gui.lep.in#L11)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-2"></a>

### endFrame（3）

**声明**

```lepus
fn endFrame();
```

**行为**

提交当前帧并结束绘制。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
endFrame();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:14](../../library/desktop_gui/desktop_gui.lep.in#L14)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-3"></a>

### close（4）

**声明**

```lepus
fn close();
```

**行为**

释放当前窗口及它拥有的控件、字体与纹理资源。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
close();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:17](../../library/desktop_gui/desktop_gui.lep.in#L17)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-4"></a>

### open（5）

**声明**

```lepus
fn open(int32 width, int32 height, String title) -> bool;
```

**行为**

按指定逻辑尺寸和标题打开窗口，成功返回 true。

保留原即时接口，并允许与控件工厂重载。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `width` | `int32 width` | 逻辑像素宽度。 | 无 |
| `height` | `int32 height` | 逻辑像素高度。 | 无 |
| `title` | `String title` | 窗口标题。 | 无 |

**返回值**

`bool`。按指定逻辑尺寸和标题打开窗口，成功返回 true。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
open(width, height, title);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:26](../../library/desktop_gui/desktop_gui.lep.in#L26)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-5"></a>

### label（6）

**声明**

```lepus
fn label(int32 x, int32 y, int32 width, int32 height, String text);
```

**行为**

在指定逻辑像素矩形内绘制即时标签。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `x` | `int32 x` | 逻辑像素横坐标。 | 无 |
| `y` | `int32 y` | 逻辑像素纵坐标。 | 无 |
| `width` | `int32 width` | 逻辑像素宽度。 | 无 |
| `height` | `int32 height` | 逻辑像素高度。 | 无 |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
label(x, y, width, height, text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:27](../../library/desktop_gui/desktop_gui.lep.in#L27)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-6"></a>

### button（7）

**声明**

```lepus
fn button(int32 x, int32 y, int32 width, int32 height, String text) -> bool;
```

**行为**

在指定逻辑像素矩形内绘制即时按钮，返回本帧是否点击。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `x` | `int32 x` | 逻辑像素横坐标。 | 无 |
| `y` | `int32 y` | 逻辑像素纵坐标。 | 无 |
| `width` | `int32 width` | 逻辑像素宽度。 | 无 |
| `height` | `int32 height` | 逻辑像素高度。 | 无 |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`bool`。在指定逻辑像素矩形内绘制即时按钮，返回本帧是否点击。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
button(x, y, width, height, text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:28](../../library/desktop_gui/desktop_gui.lep.in#L28)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-7"></a>

### Event::isValid（8）

**声明**

```lepus
fn isValid() -> bool;
```

**行为**

检查事件是否为非空事件。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。检查事件是否为非空事件。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.isValid();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:52](../../library/desktop_gui/desktop_gui.lep.in#L52)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-8"></a>

### Event::kind（9）

**声明**

```lepus
fn kind() -> EventKind;
```

**行为**

将宿主事件码转换为 EventKind。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`EventKind`。将宿主事件码转换为 EventKind。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.kind();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:53](../../library/desktop_gui/desktop_gui.lep.in#L53)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-9"></a>

### Event::changed（10）

**声明**

```lepus
fn changed() -> bool;
```

**行为**

检查控件事件是否包含 值变化 标志。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。检查控件事件是否包含 值变化 标志。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.changed();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:70](../../library/desktop_gui/desktop_gui.lep.in#L70)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-10"></a>

### Event::clicked（11）

**声明**

```lepus
fn clicked() -> bool;
```

**行为**

检查控件事件是否包含 点击 标志。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。检查控件事件是否包含 点击 标志。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.clicked();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:71](../../library/desktop_gui/desktop_gui.lep.in#L71)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-11"></a>

### Event::submitted（12）

**声明**

```lepus
fn submitted() -> bool;
```

**行为**

检查控件事件是否包含 提交 标志。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。检查控件事件是否包含 提交 标志。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.submitted();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:72](../../library/desktop_gui/desktop_gui.lep.in#L72)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-12"></a>

### Event::editingChanged（13）

**声明**

```lepus
fn editingChanged() -> bool;
```

**行为**

检查控件事件是否包含 编辑变化 标志。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。检查控件事件是否包含 编辑变化 标志。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.editingChanged();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:73](../../library/desktop_gui/desktop_gui.lep.in#L73)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-13"></a>

### Event::closed（14）

**声明**

```lepus
fn closed() -> bool;
```

**行为**

检查控件事件是否包含 关闭 标志。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。检查控件事件是否包含 关闭 标志。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.closed();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:74](../../library/desktop_gui/desktop_gui.lep.in#L74)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-14"></a>

### Event::selectionChanged（15）

**声明**

```lepus
fn selectionChanged() -> bool;
```

**行为**

检查控件事件是否包含 选择变化 标志。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。检查控件事件是否包含 选择变化 标志。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.selectionChanged();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:75](../../library/desktop_gui/desktop_gui.lep.in#L75)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-15"></a>

### Event::scrolled（16）

**声明**

```lepus
fn scrolled() -> bool;
```

**行为**

检查控件事件是否包含 滚动 标志。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。检查控件事件是否包含 滚动 标志。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.scrolled();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:76](../../library/desktop_gui/desktop_gui.lep.in#L76)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-16"></a>

### Event::hovered（17）

**声明**

```lepus
fn hovered() -> bool;
```

**行为**

检查控件事件是否包含 悬停 标志。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。检查控件事件是否包含 悬停 标志。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.hovered();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:77](../../library/desktop_gui/desktop_gui.lep.in#L77)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-17"></a>

### Event::focusChanged（18）

**声明**

```lepus
fn focusChanged() -> bool;
```

**行为**

检查控件事件是否包含 焦点变化 标志。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。检查控件事件是否包含 焦点变化 标志。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.focusChanged();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:78](../../library/desktop_gui/desktop_gui.lep.in#L78)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-18"></a>

### Rect::at（19）

**声明**

```lepus
static fn at(float64 x, float64 y, float64 width, float64 height) -> Rect;
```

**行为**

按指定分量构造几何值。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `x` | `float64 x` | 逻辑像素横坐标。 | 无 |
| `y` | `float64 y` | 逻辑像素纵坐标。 | 无 |
| `width` | `float64 width` | 逻辑像素宽度。 | 无 |
| `height` | `float64 height` | 逻辑像素高度。 | 无 |

**返回值**

`Rect`。按指定分量构造几何值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
Rect::at(x, y, width, height);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:86](../../library/desktop_gui/desktop_gui.lep.in#L86)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-19"></a>

### Rect::contains（20）

**声明**

```lepus
fn contains(float64 x, float64 y) -> bool;
```

**行为**

检查给定点是否在矩形内。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `x` | `float64 x` | 逻辑像素横坐标。 | 无 |
| `y` | `float64 y` | 逻辑像素纵坐标。 | 无 |

**返回值**

`bool`。检查给定点是否在矩形内。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.contains(x, y);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:90](../../library/desktop_gui/desktop_gui.lep.in#L90)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-20"></a>

### Rect::intersection（21）

**声明**

```lepus
fn intersection(Rect other) -> Rect;
```

**行为**

返回两个矩形的相交区域。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `other` | `Rect other` | 参与相交运算的另一个矩形。 | 无 |

**返回值**

`Rect`。返回两个矩形的相交区域。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.intersection(other);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:91](../../library/desktop_gui/desktop_gui.lep.in#L91)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-21"></a>

### Rect::isValid（22）

**声明**

```lepus
fn isValid() -> bool;
```

**行为**

检查矩形宽度和高度是否为正。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。检查矩形宽度和高度是否为正。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.isValid();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:101](../../library/desktop_gui/desktop_gui.lep.in#L101)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-22"></a>

### Point::at（23）

**声明**

```lepus
static fn at(float64 x, float64 y) -> Point;
```

**行为**

按指定分量构造几何值。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `x` | `float64 x` | 逻辑像素横坐标。 | 无 |
| `y` | `float64 y` | 逻辑像素纵坐标。 | 无 |

**返回值**

`Point`。按指定分量构造几何值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
Point::at(x, y);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:106](../../library/desktop_gui/desktop_gui.lep.in#L106)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-23"></a>

### requestClose（24）

**声明**

```lepus
fn requestClose();
```

**行为**

向当前窗口提交关闭请求。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
requestClose();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:116](../../library/desktop_gui/desktop_gui.lep.in#L116)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-24"></a>

### setBackground（25）

**声明**

```lepus
fn setBackground(uint32 rgba);
```

**行为**

设置帧背景颜色，编码为 RRGGBBAA。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `rgba` | `uint32 rgba` | RRGGBBAA 颜色编码。 | 无 |

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
setBackground(rgba);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:126](../../library/desktop_gui/desktop_gui.lep.in#L126)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-25"></a>

### endClip（26）

**声明**

```lepus
fn endClip();
```

**行为**

结束当前裁剪区域，与 beginClip 配对。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
endClip();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:130](../../library/desktop_gui/desktop_gui.lep.in#L130)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-26"></a>

### setStyle（27）

**声明**

```lepus
fn setStyle(int32 control, int32 property, int32 value) -> bool;
```

**行为**

设置指定控件类别的样式属性。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `control` | `int32 control` | 控件样式类别编号。 | 无 |
| `property` | `int32 property` | 样式属性编号。 | 无 |
| `value` | `int32 value` | 本项操作使用的值，含义见行为说明。 | 无 |

**返回值**

`bool`。设置指定控件类别的样式属性。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
setStyle(control, property, value);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:134](../../library/desktop_gui/desktop_gui.lep.in#L134)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-27"></a>

### getStyle（28）

**声明**

```lepus
fn getStyle(int32 control, int32 property) -> int32;
```

**行为**

读取指定控件类别的样式属性值。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `control` | `int32 control` | 控件样式类别编号。 | 无 |
| `property` | `int32 property` | 样式属性编号。 | 无 |

**返回值**

`int32`。读取指定控件类别的样式属性值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
getStyle(control, property);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:136](../../library/desktop_gui/desktop_gui.lep.in#L136)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-28"></a>

### loadFont（29）

**声明**

```lepus
fn loadFont(String path, int32 size, String glyphs) -> bool;
```

**行为**

从文件加载指定字号和字形集合的字体。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `path` | `String path` | 输入文件路径。 | 无 |
| `size` | `int32 size` | 字体大小。 | 无 |
| `glyphs` | `String glyphs` | 需要加载的 UTF-8 字符集合。 | 无 |

**返回值**

`bool`。从文件加载指定字号和字形集合的字体。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
loadFont(path, size, glyphs);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:140](../../library/desktop_gui/desktop_gui.lep.in#L140)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-29"></a>

### openWindow（30）

**声明**

```lepus
fn openWindow(int64 width, int64 height, String title, int64 options) -> bool;
```

**行为**

按指定尺寸、标题与选项打开窗口；options 的 1、2、4 位分别启用缩放、隐藏和垂直同步。

支持默认整数宽高；options 的 1/2/4 分别为可缩放、隐藏和垂直同步。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `width` | `int64 width` | 逻辑像素宽度。 | 无 |
| `height` | `int64 height` | 逻辑像素高度。 | 无 |
| `title` | `String title` | 窗口标题。 | 无 |
| `options` | `int64 options` | 窗口选项位：1 可缩放，2 隐藏，4 垂直同步。 | 无 |

**返回值**

`bool`。按指定尺寸、标题与选项打开窗口；options 的 1、2、4 位分别启用缩放、隐藏和垂直同步。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
openWindow(width, height, title, options);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:167](../../library/desktop_gui/desktop_gui.lep.in#L167)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-30"></a>

### open（31）

**声明**

```lepus
fn open(int64 width, int64 height, String title) -> bool;
```

**行为**

按指定逻辑尺寸和标题打开窗口，成功返回 true。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `width` | `int64 width` | 逻辑像素宽度。 | 无 |
| `height` | `int64 height` | 逻辑像素高度。 | 无 |
| `title` | `String title` | 窗口标题。 | 无 |

**返回值**

`bool`。按指定逻辑尺寸和标题打开窗口，成功返回 true。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
open(width, height, title);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:171](../../library/desktop_gui/desktop_gui.lep.in#L171)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-31"></a>

### setTitle（32）

**声明**

```lepus
fn setTitle(String text) -> bool;
```

**行为**

设置窗口标题。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`bool`。设置窗口标题。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
setTitle(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:172](../../library/desktop_gui/desktop_gui.lep.in#L172)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-32"></a>

### setTargetFps（33）

**声明**

```lepus
fn setTargetFps(int64 fps) -> bool;
```

**行为**

设置目标帧率。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `fps` | `int64 fps` | 每秒目标帧数。 | 无 |

**返回值**

`bool`。设置目标帧率。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
setTargetFps(fps);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:173](../../library/desktop_gui/desktop_gui.lep.in#L173)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-33"></a>

### setExitKey（34）

**声明**

```lepus
fn setExitKey(int64 key) -> bool;
```

**行为**

设置触发窗口关闭的按键。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `key` | `int64 key` | HMAC 密钥或按键码，按本项签名与行为解释。 | 无 |

**返回值**

`bool`。设置触发窗口关闭的按键。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
setExitKey(key);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:174](../../library/desktop_gui/desktop_gui.lep.in#L174)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-34"></a>

### setMinSize（35）

**声明**

```lepus
fn setMinSize(int64 width, int64 height) -> bool;
```

**行为**

设置窗口可缩放的最小尺寸。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `width` | `int64 width` | 逻辑像素宽度。 | 无 |
| `height` | `int64 height` | 逻辑像素高度。 | 无 |

**返回值**

`bool`。设置窗口可缩放的最小尺寸。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
setMinSize(width, height);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:175](../../library/desktop_gui/desktop_gui.lep.in#L175)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-35"></a>

### setOpacity（36）

**声明**

```lepus
fn setOpacity(float64 value) -> bool;
```

**行为**

设置窗口透明度。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `float64 value` | 本项操作使用的值，含义见行为说明。 | 无 |

**返回值**

`bool`。设置窗口透明度。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
setOpacity(value);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:179](../../library/desktop_gui/desktop_gui.lep.in#L179)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-36"></a>

### width（37）

**声明**

```lepus
fn width() -> int64;
```

**行为**

返回窗口逻辑宽度。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`int64`。返回窗口逻辑宽度。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
width();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:180](../../library/desktop_gui/desktop_gui.lep.in#L180)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-37"></a>

### height（38）

**声明**

```lepus
fn height() -> int64;
```

**行为**

返回窗口逻辑高度。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`int64`。返回窗口逻辑高度。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
height();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:181](../../library/desktop_gui/desktop_gui.lep.in#L181)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-38"></a>

### frameTime（39）

**声明**

```lepus
fn frameTime() -> float64;
```

**行为**

返回最近一帧耗时，单位为秒。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`float64`。返回最近一帧耗时，单位为秒。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
frameTime();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:182](../../library/desktop_gui/desktop_gui.lep.in#L182)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-39"></a>

### mousePosition（40）

**声明**

```lepus
fn mousePosition() -> Point;
```

**行为**

返回鼠标在窗口内的位置。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Point`。返回鼠标在窗口内的位置。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
mousePosition();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:183](../../library/desktop_gui/desktop_gui.lep.in#L183)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-40"></a>

### mouseWheel（41）

**声明**

```lepus
fn mouseWheel() -> Point;
```

**行为**

返回本帧鼠标滚轮增量。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Point`。返回本帧鼠标滚轮增量。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
mouseWheel();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:184](../../library/desktop_gui/desktop_gui.lep.in#L184)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-41"></a>

### dpiScale（42）

**声明**

```lepus
fn dpiScale() -> Point;
```

**行为**

返回窗口的二维 DPI 缩放比例。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Point`。返回窗口的二维 DPI 缩放比例。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
dpiScale();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:185](../../library/desktop_gui/desktop_gui.lep.in#L185)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-42"></a>

### focused（43）

**声明**

```lepus
fn focused() -> bool;
```

**行为**

查询窗口是否获得输入焦点。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。查询窗口是否获得输入焦点。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
focused();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:186](../../library/desktop_gui/desktop_gui.lep.in#L186)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-43"></a>

### time（44）

**声明**

```lepus
fn time() -> float64;
```

**行为**

返回宿主启动后的计时秒数。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`float64`。返回宿主启动后的计时秒数。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
time();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:187](../../library/desktop_gui/desktop_gui.lep.in#L187)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-44"></a>

### beginClip（45）

**声明**

```lepus
fn beginClip(Rect bounds) -> bool;
```

**行为**

按逻辑像素矩形开始裁剪，成功返回 true。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `bounds` | `Rect bounds` | 逻辑像素边界矩形。 | 无 |

**返回值**

`bool`。按逻辑像素矩形开始裁剪，成功返回 true。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
beginClip(bounds);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:188](../../library/desktop_gui/desktop_gui.lep.in#L188)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-45"></a>

### enable（46）

**声明**

```lepus
fn enable(bool value) -> bool;
```

**行为**

设置全局控件输入启用状态。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `bool value` | 本项操作使用的值，含义见行为说明。 | 无 |

**返回值**

`bool`。设置全局控件输入启用状态。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
enable(value);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:189](../../library/desktop_gui/desktop_gui.lep.in#L189)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-46"></a>

### lock（47）

**声明**

```lepus
fn lock(bool value) -> bool;
```

**行为**

设置全局控件锁定状态。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `bool value` | 本项操作使用的值，含义见行为说明。 | 无 |

**返回值**

`bool`。设置全局控件锁定状态。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
lock(value);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:190](../../library/desktop_gui/desktop_gui.lep.in#L190)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-47"></a>

### setAlpha（48）

**声明**

```lepus
fn setAlpha(float64 value) -> bool;
```

**行为**

设置全局控件透明度。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `float64 value` | 本项操作使用的值，含义见行为说明。 | 无 |

**返回值**

`bool`。设置全局控件透明度。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
setAlpha(value);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:191](../../library/desktop_gui/desktop_gui.lep.in#L191)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-48"></a>

### setState（49）

**声明**

```lepus
fn setState(int64 value) -> bool;
```

**行为**

设置全局控件绘制状态。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `int64 value` | 本项操作使用的值，含义见行为说明。 | 无 |

**返回值**

`bool`。设置全局控件绘制状态。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
setState(value);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:192](../../library/desktop_gui/desktop_gui.lep.in#L192)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-49"></a>

### enableTooltips（50）

**声明**

```lepus
fn enableTooltips(bool value) -> bool;
```

**行为**

启用或禁用控件提示。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `bool value` | 本项操作使用的值，含义见行为说明。 | 无 |

**返回值**

`bool`。启用或禁用控件提示。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
enableTooltips(value);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:193](../../library/desktop_gui/desktop_gui.lep.in#L193)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-50"></a>

### resetStyle（51）

**声明**

```lepus
fn resetStyle() -> bool;
```

**行为**

恢复默认控件样式。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。恢复默认控件样式。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
resetStyle();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:194](../../library/desktop_gui/desktop_gui.lep.in#L194)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-51"></a>

### setFontSize（52）

**声明**

```lepus
fn setFontSize(int64 value) -> bool;
```

**行为**

设置控件默认字体大小。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `int64 value` | 本项操作使用的值，含义见行为说明。 | 无 |

**返回值**

`bool`。设置控件默认字体大小。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
setFontSize(value);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:195](../../library/desktop_gui/desktop_gui.lep.in#L195)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-52"></a>

### setTooltip（53）

**声明**

```lepus
fn setTooltip(String text) -> bool;
```

**行为**

设置当前控件提示文本。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`bool`。设置当前控件提示文本。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
setTooltip(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:196](../../library/desktop_gui/desktop_gui.lep.in#L196)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-53"></a>

### rgba（54）

**声明**

```lepus
fn rgba(int64 red, int64 green, int64 blue, int64 alpha) -> uint32;
```

**行为**

把四个 0–255 的颜色通道编码成 RRGGBBAA。

每个颜色通道为 0..255，返回稳定的 RRGGBBAA。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `red` | `int64 red` | 红通道，0–255。 | 无 |
| `green` | `int64 green` | 绿通道，0–255。 | 无 |
| `blue` | `int64 blue` | 蓝通道，0–255。 | 无 |
| `alpha` | `int64 alpha` | 透明通道，0–255。 | 无 |

**返回值**

`uint32`。把四个 0–255 的颜色通道编码成 RRGGBBAA。

**错误与边界**

遵循本页“公共约定与错误边界”。
显式前置检查：`red >= 0 && red <= 255 && green >= 0 && green <= 255 && blue >= 0 && blue <= 255 && alpha >= 0 && alpha <= 255, "颜色通道必须在 0..255"`。

**调用形式**

```lepus
rgba(red, green, blue, alpha);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:198](../../library/desktop_gui/desktop_gui.lep.in#L198)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-54"></a>

### pollEvent（55）

**声明**

```lepus
fn pollEvent() -> Event;
```

**行为**

取出下一项窗口事件；队列为空时返回无效 Event。

把宿主标量事件复制为语言事件。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Event`。取出下一项窗口事件；队列为空时返回无效 Event。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
pollEvent();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:204](../../library/desktop_gui/desktop_gui.lep.in#L204)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-55"></a>

### Widget::isValid（56）

**声明**

```lepus
fn isValid() -> bool;
```

**行为**

检查当前值的宿主句柄或几何边界是否有效。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。检查当前值的宿主句柄或几何边界是否有效。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.isValid();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:228](../../library/desktop_gui/desktop_gui.lep.in#L228)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-56"></a>

### Widget::id（57）

**声明**

```lepus
fn id() -> int64;
```

**行为**

返回宿主控件身份编号。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`int64`。返回宿主控件身份编号。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.id();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:229](../../library/desktop_gui/desktop_gui.lep.in#L229)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-57"></a>

### Widget::clearCallbacks（58）

**声明**

```lepus
fn clearCallbacks();
```

**行为**

清空已注册的回调。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.clearCallbacks();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:230](../../library/desktop_gui/desktop_gui.lep.in#L230)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-58"></a>

### Widget::close（59）

**声明**

```lepus
fn close();
```

**行为**

释放该句柄对应的宿主资源，后续调用须重新检查有效性。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.close();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:235](../../library/desktop_gui/desktop_gui.lep.in#L235)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-59"></a>

### Widget::onEvent（60）

**声明**

```lepus
fn onEvent(void fn(Event) callback);
```

**行为**

登记一般输入事件回调。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `callback` | `void fn(Event) callback` | 同步执行的事件或绘图回调。 | 无 |

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.onEvent(callback);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:236](../../library/desktop_gui/desktop_gui.lep.in#L236)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-60"></a>

### Widget::onClick（61）

**声明**

```lepus
fn onClick(void fn(Event) callback);
```

**行为**

登记点击回调。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `callback` | `void fn(Event) callback` | 同步执行的事件或绘图回调。 | 无 |

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.onClick(callback);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:237](../../library/desktop_gui/desktop_gui.lep.in#L237)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-61"></a>

### Widget::onChange（62）

**声明**

```lepus
fn onChange(void fn(Event) callback);
```

**行为**

登记值变化回调。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `callback` | `void fn(Event) callback` | 同步执行的事件或绘图回调。 | 无 |

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.onChange(callback);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:238](../../library/desktop_gui/desktop_gui.lep.in#L238)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-62"></a>

### Widget::onSubmit（63）

**声明**

```lepus
fn onSubmit(void fn(Event) callback);
```

**行为**

登记提交回调。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `callback` | `void fn(Event) callback` | 同步执行的事件或绘图回调。 | 无 |

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.onSubmit(callback);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:239](../../library/desktop_gui/desktop_gui.lep.in#L239)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-63"></a>

### Widget::onClose（64）

**声明**

```lepus
fn onClose(void fn(Event) callback);
```

**行为**

登记控件关闭回调。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `callback` | `void fn(Event) callback` | 同步执行的事件或绘图回调。 | 无 |

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.onClose(callback);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:240](../../library/desktop_gui/desktop_gui.lep.in#L240)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-64"></a>

### Widget::draw（65）

**声明**

```lepus
fn draw(Rect bounds) -> Event;
```

**行为**

在 bounds 中绘制控件并同步派发回调；同一控件每帧绘制一次。

每帧同一模型绘制一次，回调可关闭控件或窗口。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `bounds` | `Rect bounds` | 逻辑像素边界矩形。 | 无 |

**返回值**

`Event`。在 bounds 中绘制控件并同步派发回调；同一控件每帧绘制一次。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.draw(bounds);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:242](../../library/desktop_gui/desktop_gui.lep.in#L242)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-65"></a>

### Widget::setText（66）

**声明**

```lepus
fn setText(String text) -> bool;
```

**行为**

设置控件的主文本。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`bool`。设置控件的主文本。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.setText(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:260](../../library/desktop_gui/desktop_gui.lep.in#L260)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-66"></a>

### Widget::text（67）

**声明**

```lepus
fn text() -> String;
```

**行为**

读取控件的主文本。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`String`。读取控件的主文本。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.text();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:261](../../library/desktop_gui/desktop_gui.lep.in#L261)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-67"></a>

### Widget::setLeftText（68）

**声明**

```lepus
fn setLeftText(String text) -> bool;
```

**行为**

设置控件的左侧文本。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`bool`。设置控件的左侧文本。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.setLeftText(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:262](../../library/desktop_gui/desktop_gui.lep.in#L262)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-68"></a>

### Widget::setRightText（69）

**声明**

```lepus
fn setRightText(String text) -> bool;
```

**行为**

设置控件的右侧文本。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`bool`。设置控件的右侧文本。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.setRightText(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:263](../../library/desktop_gui/desktop_gui.lep.in#L263)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-69"></a>

### Widget::setMessage（70）

**声明**

```lepus
fn setMessage(String text) -> bool;
```

**行为**

设置控件的消息正文。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`bool`。设置控件的消息正文。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.setMessage(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:264](../../library/desktop_gui/desktop_gui.lep.in#L264)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-70"></a>

### Widget::setButtons（71）

**声明**

```lepus
fn setButtons(String text) -> bool;
```

**行为**

设置控件的按钮文本列表。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`bool`。设置控件的按钮文本列表。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.setButtons(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:265](../../library/desktop_gui/desktop_gui.lep.in#L265)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-71"></a>

### Widget::setItems（72）

**声明**

```lepus
fn setItems(List<String> items) -> bool;
```

**行为**

设置独立字符串项列表；每一项允许包含分号与换行。

分号和换行用于上游的多项文字协议；每项本身不可包含分隔符。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `items` | `List<String> items` | 独立文本项列表。 | 无 |

**返回值**

`bool`。设置独立字符串项列表；每一项允许包含分号与换行。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.setItems(items);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:267](../../library/desktop_gui/desktop_gui.lep.in#L267)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-72"></a>

### Widget::setTextCapacity（73）

**声明**

```lepus
fn setTextCapacity(int64 capacity) -> bool;
```

**行为**

设置控件的文本缓冲容量。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `capacity` | `int64 capacity` | 文本缓冲容量。 | 无 |

**返回值**

`bool`。设置控件的文本缓冲容量。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.setTextCapacity(capacity);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:276](../../library/desktop_gui/desktop_gui.lep.in#L276)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-73"></a>

### Widget::setChecked（74）

**声明**

```lepus
fn setChecked(bool value) -> bool;
```

**行为**

设置控件的勾选状态。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `bool value` | 本项操作使用的值，含义见行为说明。 | 无 |

**返回值**

`bool`。设置控件的勾选状态。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.setChecked(value);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:277](../../library/desktop_gui/desktop_gui.lep.in#L277)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-74"></a>

### Widget::checked（75）

**声明**

```lepus
fn checked() -> bool;
```

**行为**

读取控件的勾选状态。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。读取控件的勾选状态。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.checked();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:278](../../library/desktop_gui/desktop_gui.lep.in#L278)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-75"></a>

### Widget::setEditing（76）

**声明**

```lepus
fn setEditing(bool value) -> bool;
```

**行为**

设置控件的编辑状态。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `bool value` | 本项操作使用的值，含义见行为说明。 | 无 |

**返回值**

`bool`。设置控件的编辑状态。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.setEditing(value);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:279](../../library/desktop_gui/desktop_gui.lep.in#L279)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-76"></a>

### Widget::editing（77）

**声明**

```lepus
fn editing() -> bool;
```

**行为**

读取控件的编辑状态。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。读取控件的编辑状态。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.editing();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:280](../../library/desktop_gui/desktop_gui.lep.in#L280)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-77"></a>

### Widget::setSecret（78）

**声明**

```lepus
fn setSecret(bool value) -> bool;
```

**行为**

设置控件的密码遮蔽状态。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `bool value` | 本项操作使用的值，含义见行为说明。 | 无 |

**返回值**

`bool`。设置控件的密码遮蔽状态。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.setSecret(value);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:281](../../library/desktop_gui/desktop_gui.lep.in#L281)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-78"></a>

### Widget::secret（79）

**声明**

```lepus
fn secret() -> bool;
```

**行为**

读取控件的密码遮蔽状态。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。读取控件的密码遮蔽状态。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.secret();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:282](../../library/desktop_gui/desktop_gui.lep.in#L282)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-79"></a>

### Widget::setVisible（80）

**声明**

```lepus
fn setVisible(bool value) -> bool;
```

**行为**

设置控件的可见状态。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `bool value` | 本项操作使用的值，含义见行为说明。 | 无 |

**返回值**

`bool`。设置控件的可见状态。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.setVisible(value);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:283](../../library/desktop_gui/desktop_gui.lep.in#L283)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-80"></a>

### Widget::visible（81）

**声明**

```lepus
fn visible() -> bool;
```

**行为**

读取控件的可见状态。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。读取控件的可见状态。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.visible();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:284](../../library/desktop_gui/desktop_gui.lep.in#L284)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-81"></a>

### Widget::setEnabled（82）

**声明**

```lepus
fn setEnabled(bool value) -> bool;
```

**行为**

设置控件的输入启用状态。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `bool value` | 本项操作使用的值，含义见行为说明。 | 无 |

**返回值**

`bool`。设置控件的输入启用状态。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.setEnabled(value);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:285](../../library/desktop_gui/desktop_gui.lep.in#L285)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-82"></a>

### Widget::enabled（83）

**声明**

```lepus
fn enabled() -> bool;
```

**行为**

读取控件的输入启用状态。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。读取控件的输入启用状态。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.enabled();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:286](../../library/desktop_gui/desktop_gui.lep.in#L286)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-83"></a>

### Widget::setSelected（84）

**声明**

```lepus
fn setSelected(int64 value) -> bool;
```

**行为**

设置控件的所选项下标。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `int64 value` | 本项操作使用的值，含义见行为说明。 | 无 |

**返回值**

`bool`。设置控件的所选项下标。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.setSelected(value);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:287](../../library/desktop_gui/desktop_gui.lep.in#L287)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-84"></a>

### Widget::selected（85）

**声明**

```lepus
fn selected() -> int64;
```

**行为**

读取控件的所选项下标。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`int64`。读取控件的所选项下标。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.selected();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:288](../../library/desktop_gui/desktop_gui.lep.in#L288)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-85"></a>

### Widget::setNumber（86）

**声明**

```lepus
fn setNumber(int64 value) -> bool;
```

**行为**

设置控件的整数值。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `int64 value` | 本项操作使用的值，含义见行为说明。 | 无 |

**返回值**

`bool`。设置控件的整数值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.setNumber(value);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:289](../../library/desktop_gui/desktop_gui.lep.in#L289)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-86"></a>

### Widget::number（87）

**声明**

```lepus
fn number() -> int64;
```

**行为**

读取控件的整数值。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`int64`。读取控件的整数值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.number();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:290](../../library/desktop_gui/desktop_gui.lep.in#L290)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-87"></a>

### Widget::result（88）

**声明**

```lepus
fn result() -> int64;
```

**行为**

返回控件最近一次交互结果码。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`int64`。返回控件最近一次交互结果码。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.result();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:291](../../library/desktop_gui/desktop_gui.lep.in#L291)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-88"></a>

### Widget::setScrollIndex（89）

**声明**

```lepus
fn setScrollIndex(int64 value) -> bool;
```

**行为**

设置控件的滚动项下标。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `int64 value` | 本项操作使用的值，含义见行为说明。 | 无 |

**返回值**

`bool`。设置控件的滚动项下标。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.setScrollIndex(value);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:292](../../library/desktop_gui/desktop_gui.lep.in#L292)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-89"></a>

### Widget::scrollIndex（90）

**声明**

```lepus
fn scrollIndex() -> int64;
```

**行为**

读取控件的滚动项下标。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`int64`。读取控件的滚动项下标。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.scrollIndex();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:293](../../library/desktop_gui/desktop_gui.lep.in#L293)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-90"></a>

### Widget::focusIndex（91）

**声明**

```lepus
fn focusIndex() -> int64;
```

**行为**

返回当前获得焦点的列表项下标。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`int64`。返回当前获得焦点的列表项下标。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.focusIndex();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:294](../../library/desktop_gui/desktop_gui.lep.in#L294)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-91"></a>

### Widget::setRange（92）

**声明**

```lepus
fn setRange(float64 minimum, float64 maximum) -> bool;
```

**行为**

设置控件的最小值和最大值。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `minimum` | `float64 minimum` | 允许的最小值。 | 无 |
| `maximum` | `float64 maximum` | 最大值或一次派发的事件上限，依本项行为解释。 | 无 |

**返回值**

`bool`。设置控件的最小值和最大值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.setRange(minimum, maximum);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:295](../../library/desktop_gui/desktop_gui.lep.in#L295)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-92"></a>

### Widget::setValue（93）

**声明**

```lepus
fn setValue(float64 value) -> bool;
```

**行为**

设置控件的浮点值。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `float64 value` | 本项操作使用的值，含义见行为说明。 | 无 |

**返回值**

`bool`。设置控件的浮点值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.setValue(value);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:296](../../library/desktop_gui/desktop_gui.lep.in#L296)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-93"></a>

### Widget::value（94）

**声明**

```lepus
fn value() -> float64;
```

**行为**

读取控件的浮点值。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`float64`。读取控件的浮点值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.value();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:297](../../library/desktop_gui/desktop_gui.lep.in#L297)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-94"></a>

### Widget::setColor（95）

**声明**

```lepus
fn setColor(uint32 rgba) -> bool;
```

**行为**

设置控件的RRGGBBAA 颜色值。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `rgba` | `uint32 rgba` | RRGGBBAA 颜色编码。 | 无 |

**返回值**

`bool`。设置控件的RRGGBBAA 颜色值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.setColor(rgba);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:298](../../library/desktop_gui/desktop_gui.lep.in#L298)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-95"></a>

### Widget::color（96）

**声明**

```lepus
fn color() -> uint32;
```

**行为**

读取控件的RRGGBBAA 颜色值。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`uint32`。读取控件的RRGGBBAA 颜色值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.color();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:299](../../library/desktop_gui/desktop_gui.lep.in#L299)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-96"></a>

### Widget::setHsv（97）

**声明**

```lepus
fn setHsv(float64 hue, float64 saturation, float64 brightness) -> bool;
```

**行为**

设置控件的HSV 颜色分量。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `hue` | `float64 hue` | HSV 色相。 | 无 |
| `saturation` | `float64 saturation` | HSV 饱和度。 | 无 |
| `brightness` | `float64 brightness` | HSV 明度。 | 无 |

**返回值**

`bool`。设置控件的HSV 颜色分量。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.setHsv(hue, saturation, brightness);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:300](../../library/desktop_gui/desktop_gui.lep.in#L300)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-97"></a>

### Widget::hue（98）

**声明**

```lepus
fn hue() -> float64;
```

**行为**

返回 HSV 色相。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`float64`。返回 HSV 色相。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.hue();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:304](../../library/desktop_gui/desktop_gui.lep.in#L304)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-98"></a>

### Widget::saturation（99）

**声明**

```lepus
fn saturation() -> float64;
```

**行为**

返回 HSV 饱和度。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`float64`。返回 HSV 饱和度。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.saturation();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:305](../../library/desktop_gui/desktop_gui.lep.in#L305)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-99"></a>

### Widget::brightness（100）

**声明**

```lepus
fn brightness() -> float64;
```

**行为**

返回 HSV 明度。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`float64`。返回 HSV 明度。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.brightness();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:306](../../library/desktop_gui/desktop_gui.lep.in#L306)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-100"></a>

### Widget::setSpacing（101）

**声明**

```lepus
fn setSpacing(float64 spacing, int64 subdivisions) -> bool;
```

**行为**

设置控件的网格间距及细分数。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `spacing` | `float64 spacing` | 字距或网格间距，依本项行为解释。 | 无 |
| `subdivisions` | `int64 subdivisions` | 网格细分数。 | 无 |

**返回值**

`bool`。设置控件的网格间距及细分数。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.setSpacing(spacing, subdivisions);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:307](../../library/desktop_gui/desktop_gui.lep.in#L307)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-101"></a>

### Widget::setContent（102）

**声明**

```lepus
fn setContent(Rect bounds) -> bool;
```

**行为**

设置控件的可滚动内容矩形。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `bounds` | `Rect bounds` | 逻辑像素边界矩形。 | 无 |

**返回值**

`bool`。设置控件的可滚动内容矩形。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.setContent(bounds);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:310](../../library/desktop_gui/desktop_gui.lep.in#L310)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-102"></a>

### Widget::viewport（103）

**声明**

```lepus
fn viewport() -> Rect;
```

**行为**

返回滚动面板可视矩形。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Rect`。返回滚动面板可视矩形。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.viewport();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:314](../../library/desktop_gui/desktop_gui.lep.in#L314)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-103"></a>

### Widget::scrollOffset（104）

**声明**

```lepus
fn scrollOffset() -> Point;
```

**行为**

返回滚动面板的二维偏移。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Point`。返回滚动面板的二维偏移。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.scrollOffset();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:315](../../library/desktop_gui/desktop_gui.lep.in#L315)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-104"></a>

### Widget::setScrollOffset（105）

**声明**

```lepus
fn setScrollOffset(float64 x, float64 y) -> bool;
```

**行为**

设置控件的二维滚动偏移。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `x` | `float64 x` | 逻辑像素横坐标。 | 无 |
| `y` | `float64 y` | 逻辑像素纵坐标。 | 无 |

**返回值**

`bool`。设置控件的二维滚动偏移。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.setScrollOffset(x, y);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:316](../../library/desktop_gui/desktop_gui.lep.in#L316)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-105"></a>

### Widget::beginContent（106）

**声明**

```lepus
fn beginContent() -> bool;
```

**行为**

开始绘制滚动面板内容，调用后需与 endClip 配对。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。开始绘制滚动面板内容，调用后需与 endClip 配对。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.beginContent();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:320](../../library/desktop_gui/desktop_gui.lep.in#L320)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-106"></a>

### createControl（107）

**声明**

```lepus
fn createControl(int64 kind, String text) -> Widget;
```

**行为**

按控件种类创建窗口拥有的 Widget；失败返回无效句柄。

创建指定种类；通常使用下方具名工厂，失败可用 isValid 检查。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `kind` | `int64 kind` | 控件种类编号。 | 无 |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`Widget`。按控件种类创建窗口拥有的 Widget；失败返回无效句柄。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
createControl(kind, text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:324](../../library/desktop_gui/desktop_gui.lep.in#L324)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-107"></a>

### controlCount（108）

**声明**

```lepus
fn controlCount() -> int64;
```

**行为**

返回生成清单支持的控件种类数量。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`int64`。返回生成清单支持的控件种类数量。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
controlCount();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:329](../../library/desktop_gui/desktop_gui.lep.in#L329)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-108"></a>

### windowBox（109）

**声明**

```lepus
Widget windowBox(String text);
```

**行为**

创建 windowBox 控件状态；由窗口拥有，draw 时同步派发变化。

创建 GuiWindowBox 对应的控件状态，绘制时同步派发变化。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`Widget`。创建 windowBox 控件状态；由窗口拥有，draw 时同步派发变化。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
windowBox(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:331](../../library/desktop_gui/desktop_gui.lep.in#L331)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-109"></a>

### groupBox（110）

**声明**

```lepus
Widget groupBox(String text);
```

**行为**

创建 groupBox 控件状态；由窗口拥有，draw 时同步派发变化。

创建 GuiGroupBox 对应的控件状态，绘制时同步派发变化。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`Widget`。创建 groupBox 控件状态；由窗口拥有，draw 时同步派发变化。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
groupBox(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:333](../../library/desktop_gui/desktop_gui.lep.in#L333)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-110"></a>

### line（111）

**声明**

```lepus
Widget line(String text);
```

**行为**

创建 line 控件状态；由窗口拥有，draw 时同步派发变化。

创建 GuiLine 对应的控件状态，绘制时同步派发变化。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`Widget`。创建 line 控件状态；由窗口拥有，draw 时同步派发变化。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
line(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:335](../../library/desktop_gui/desktop_gui.lep.in#L335)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-111"></a>

### panel（112）

**声明**

```lepus
Widget panel(String text);
```

**行为**

创建 panel 控件状态；由窗口拥有，draw 时同步派发变化。

创建 GuiPanel 对应的控件状态，绘制时同步派发变化。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`Widget`。创建 panel 控件状态；由窗口拥有，draw 时同步派发变化。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
panel(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:337](../../library/desktop_gui/desktop_gui.lep.in#L337)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-112"></a>

### tabBar（113）

**声明**

```lepus
Widget tabBar(String text);
```

**行为**

创建 tabBar 控件状态；由窗口拥有，draw 时同步派发变化。

创建 GuiTabBar 对应的控件状态，绘制时同步派发变化。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`Widget`。创建 tabBar 控件状态；由窗口拥有，draw 时同步派发变化。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
tabBar(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:339](../../library/desktop_gui/desktop_gui.lep.in#L339)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-113"></a>

### scrollPanel（114）

**声明**

```lepus
Widget scrollPanel(String text);
```

**行为**

创建 scrollPanel 控件状态；由窗口拥有，draw 时同步派发变化。

创建 GuiScrollPanel 对应的控件状态，绘制时同步派发变化。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`Widget`。创建 scrollPanel 控件状态；由窗口拥有，draw 时同步派发变化。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
scrollPanel(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:341](../../library/desktop_gui/desktop_gui.lep.in#L341)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-114"></a>

### label（115）

**声明**

```lepus
Widget label(String text);
```

**行为**

创建 label 控件状态；由窗口拥有，draw 时同步派发变化。

创建 GuiLabel 对应的控件状态，绘制时同步派发变化。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`Widget`。创建 label 控件状态；由窗口拥有，draw 时同步派发变化。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
label(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:343](../../library/desktop_gui/desktop_gui.lep.in#L343)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-115"></a>

### button（116）

**声明**

```lepus
Widget button(String text);
```

**行为**

创建 button 控件状态；由窗口拥有，draw 时同步派发变化。

创建 GuiButton 对应的控件状态，绘制时同步派发变化。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`Widget`。创建 button 控件状态；由窗口拥有，draw 时同步派发变化。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
button(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:345](../../library/desktop_gui/desktop_gui.lep.in#L345)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-116"></a>

### labelButton（117）

**声明**

```lepus
Widget labelButton(String text);
```

**行为**

创建 labelButton 控件状态；由窗口拥有，draw 时同步派发变化。

创建 GuiLabelButton 对应的控件状态，绘制时同步派发变化。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`Widget`。创建 labelButton 控件状态；由窗口拥有，draw 时同步派发变化。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
labelButton(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:347](../../library/desktop_gui/desktop_gui.lep.in#L347)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-117"></a>

### toggle（118）

**声明**

```lepus
Widget toggle(String text);
```

**行为**

创建 toggle 控件状态；由窗口拥有，draw 时同步派发变化。

创建 GuiToggle 对应的控件状态，绘制时同步派发变化。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`Widget`。创建 toggle 控件状态；由窗口拥有，draw 时同步派发变化。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
toggle(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:349](../../library/desktop_gui/desktop_gui.lep.in#L349)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-118"></a>

### toggleGroup（119）

**声明**

```lepus
Widget toggleGroup(String text);
```

**行为**

创建 toggleGroup 控件状态；由窗口拥有，draw 时同步派发变化。

创建 GuiToggleGroup 对应的控件状态，绘制时同步派发变化。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`Widget`。创建 toggleGroup 控件状态；由窗口拥有，draw 时同步派发变化。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
toggleGroup(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:351](../../library/desktop_gui/desktop_gui.lep.in#L351)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-119"></a>

### toggleSlider（120）

**声明**

```lepus
Widget toggleSlider(String text);
```

**行为**

创建 toggleSlider 控件状态；由窗口拥有，draw 时同步派发变化。

创建 GuiToggleSlider 对应的控件状态，绘制时同步派发变化。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`Widget`。创建 toggleSlider 控件状态；由窗口拥有，draw 时同步派发变化。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
toggleSlider(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:353](../../library/desktop_gui/desktop_gui.lep.in#L353)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-120"></a>

### checkBox（121）

**声明**

```lepus
Widget checkBox(String text);
```

**行为**

创建 checkBox 控件状态；由窗口拥有，draw 时同步派发变化。

创建 GuiCheckBox 对应的控件状态，绘制时同步派发变化。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`Widget`。创建 checkBox 控件状态；由窗口拥有，draw 时同步派发变化。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
checkBox(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:355](../../library/desktop_gui/desktop_gui.lep.in#L355)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-121"></a>

### comboBox（122）

**声明**

```lepus
Widget comboBox(String text);
```

**行为**

创建 comboBox 控件状态；由窗口拥有，draw 时同步派发变化。

创建 GuiComboBox 对应的控件状态，绘制时同步派发变化。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`Widget`。创建 comboBox 控件状态；由窗口拥有，draw 时同步派发变化。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
comboBox(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:357](../../library/desktop_gui/desktop_gui.lep.in#L357)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-122"></a>

### dropdownBox（123）

**声明**

```lepus
Widget dropdownBox(String text);
```

**行为**

创建 dropdownBox 控件状态；由窗口拥有，draw 时同步派发变化。

创建 GuiDropdownBox 对应的控件状态，绘制时同步派发变化。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`Widget`。创建 dropdownBox 控件状态；由窗口拥有，draw 时同步派发变化。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
dropdownBox(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:359](../../library/desktop_gui/desktop_gui.lep.in#L359)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-123"></a>

### spinner（124）

**声明**

```lepus
Widget spinner(String text);
```

**行为**

创建 spinner 控件状态；由窗口拥有，draw 时同步派发变化。

创建 GuiSpinner 对应的控件状态，绘制时同步派发变化。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`Widget`。创建 spinner 控件状态；由窗口拥有，draw 时同步派发变化。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
spinner(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:361](../../library/desktop_gui/desktop_gui.lep.in#L361)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-124"></a>

### valueBox（125）

**声明**

```lepus
Widget valueBox(String text);
```

**行为**

创建 valueBox 控件状态；由窗口拥有，draw 时同步派发变化。

创建 GuiValueBox 对应的控件状态，绘制时同步派发变化。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`Widget`。创建 valueBox 控件状态；由窗口拥有，draw 时同步派发变化。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
valueBox(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:363](../../library/desktop_gui/desktop_gui.lep.in#L363)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-125"></a>

### textBox（126）

**声明**

```lepus
Widget textBox(String text);
```

**行为**

创建 textBox 控件状态；由窗口拥有，draw 时同步派发变化。

创建 GuiTextBox 对应的控件状态，绘制时同步派发变化。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`Widget`。创建 textBox 控件状态；由窗口拥有，draw 时同步派发变化。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
textBox(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:365](../../library/desktop_gui/desktop_gui.lep.in#L365)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-126"></a>

### slider（127）

**声明**

```lepus
Widget slider(String text);
```

**行为**

创建 slider 控件状态；由窗口拥有，draw 时同步派发变化。

创建 GuiSlider 对应的控件状态，绘制时同步派发变化。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`Widget`。创建 slider 控件状态；由窗口拥有，draw 时同步派发变化。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
slider(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:367](../../library/desktop_gui/desktop_gui.lep.in#L367)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-127"></a>

### sliderBar（128）

**声明**

```lepus
Widget sliderBar(String text);
```

**行为**

创建 sliderBar 控件状态；由窗口拥有，draw 时同步派发变化。

创建 GuiSliderBar 对应的控件状态，绘制时同步派发变化。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`Widget`。创建 sliderBar 控件状态；由窗口拥有，draw 时同步派发变化。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
sliderBar(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:369](../../library/desktop_gui/desktop_gui.lep.in#L369)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-128"></a>

### progressBar（129）

**声明**

```lepus
Widget progressBar(String text);
```

**行为**

创建 progressBar 控件状态；由窗口拥有，draw 时同步派发变化。

创建 GuiProgressBar 对应的控件状态，绘制时同步派发变化。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`Widget`。创建 progressBar 控件状态；由窗口拥有，draw 时同步派发变化。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
progressBar(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:371](../../library/desktop_gui/desktop_gui.lep.in#L371)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-129"></a>

### statusBar（130）

**声明**

```lepus
Widget statusBar(String text);
```

**行为**

创建 statusBar 控件状态；由窗口拥有，draw 时同步派发变化。

创建 GuiStatusBar 对应的控件状态，绘制时同步派发变化。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`Widget`。创建 statusBar 控件状态；由窗口拥有，draw 时同步派发变化。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
statusBar(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:373](../../library/desktop_gui/desktop_gui.lep.in#L373)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-130"></a>

### dummyRec（131）

**声明**

```lepus
Widget dummyRec(String text);
```

**行为**

创建 dummyRec 控件状态；由窗口拥有，draw 时同步派发变化。

创建 GuiDummyRec 对应的控件状态，绘制时同步派发变化。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`Widget`。创建 dummyRec 控件状态；由窗口拥有，draw 时同步派发变化。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
dummyRec(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:375](../../library/desktop_gui/desktop_gui.lep.in#L375)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-131"></a>

### grid（132）

**声明**

```lepus
Widget grid(String text);
```

**行为**

创建 grid 控件状态；由窗口拥有，draw 时同步派发变化。

创建 GuiGrid 对应的控件状态，绘制时同步派发变化。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`Widget`。创建 grid 控件状态；由窗口拥有，draw 时同步派发变化。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
grid(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:377](../../library/desktop_gui/desktop_gui.lep.in#L377)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-132"></a>

### listView（133）

**声明**

```lepus
Widget listView(String text);
```

**行为**

创建 listView 控件状态；由窗口拥有，draw 时同步派发变化。

创建 GuiListView 对应的控件状态，绘制时同步派发变化。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`Widget`。创建 listView 控件状态；由窗口拥有，draw 时同步派发变化。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
listView(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:379](../../library/desktop_gui/desktop_gui.lep.in#L379)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-133"></a>

### listViewEx（134）

**声明**

```lepus
Widget listViewEx(String text);
```

**行为**

创建 listViewEx 控件状态；由窗口拥有，draw 时同步派发变化。

创建 GuiListViewEx 对应的控件状态，绘制时同步派发变化。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`Widget`。创建 listViewEx 控件状态；由窗口拥有，draw 时同步派发变化。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
listViewEx(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:381](../../library/desktop_gui/desktop_gui.lep.in#L381)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-134"></a>

### messageBox（135）

**声明**

```lepus
Widget messageBox(String text);
```

**行为**

创建 messageBox 控件状态；由窗口拥有，draw 时同步派发变化。

创建 GuiMessageBox 对应的控件状态，绘制时同步派发变化。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`Widget`。创建 messageBox 控件状态；由窗口拥有，draw 时同步派发变化。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
messageBox(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:383](../../library/desktop_gui/desktop_gui.lep.in#L383)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-135"></a>

### textInputBox（136）

**声明**

```lepus
Widget textInputBox(String text);
```

**行为**

创建 textInputBox 控件状态；由窗口拥有，draw 时同步派发变化。

创建 GuiTextInputBox 对应的控件状态，绘制时同步派发变化。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`Widget`。创建 textInputBox 控件状态；由窗口拥有，draw 时同步派发变化。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
textInputBox(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:385](../../library/desktop_gui/desktop_gui.lep.in#L385)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-136"></a>

### colorPicker（137）

**声明**

```lepus
Widget colorPicker(String text);
```

**行为**

创建 colorPicker 控件状态；由窗口拥有，draw 时同步派发变化。

创建 GuiColorPicker 对应的控件状态，绘制时同步派发变化。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`Widget`。创建 colorPicker 控件状态；由窗口拥有，draw 时同步派发变化。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
colorPicker(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:387](../../library/desktop_gui/desktop_gui.lep.in#L387)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-137"></a>

### colorPanel（138）

**声明**

```lepus
Widget colorPanel(String text);
```

**行为**

创建 colorPanel 控件状态；由窗口拥有，draw 时同步派发变化。

创建 GuiColorPanel 对应的控件状态，绘制时同步派发变化。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`Widget`。创建 colorPanel 控件状态；由窗口拥有，draw 时同步派发变化。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
colorPanel(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:389](../../library/desktop_gui/desktop_gui.lep.in#L389)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-138"></a>

### colorBarAlpha（139）

**声明**

```lepus
Widget colorBarAlpha(String text);
```

**行为**

创建 colorBarAlpha 控件状态；由窗口拥有，draw 时同步派发变化。

创建 GuiColorBarAlpha 对应的控件状态，绘制时同步派发变化。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`Widget`。创建 colorBarAlpha 控件状态；由窗口拥有，draw 时同步派发变化。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
colorBarAlpha(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:391](../../library/desktop_gui/desktop_gui.lep.in#L391)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-139"></a>

### colorBarHue（140）

**声明**

```lepus
Widget colorBarHue(String text);
```

**行为**

创建 colorBarHue 控件状态；由窗口拥有，draw 时同步派发变化。

创建 GuiColorBarHue 对应的控件状态，绘制时同步派发变化。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`Widget`。创建 colorBarHue 控件状态；由窗口拥有，draw 时同步派发变化。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
colorBarHue(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:393](../../library/desktop_gui/desktop_gui.lep.in#L393)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-140"></a>

### colorPickerHsv（141）

**声明**

```lepus
Widget colorPickerHsv(String text);
```

**行为**

创建 colorPickerHsv 控件状态；由窗口拥有，draw 时同步派发变化。

创建 GuiColorPickerHSV 对应的控件状态，绘制时同步派发变化。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`Widget`。创建 colorPickerHsv 控件状态；由窗口拥有，draw 时同步派发变化。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
colorPickerHsv(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:395](../../library/desktop_gui/desktop_gui.lep.in#L395)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-141"></a>

### colorPanelHsv（142）

**声明**

```lepus
Widget colorPanelHsv(String text);
```

**行为**

创建 colorPanelHsv 控件状态；由窗口拥有，draw 时同步派发变化。

创建 GuiColorPanelHSV 对应的控件状态，绘制时同步派发变化。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`Widget`。创建 colorPanelHsv 控件状态；由窗口拥有，draw 时同步派发变化。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
colorPanelHsv(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:397](../../library/desktop_gui/desktop_gui.lep.in#L397)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-142"></a>

### controlName（143）

**声明**

```lepus
fn controlName(int64 index) -> String;
```

**行为**

返回清单下标对应的控件工厂名称；越界返回空串。

查询清单中的控件名称，非法下标返回空串。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `index` | `int64 index` | 从零开始的下标。 | 无 |

**返回值**

`String`。返回清单下标对应的控件工厂名称；越界返回空串。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
controlName(index);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:399](../../library/desktop_gui/desktop_gui.lep.in#L399)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-143"></a>

### frameActive（144）

**声明**

```lepus
fn frameActive() -> bool;
```

**行为**

查询当前是否位于 beginFrame/endFrame 之间。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。查询当前是否位于 beginFrame/endFrame 之间。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
frameActive();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:438](../../library/desktop_gui/desktop_gui.lep.in#L438)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-144"></a>

### inputEnabled（145）

**声明**

```lepus
fn inputEnabled() -> bool;
```

**行为**

查询当前控件输入是否启用。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。查询当前控件输入是否启用。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
inputEnabled();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:440](../../library/desktop_gui/desktop_gui.lep.in#L440)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-145"></a>

### frameCount（146）

**声明**

```lepus
fn frameCount() -> uint64;
```

**行为**

返回当前窗口已开始的帧数。

当前绘制帧；只在创建窗口的线程上读取。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`uint64`。返回当前窗口已开始的帧数。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
frameCount();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:444](../../library/desktop_gui/desktop_gui.lep.in#L444)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-146"></a>

### clipBounds（147）

**声明**

```lepus
fn clipBounds() -> Rect;
```

**行为**

返回当前逻辑像素裁剪矩形。

当前逻辑像素裁剪区，可用于自定义控件的命中测试。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Rect`。返回当前逻辑像素裁剪矩形。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
clipBounds();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:451](../../library/desktop_gui/desktop_gui.lep.in#L451)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-147"></a>

### drawPixel（148）

**声明**

```lepus
fn drawPixel(Point point, uint32 color) -> bool;
```

**行为**

绘制指定位置的像素。

绘图仅在 beginFrame/endFrame 内执行；颜色为 RRGGBBAA。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `point` | `Point point` | 像素位置。 | 无 |
| `color` | `uint32 color` | RRGGBBAA 颜色编码。 | 无 |

**返回值**

`bool`。绘制指定位置的像素。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
drawPixel(point, color);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:477](../../library/desktop_gui/desktop_gui.lep.in#L477)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-148"></a>

### drawLine（149）

**声明**

```lepus
fn drawLine(Point start, Point end, float64 thickness, uint32 color) -> bool;
```

**行为**

按指定线宽绘制线段。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `start` | `Point start` | 起点。 | 无 |
| `end` | `Point end` | 终点。 | 无 |
| `thickness` | `float64 thickness` | 线宽；支持填充的图形使用零表示填充。 | 无 |
| `color` | `uint32 color` | RRGGBBAA 颜色编码。 | 无 |

**返回值**

`bool`。按指定线宽绘制线段。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
drawLine(start, end, thickness, color);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:478](../../library/desktop_gui/desktop_gui.lep.in#L478)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-149"></a>

### drawRectangle（150）

**声明**

```lepus
fn drawRectangle(Rect bounds, uint32 color, float64 thickness = 0, float64 roundness = 0) -> bool;
```

**行为**

绘制矩形；thickness 为零时填充，否则画边框，roundness 为 0–1。

thickness 为零填充矩形；大于零绘制边框，roundness 为 0..1。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `bounds` | `Rect bounds` | 逻辑像素边界矩形。 | 无 |
| `color` | `uint32 color` | RRGGBBAA 颜色编码。 | 无 |
| `thickness` | `float64 thickness` | 线宽；支持填充的图形使用零表示填充。 | `0` |
| `roundness` | `float64 roundness` | 圆角比例，0–1。 | `0` |

**返回值**

`bool`。绘制矩形；thickness 为零时填充，否则画边框，roundness 为 0–1。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
drawRectangle(bounds, color, thickness, roundness);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:480](../../library/desktop_gui/desktop_gui.lep.in#L480)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-150"></a>

### drawCircle（151）

**声明**

```lepus
fn drawCircle(Point center, float64 radius, uint32 color, float64 thickness = 0) -> bool;
```

**行为**

绘制圆；thickness 为零时填充，否则画边框。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `center` | `Point center` | 图形中心。 | 无 |
| `radius` | `float64 radius` | 圆半径或椭圆二维半径。 | 无 |
| `color` | `uint32 color` | RRGGBBAA 颜色编码。 | 无 |
| `thickness` | `float64 thickness` | 线宽；支持填充的图形使用零表示填充。 | `0` |

**返回值**

`bool`。绘制圆；thickness 为零时填充，否则画边框。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
drawCircle(center, radius, color, thickness);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:481](../../library/desktop_gui/desktop_gui.lep.in#L481)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-151"></a>

### drawEllipse（152）

**声明**

```lepus
fn drawEllipse(Point center, Point radius, uint32 color, bool outline = false) -> bool;
```

**行为**

绘制椭圆，outline 决定只画轮廓。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `center` | `Point center` | 图形中心。 | 无 |
| `radius` | `Point radius` | 圆半径或椭圆二维半径。 | 无 |
| `color` | `uint32 color` | RRGGBBAA 颜色编码。 | 无 |
| `outline` | `bool outline` | 是否只绘制轮廓。 | `false` |

**返回值**

`bool`。绘制椭圆，outline 决定只画轮廓。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
drawEllipse(center, radius, color, outline);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:482](../../library/desktop_gui/desktop_gui.lep.in#L482)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-152"></a>

### drawTriangle（153）

**声明**

```lepus
fn drawTriangle(Point a, Point b, Point c, uint32 color, bool outline = false) -> bool;
```

**行为**

绘制三个顶点确定的三角形，outline 决定只画轮廓。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `a` | `Point a` | 第一个顶点。 | 无 |
| `b` | `Point b` | 第二个顶点。 | 无 |
| `c` | `Point c` | 第三个顶点。 | 无 |
| `color` | `uint32 color` | RRGGBBAA 颜色编码。 | 无 |
| `outline` | `bool outline` | 是否只绘制轮廓。 | `false` |

**返回值**

`bool`。绘制三个顶点确定的三角形，outline 决定只画轮廓。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
drawTriangle(a, b, c, color, outline);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:483](../../library/desktop_gui/desktop_gui.lep.in#L483)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-153"></a>

### drawPolygon（154）

**声明**

```lepus
fn drawPolygon(Point center, int64 sides, float64 radius, float64 rotation, uint32 color, float64 thickness = 0) -> bool;
```

**行为**

绘制指定边数、半径和旋转角的正多边形。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `center` | `Point center` | 图形中心。 | 无 |
| `sides` | `int64 sides` | 正多边形边数。 | 无 |
| `radius` | `float64 radius` | 圆半径或椭圆二维半径。 | 无 |
| `rotation` | `float64 rotation` | 旋转角度，单位为度。 | 无 |
| `color` | `uint32 color` | RRGGBBAA 颜色编码。 | 无 |
| `thickness` | `float64 thickness` | 线宽；支持填充的图形使用零表示填充。 | `0` |

**返回值**

`bool`。绘制指定边数、半径和旋转角的正多边形。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
drawPolygon(center, sides, radius, rotation, color, thickness);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:484](../../library/desktop_gui/desktop_gui.lep.in#L484)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-154"></a>

### drawBezier（155）

**声明**

```lepus
fn drawBezier(Point start, Point first_control, Point second_control, Point end, float64 thickness, uint32 color) -> bool;
```

**行为**

用起点、终点和两个控制点绘制三次贝塞尔曲线。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `start` | `Point start` | 起点。 | 无 |
| `first_control` | `Point first_control` | 第一控制点。 | 无 |
| `second_control` | `Point second_control` | 第二控制点。 | 无 |
| `end` | `Point end` | 终点。 | 无 |
| `thickness` | `float64 thickness` | 线宽；支持填充的图形使用零表示填充。 | 无 |
| `color` | `uint32 color` | RRGGBBAA 颜色编码。 | 无 |

**返回值**

`bool`。用起点、终点和两个控制点绘制三次贝塞尔曲线。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
drawBezier(start, first_control, second_control, end, thickness, color);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:485](../../library/desktop_gui/desktop_gui.lep.in#L485)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-155"></a>

### drawRing（156）

**声明**

```lepus
fn drawRing(Point center, float64 inner_radius, float64 outer_radius, float64 start_angle, float64 end_angle, uint32 color) -> bool;
```

**行为**

按内外半径和起止角度绘制环扇形，角度使用度，内半径为零时为扇形。

以角度制绘制环带；inner_radius 为零时绘制扇形。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `center` | `Point center` | 图形中心。 | 无 |
| `inner_radius` | `float64 inner_radius` | 内半径。 | 无 |
| `outer_radius` | `float64 outer_radius` | 外半径。 | 无 |
| `start_angle` | `float64 start_angle` | 起始角度，单位为度。 | 无 |
| `end_angle` | `float64 end_angle` | 终止角度，单位为度。 | 无 |
| `color` | `uint32 color` | RRGGBBAA 颜色编码。 | 无 |

**返回值**

`bool`。按内外半径和起止角度绘制环扇形，角度使用度，内半径为零时为扇形。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
drawRing(center, inner_radius, outer_radius, start_angle, end_angle, color);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:487](../../library/desktop_gui/desktop_gui.lep.in#L487)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-156"></a>

### drawText（157）

**声明**

```lepus
fn drawText(String text, Point position, float64 size, uint32 color, float64 spacing = 1) -> bool;
```

**行为**

按指定位置、字号、字距和颜色绘制文本。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |
| `position` | `Point position` | 文本绘制位置。 | 无 |
| `size` | `float64 size` | 字体大小。 | 无 |
| `color` | `uint32 color` | RRGGBBAA 颜色编码。 | 无 |
| `spacing` | `float64 spacing` | 字距或网格间距，依本项行为解释。 | `1` |

**返回值**

`bool`。按指定位置、字号、字距和颜色绘制文本。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
drawText(text, position, size, color, spacing);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:488](../../library/desktop_gui/desktop_gui.lep.in#L488)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-157"></a>

### measureText（158）

**声明**

```lepus
fn measureText(String text, float64 size, float64 spacing = 1) -> Point;
```

**行为**

返回指定字号及字距下文本的二维尺寸。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |
| `size` | `float64 size` | 字体大小。 | 无 |
| `spacing` | `float64 spacing` | 字距或网格间距，依本项行为解释。 | `1` |

**返回值**

`Point`。返回指定字号及字距下文本的二维尺寸。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
measureText(text, size, spacing);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:489](../../library/desktop_gui/desktop_gui.lep.in#L489)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-158"></a>

### Texture::isValid（159）

**声明**

```lepus
fn isValid() -> bool;
```

**行为**

检查纹理句柄是否仍有效。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。检查纹理句柄是否仍有效。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.isValid();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:505](../../library/desktop_gui/desktop_gui.lep.in#L505)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-159"></a>

### Texture::close（160）

**声明**

```lepus
fn close();
```

**行为**

卸载该纹理。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.close();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:506](../../library/desktop_gui/desktop_gui.lep.in#L506)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-160"></a>

### Texture::size（161）

**声明**

```lepus
fn size() -> Point;
```

**行为**

返回纹理的像素宽高。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Point`。返回纹理的像素宽高。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.size();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:507](../../library/desktop_gui/desktop_gui.lep.in#L507)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-161"></a>

### Texture::draw（162）

**声明**

```lepus
fn draw(Rect destination, uint32 tint = (uint32)4294967295) -> bool;
```

**行为**

将完整纹理绘制到目标矩形并乘以 tint 颜色。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `destination` | `Rect destination` | 目标矩形。 | 无 |
| `tint` | `uint32 tint` | 乘到纹理上的 RRGGBBAA 颜色，默认全白不改变颜色。 | `(uint32)4294967295` |

**返回值**

`bool`。将完整纹理绘制到目标矩形并乘以 tint 颜色。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.draw(destination, tint);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:508](../../library/desktop_gui/desktop_gui.lep.in#L508)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-162"></a>

### Texture::drawRegion（163）

**声明**

```lepus
fn drawRegion(Rect source, Rect destination, Point origin, float64 rotation, uint32 tint = (uint32)4294967295) -> bool;
```

**行为**

按源矩形、目标矩形、旋转原点、角度和 tint 绘制纹理区域。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `Rect source` | 纹理源矩形。 | 无 |
| `destination` | `Rect destination` | 目标矩形。 | 无 |
| `origin` | `Point origin` | 旋转原点。 | 无 |
| `rotation` | `float64 rotation` | 旋转角度，单位为度。 | 无 |
| `tint` | `uint32 tint` | 乘到纹理上的 RRGGBBAA 颜色，默认全白不改变颜色。 | `(uint32)4294967295` |

**返回值**

`bool`。按源矩形、目标矩形、旋转原点、角度和 tint 绘制纹理区域。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.drawRegion(source, destination, origin, rotation, tint);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:513](../../library/desktop_gui/desktop_gui.lep.in#L513)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-163"></a>

### loadTexture（164）

**声明**

```lepus
fn loadTexture(String path) -> Texture;
```

**行为**

加载窗口拥有的 GPU 纹理；失败返回无效 Texture。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `path` | `String path` | 输入文件路径。 | 无 |

**返回值**

`Texture`。加载窗口拥有的 GPU 纹理；失败返回无效 Texture。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
loadTexture(path);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:517](../../library/desktop_gui/desktop_gui.lep.in#L517)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-164"></a>

### customEvent（165）

**声明**

```lepus
fn customEvent(String name, String text = "", int64 code = 0, float64 value = 0) -> Event;
```

**行为**

创建独立拥有名称、文本、整数码和浮点值的自定义事件。

创建带名称与可独立拥有负载的用户事件。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `name` | `String name` | 属性或事件的精确名称。 | 无 |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | `""` |
| `code` | `int64 code` | 自定义整数事件码。 | `0` |
| `value` | `float64 value` | 本项操作使用的值，含义见行为说明。 | `0` |

**返回值**

`Event`。创建独立拥有名称、文本、整数码和浮点值的自定义事件。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
customEvent(name, text, code, value);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:520](../../library/desktop_gui/desktop_gui.lep.in#L520)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-165"></a>

### EventBus::on（166）

**声明**

```lepus
fn on(String name, void fn(Event) callback) -> int64;
```

**行为**

按事件名登记监听器并返回订阅编号。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `name` | `String name` | 属性或事件的精确名称。 | 无 |
| `callback` | `void fn(Event) callback` | 同步执行的事件或绘图回调。 | 无 |

**返回值**

`int64`。按事件名登记监听器并返回订阅编号。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.on(name, callback);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:546](../../library/desktop_gui/desktop_gui.lep.in#L546)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-166"></a>

### EventBus::once（167）

**声明**

```lepus
fn once(String name, void fn(Event) callback) -> int64;
```

**行为**

按事件名登记执行一次后移除的监听器。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `name` | `String name` | 属性或事件的精确名称。 | 无 |
| `callback` | `void fn(Event) callback` | 同步执行的事件或绘图回调。 | 无 |

**返回值**

`int64`。按事件名登记执行一次后移除的监听器。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.once(name, callback);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:547](../../library/desktop_gui/desktop_gui.lep.in#L547)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-167"></a>

### EventBus::off（168）

**声明**

```lepus
fn off(int64 id) -> bool;
```

**行为**

按订阅编号移除监听器，返回是否找到。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `id` | `int64 id` | 声音或订阅句柄，依本项行为解释。 | 无 |

**返回值**

`bool`。按订阅编号移除监听器，返回是否找到。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.off(id);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:548](../../library/desktop_gui/desktop_gui.lep.in#L548)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-168"></a>

### EventBus::clear（169）

**声明**

```lepus
fn clear();
```

**行为**

清除监听器和待派发队列。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.clear();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:557](../../library/desktop_gui/desktop_gui.lep.in#L557)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-169"></a>

### EventBus::emit（170）

**声明**

```lepus
fn emit(Event event) -> int64;
```

**行为**

同步派发事件；EventBus 返回执行的监听器数量，自绘控件返回是否处理。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `event` | `Event event` | 独立事件值。 | 无 |

**返回值**

`int64`。同步派发事件；EventBus 返回执行的监听器数量，自绘控件返回是否处理。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.emit(event);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:562](../../library/desktop_gui/desktop_gui.lep.in#L562)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-170"></a>

### EventBus::post（171）

**声明**

```lepus
fn post(Event event) -> bool;
```

**行为**

将独立事件值加入延迟派发队列。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `event` | `Event event` | 独立事件值。 | 无 |

**返回值**

`bool`。将独立事件值加入延迟派发队列。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.post(event);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:575](../../library/desktop_gui/desktop_gui.lep.in#L575)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-171"></a>

### EventBus::pending（172）

**声明**

```lepus
fn pending() -> int64;
```

**行为**

返回队列中尚未消费的事件数量。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`int64`。返回队列中尚未消费的事件数量。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.pending();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:576](../../library/desktop_gui/desktop_gui.lep.in#L576)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-172"></a>

### EventBus::pump（173）

**声明**

```lepus
fn pump(int64 maximum = 256) -> int64;
```

**行为**

最多派发 maximum 项排队事件并返回实际派发数，默认上限 256。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `maximum` | `int64 maximum` | 最大值或一次派发的事件上限，依本项行为解释。 | `256` |

**返回值**

`int64`。最多派发 maximum 项排队事件并返回实际派发数，默认上限 256。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.pump(maximum);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:577](../../library/desktop_gui/desktop_gui.lep.in#L577)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-173"></a>

### CustomWidget::isValid（174）

**声明**

```lepus
fn isValid() -> bool;
```

**行为**

检查当前值的宿主句柄或几何边界是否有效。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。检查当前值的宿主句柄或几何边界是否有效。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.isValid();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:614](../../library/desktop_gui/desktop_gui.lep.in#L614)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-174"></a>

### CustomWidget::id（175）

**声明**

```lepus
fn id() -> int64;
```

**行为**

返回宿主控件身份编号。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`int64`。返回宿主控件身份编号。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.id();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:615](../../library/desktop_gui/desktop_gui.lep.in#L615)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-175"></a>

### CustomWidget::onDraw（176）

**声明**

```lepus
fn onDraw(void fn(Rect) callback);
```

**行为**

登记自绘回调，参数为本次绘制边界。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `callback` | `void fn(Rect) callback` | 同步执行的事件或绘图回调。 | 无 |

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.onDraw(callback);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:616](../../library/desktop_gui/desktop_gui.lep.in#L616)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-176"></a>

### CustomWidget::onEvent（177）

**声明**

```lepus
fn onEvent(void fn(Event) callback);
```

**行为**

登记一般输入事件回调。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `callback` | `void fn(Event) callback` | 同步执行的事件或绘图回调。 | 无 |

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.onEvent(callback);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:617](../../library/desktop_gui/desktop_gui.lep.in#L617)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-177"></a>

### CustomWidget::on（178）

**声明**

```lepus
fn on(String name, void fn(Event) callback) -> int64;
```

**行为**

按事件名登记监听器并返回订阅编号。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `name` | `String name` | 属性或事件的精确名称。 | 无 |
| `callback` | `void fn(Event) callback` | 同步执行的事件或绘图回调。 | 无 |

**返回值**

`int64`。按事件名登记监听器并返回订阅编号。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.on(name, callback);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:618](../../library/desktop_gui/desktop_gui.lep.in#L618)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-178"></a>

### CustomWidget::once（179）

**声明**

```lepus
fn once(String name, void fn(Event) callback) -> int64;
```

**行为**

按事件名登记执行一次后移除的监听器。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `name` | `String name` | 属性或事件的精确名称。 | 无 |
| `callback` | `void fn(Event) callback` | 同步执行的事件或绘图回调。 | 无 |

**返回值**

`int64`。按事件名登记执行一次后移除的监听器。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.once(name, callback);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:619](../../library/desktop_gui/desktop_gui.lep.in#L619)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-179"></a>

### CustomWidget::off（180）

**声明**

```lepus
fn off(int64 id) -> bool;
```

**行为**

按订阅编号移除监听器，返回是否找到。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `id` | `int64 id` | 声音或订阅句柄，依本项行为解释。 | 无 |

**返回值**

`bool`。按订阅编号移除监听器，返回是否找到。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.off(id);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:620](../../library/desktop_gui/desktop_gui.lep.in#L620)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-180"></a>

### CustomWidget::clearCallbacks（181）

**声明**

```lepus
fn clearCallbacks();
```

**行为**

清空已注册的回调。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.clearCallbacks();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:621](../../library/desktop_gui/desktop_gui.lep.in#L621)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-181"></a>

### CustomWidget::close（182）

**声明**

```lepus
fn close();
```

**行为**

释放该句柄对应的宿主资源，后续调用须重新检查有效性。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.close();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:622](../../library/desktop_gui/desktop_gui.lep.in#L622)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-182"></a>

### CustomWidget::focus（183）

**声明**

```lepus
fn focus() -> bool;
```

**行为**

请求自绘控件获得焦点。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。请求自绘控件获得焦点。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.focus();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:639](../../library/desktop_gui/desktop_gui.lep.in#L639)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-183"></a>

### CustomWidget::blur（184）

**声明**

```lepus
fn blur();
```

**行为**

取消自绘控件焦点。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.blur();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:640](../../library/desktop_gui/desktop_gui.lep.in#L640)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-184"></a>

### CustomWidget::hasFocus（185）

**声明**

```lepus
fn hasFocus() -> bool;
```

**行为**

查询自绘控件焦点状态。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。查询自绘控件焦点状态。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.hasFocus();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:641](../../library/desktop_gui/desktop_gui.lep.in#L641)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-185"></a>

### CustomWidget::setVisible（186）

**声明**

```lepus
fn setVisible(bool visible) -> bool;
```

**行为**

设置控件的可见状态。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `visible` | `bool visible` | 是否可见。 | 无 |

**返回值**

`bool`。设置控件的可见状态。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.setVisible(visible);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:642](../../library/desktop_gui/desktop_gui.lep.in#L642)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-186"></a>

### CustomWidget::setEnabled（187）

**声明**

```lepus
fn setEnabled(bool enabled) -> bool;
```

**行为**

设置控件的输入启用状态。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `enabled` | `bool enabled` | 是否启用。 | 无 |

**返回值**

`bool`。设置控件的输入启用状态。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.setEnabled(enabled);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:643](../../library/desktop_gui/desktop_gui.lep.in#L643)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-187"></a>

### CustomWidget::visible（188）

**声明**

```lepus
fn visible() -> bool;
```

**行为**

读取控件的可见状态。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。读取控件的可见状态。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.visible();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:644](../../library/desktop_gui/desktop_gui.lep.in#L644)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-188"></a>

### CustomWidget::enabled（189）

**声明**

```lepus
fn enabled() -> bool;
```

**行为**

读取控件的输入启用状态。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。读取控件的输入启用状态。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.enabled();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:645](../../library/desktop_gui/desktop_gui.lep.in#L645)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-189"></a>

### CustomWidget::setText（190）

**声明**

```lepus
fn setText(String text) -> bool;
```

**行为**

设置控件的主文本。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 文本内容；具体用途见本项行为。 | 无 |

**返回值**

`bool`。设置控件的主文本。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.setText(text);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:646](../../library/desktop_gui/desktop_gui.lep.in#L646)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-190"></a>

### CustomWidget::text（191）

**声明**

```lepus
fn text() -> String;
```

**行为**

读取控件的主文本。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`String`。读取控件的主文本。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.text();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:647](../../library/desktop_gui/desktop_gui.lep.in#L647)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-191"></a>

### CustomWidget::setRange（192）

**声明**

```lepus
fn setRange(float64 minimum, float64 maximum) -> bool;
```

**行为**

设置控件的最小值和最大值。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `minimum` | `float64 minimum` | 允许的最小值。 | 无 |
| `maximum` | `float64 maximum` | 最大值或一次派发的事件上限，依本项行为解释。 | 无 |

**返回值**

`bool`。设置控件的最小值和最大值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.setRange(minimum, maximum);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:648](../../library/desktop_gui/desktop_gui.lep.in#L648)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-192"></a>

### CustomWidget::setValue（193）

**声明**

```lepus
fn setValue(float64 value) -> bool;
```

**行为**

设置控件的浮点值。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `float64 value` | 本项操作使用的值，含义见行为说明。 | 无 |

**返回值**

`bool`。设置控件的浮点值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.setValue(value);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:649](../../library/desktop_gui/desktop_gui.lep.in#L649)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-193"></a>

### CustomWidget::value（194）

**声明**

```lepus
fn value() -> float64;
```

**行为**

读取控件的浮点值。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`float64`。读取控件的浮点值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.value();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:650](../../library/desktop_gui/desktop_gui.lep.in#L650)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-194"></a>

### CustomWidget::setNumber（195）

**声明**

```lepus
fn setNumber(int64 value) -> bool;
```

**行为**

设置控件的整数值。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `int64 value` | 本项操作使用的值，含义见行为说明。 | 无 |

**返回值**

`bool`。设置控件的整数值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.setNumber(value);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:651](../../library/desktop_gui/desktop_gui.lep.in#L651)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-195"></a>

### CustomWidget::number（196）

**声明**

```lepus
fn number() -> int64;
```

**行为**

读取控件的整数值。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`int64`。读取控件的整数值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.number();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:652](../../library/desktop_gui/desktop_gui.lep.in#L652)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-196"></a>

### CustomWidget::setChecked（197）

**声明**

```lepus
fn setChecked(bool value) -> bool;
```

**行为**

设置控件的勾选状态。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `bool value` | 本项操作使用的值，含义见行为说明。 | 无 |

**返回值**

`bool`。设置控件的勾选状态。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.setChecked(value);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:653](../../library/desktop_gui/desktop_gui.lep.in#L653)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-197"></a>

### CustomWidget::checked（198）

**声明**

```lepus
fn checked() -> bool;
```

**行为**

读取控件的勾选状态。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。读取控件的勾选状态。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.checked();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:654](../../library/desktop_gui/desktop_gui.lep.in#L654)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-198"></a>

### CustomWidget::bounds（199）

**声明**

```lepus
fn bounds() -> Rect;
```

**行为**

返回控件最近一次绘制的边界。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Rect`。返回控件最近一次绘制的边界。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.bounds();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:655](../../library/desktop_gui/desktop_gui.lep.in#L655)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-199"></a>

### CustomWidget::setClipping（200）

**声明**

```lepus
fn setClipping(bool enabled);
```

**行为**

设置自绘内容是否裁剪到控件边界。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `enabled` | `bool enabled` | 是否启用。 | 无 |

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.setClipping(enabled);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:656](../../library/desktop_gui/desktop_gui.lep.in#L656)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-200"></a>

### CustomWidget::draw（201）

**声明**

```lepus
fn draw(Rect bounds) -> bool;
```

**行为**

在 bounds 中绘制控件并同步派发回调；同一控件每帧绘制一次。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `bounds` | `Rect bounds` | 逻辑像素边界矩形。 | 无 |

**返回值**

`bool`。在 bounds 中绘制控件并同步派发回调；同一控件每帧绘制一次。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.draw(bounds);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:657](../../library/desktop_gui/desktop_gui.lep.in#L657)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-201"></a>

### CustomWidget::handle（202）

**声明**

```lepus
fn handle(Event event) -> bool;
```

**行为**

将窗口事件转换为控件局部输入并同步派发，返回是否处理。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `event` | `Event event` | 独立事件值。 | 无 |

**返回值**

`bool`。将窗口事件转换为控件局部输入并同步派发，返回是否处理。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.handle(event);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:667](../../library/desktop_gui/desktop_gui.lep.in#L667)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-202"></a>

### CustomWidget::emit（203）

**声明**

```lepus
fn emit(Event event) -> bool;
```

**行为**

同步派发事件；EventBus 返回执行的监听器数量，自绘控件返回是否处理。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `event` | `Event event` | 独立事件值。 | 无 |

**返回值**

`bool`。同步派发事件；EventBus 返回执行的监听器数量，自绘控件返回是否处理。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.emit(event);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:696](../../library/desktop_gui/desktop_gui.lep.in#L696)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-203"></a>

### customWidget（204）

**声明**

```lepus
fn customWidget() -> CustomWidget;
```

**行为**

创建可注册绘图与输入回调的自绘控件。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`CustomWidget`。创建可注册绘图与输入回调的自绘控件。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
customWidget();
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:698](../../library/desktop_gui/desktop_gui.lep.in#L698)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-204"></a>

### run（205）

**声明**

```lepus
fn run(void fn() draw, void fn(Event) onEvent);
```

**行为**

运行帧循环，在绘图后派发窗口事件；回调允许请求关闭窗口。

draw 中构建一帧；窗口输入在控件之后派发，不保存临时原生回调。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `draw` | `void fn() draw` | 每帧执行的绘制回调。 | 无 |
| `onEvent` | `void fn(Event) onEvent` | 窗口事件回调。 | 无 |

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
run(draw, onEvent);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:701](../../library/desktop_gui/desktop_gui.lep.in#L701)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。

<a id="api-205"></a>

### run（206）

**声明**

```lepus
fn run(void fn() draw);
```

**行为**

运行帧循环，在绘图后派发窗口事件；回调允许请求关闭窗口。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `draw` | `void fn() draw` | 每帧执行的绘制回调。 | 无 |

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
run(draw);
```

**源码**：[library/desktop_gui/desktop_gui.lep.in:720](../../library/desktop_gui/desktop_gui.lep.in#L720)。

**完整示例**：[example/desktop-gui/demo.lep](../../example/desktop-gui/demo.lep)。
