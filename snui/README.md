# snUI

A small C++17 library for a minimal, flat overlay menu inside your own app: columns of draggable,
collapsible panels that slide in and out on a key press. Immediate-mode API, renders with Vulkan
(dynamic rendering), no dependencies beyond the Vulkan loader.

```cpp
if (ui.beginPanel("Physics")) {
    ui.toggle("Simulate", &simulate);
    ui.slider("Gravity", &gravity, 0.0f, 30.0f, "Gravity %.2f");
    if (ui.button("Reset Scene")) reset();
    ui.endPanel();
}
```

## Building

```sh
cmake -B build -G Ninja
cmake --build build
./build/snui_example        # Right Shift opens the overlay
ctest --test-dir build
```

To use it from your project:

```cmake
add_subdirectory(snUI)
target_link_libraries(my_app PRIVATE snui::vulkan snui::glfw)
```

| Target         | Contents                                   | Needs  |
| -------------- | ------------------------------------------ | ------ |
| `snui::core`   | widgets, layout, animation, draw data      | -      |
| `snui::vulkan` | Vulkan renderer                            | Vulkan |
| `snui::glfw`   | GLFW input helper (`SNUI_BUILD_GLFW=OFF` to skip) | GLFW |

## Integration

```cpp
#include <snui/snui.h>
#include <snui/snui_glfw.h>
#include <snui/snui_vulkan.h>

// Once, after creating your device and swapchain:
snui::Context ui;
ui.setToggleKey(snui::Key::RightShift);        // the key that opens/closes the overlay

snui::VulkanInitInfo info;
info.physicalDevice = physicalDevice;
info.device         = device;
info.queue          = graphicsQueue;           // only used to upload the font atlas
info.queueFamily    = graphicsQueueFamily;
info.colorFormat    = swapchainFormat;         // + depthFormat/stencilFormat if your pass has them
info.framesInFlight = 2;
snui::VulkanRenderer overlay(info, ui);

snui::glfw::install(ui, window);               // after setting your own GLFW callbacks

// Every frame:
snui::glfw::beginFrame(ui, window);
if (ui.beginPanel("Physics")) { /* widgets */ ui.endPanel(); }
ui.endFrame();

vkCmdBeginRendering(cmd, &renderingInfo);
// ... your draws ...
overlay.render(cmd);                           // last, so it ends up on top
vkCmdEndRendering(cmd);
```

Notes:

- The renderer needs Vulkan 1.3 or `VK_KHR_dynamic_rendering`. It never starts a pass itself; it
  records into the rendering scope you have open, whose attachment formats must match the ones in
  `VulkanInitInfo`. Call `setFormats()` if the swapchain format changes.
- `render()` rebinds the graphics pipeline, descriptor set 0, vertex/index buffers, viewport and
  scissor. Draw your own things before it, or rebind afterwards.
- sRGB colour attachments are handled (colours are converted to linear in the shader).
- Destroy the `VulkanRenderer` before the device, with the device idle.
- With the GLFW helper, your previously installed callbacks keep working. While the overlay is
  open, mouse events and key presses are not passed on to them (`Options::blockInputWhenOpen`), and
  the cursor is shown if your app had it hidden or captured (`Options::manageCursor`).
- Not using GLFW? Forward events yourself: `onMouseMove`, `onMouseButton`, `onKey`, `onChar`, and
  call `ui.beginFrame(width, height, deltaSeconds)`.

## Widgets

| Call | Returns `true` when |
| ---- | ------------------- |
| `label(text, centered = false)` | - |
| `button(label)` | clicked |
| `toggle(label, &bool)` | value changed |
| `slider(label, &float or &int, min, max, format)` | value changed; `format` is printf-style, e.g. `"Speed %.1fx"` |
| `cycle(label, &index, {"a", "b"})` | changed; click steps forwards, right-click backwards; the current item is shown at the right end of the row |
| `inputText(label, &std::string)` / `(label, char*, size)` | text changed; the label is the placeholder |
| `keybind(label, &snui::Key)` | key changed; Escape cancels, Backspace/Delete clears |
| `columns(n)` | - ; the next `n` widgets share a row |

Text after `##` in a label is hidden but still identifies the widget, so `"Save##scene"` and
`"Save##layout"` can live in the same panel.

### Options popups

Pass `snui::Options` to `button`, `toggle` or `slider` to get a chevron at the right end of the row,
and describe the popup right after the widget. Clicking the chevron or right-clicking the row opens
it; clicking elsewhere or Escape closes it.

```cpp
ui.toggle("Show Colliders", &colliders, snui::Options);
if (ui.beginOptions()) {
    ui.toggle("Contact Points", &contacts);
    ui.slider("Opacity", &opacity, 0.0f, 1.0f, "Opacity %.2f");
    ui.endOptions();
}
```

## Panels

- Drag the title bar to move a panel. Click the chevron or right-click the title to collapse it.
- New panels are arranged automatically: one per column left to right, then below the shortest
  column. `resetLayout()` re-runs that.
- `saveLayout()` returns positions and collapsed state as text; hand it back to `loadLayout()` on
  the next start (before or after the panels are first submitted).

## Overlay state and keys

```cpp
ui.isOpen();          // overlay is open (it swallows mouse input while it is)
ui.isVisible();       // open, or still animating out
ui.wantsKeyboard();   // a text field or keybind widget is taking key presses
ui.setOpen(true);

ui.keyPressed(key);   // poll keys chosen with keybind(); works while the overlay is closed
ui.keyDown(key);
```

## Styling

```cpp
snui::Config config;
config.scale = 1.25f;              // scales font and all sizes
config.fontSize = 15;
config.fontData = myTtf;           // optional custom TrueType font
config.fontDataSize = myTtfSize;
snui::Context ui(config);

ui.style().accent = snui::rgb(0, 200, 170);   // default is blue on dark grey
ui.style().animTime = 0.18f;       // seconds; 0 disables the animations
ui.style().backdrop = snui::rgba(0, 0, 0, 0);   // no dimming behind the panels
```

`Style` (colours, panel width, row height, spacing, animation time) can be changed at any time;
`Config` is fixed for the lifetime of the context.

## Layout of the repository

```
include/snui/   public headers
src/            core, Vulkan renderer, GLFW helper
shaders/        GLSL sources and the generated SPIR-V header (shaders/compile.sh regenerates it)
example/        GLFW + Vulkan 1.3 demo
tests/          headless test of the core
third_party/    stb_truetype
assets/         font licence
```

The built-in font is Mulish (SIL Open Font License 1.1, see `assets/Mulish-OFL.txt`).
`stb_truetype` is public domain / MIT.
