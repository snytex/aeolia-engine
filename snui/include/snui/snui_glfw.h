// snUI - GLFW input helper.
#pragma once

#include "snui.h"

struct GLFWwindow;

namespace snui::glfw {

struct Options {
    // Show the cursor while the overlay is open and restore the previous
    // cursor mode when it closes (for apps that capture the mouse).
    bool manageCursor = true;
    // While the overlay is open, do not pass mouse and key-press events on to
    // the callbacks that were installed before install(). Releases are always
    // passed on so the app never ends up with a stuck key.
    bool blockInputWhenOpen = true;
};

// Installs cursor, mouse button, key and char callbacks on the window. Any
// callbacks already set are kept and called after snUI's. Call after you have
// set up your own callbacks. The context must outlive the window or
// uninstall() must be called first.
void install(Context& context, GLFWwindow* window, const Options& options = {});

// Restores the callbacks that were present before install().
void uninstall(GLFWwindow* window);

// Calls Context::beginFrame() with the framebuffer size and the time since
// the previous call, and applies the cursor handling.
void beginFrame(Context& context, GLFWwindow* window);

// GLFW_KEY_* to snui::Key.
Key translateKey(int glfwKey);

}  // namespace snui::glfw
