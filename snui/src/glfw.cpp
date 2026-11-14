#include "snui/snui_glfw.h"

#include <GLFW/glfw3.h>

#include <unordered_map>

namespace snui::glfw {

    namespace {

        struct State {
            Context*           context = nullptr;
            Options            options;
            GLFWcursorposfun   prevCursorPos   = nullptr;
            GLFWmousebuttonfun prevMouseButton = nullptr;
            GLFWkeyfun         prevKey         = nullptr;
            GLFWcharfun        prevChar        = nullptr;
            double             lastTime        = 0;
            bool               cursorShown     = false; // we changed the cursor mode
            int                savedCursorMode = GLFW_CURSOR_NORMAL;
        };

        // Keyed by window: the user pointer belongs to the application.
        std::unordered_map<GLFWwindow*, State>& states() {
            static std::unordered_map<GLFWwindow*, State> map;
            return map;
        }

        State* find(GLFWwindow* window) {
            auto it = states().find(window);
            return it != states().end() ? &it->second : nullptr;
        }

        bool blocked(const State& s) {
            return s.options.blockInputWhenOpen && s.context->isOpen();
        }

        void syncCursor(State& s, GLFWwindow* window) {
            if (!s.options.manageCursor)
                return;
            bool open = s.context->isOpen();
            if (open && !s.cursorShown) {
                s.savedCursorMode = glfwGetInputMode(window, GLFW_CURSOR);
                if (s.savedCursorMode != GLFW_CURSOR_NORMAL)
                    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
                s.cursorShown = true;
            } else if (!open && s.cursorShown) {
                if (s.savedCursorMode != GLFW_CURSOR_NORMAL)
                    glfwSetInputMode(window, GLFW_CURSOR, s.savedCursorMode);
                s.cursorShown = false;
            }
        }

        void forwardCursorPos(State& s, GLFWwindow* window, double x, double y) {
            // Cursor positions are in screen coordinates; the UI works in pixels.
            int winW, winH, fbW, fbH;
            glfwGetWindowSize(window, &winW, &winH);
            glfwGetFramebufferSize(window, &fbW, &fbH);
            double sx = winW > 0 ? static_cast<double>(fbW) / winW : 1.0;
            double sy = winH > 0 ? static_cast<double>(fbH) / winH : 1.0;
            s.context->onMouseMove(static_cast<float>(x * sx), static_cast<float>(y * sy));
        }

        void cursorPosCallback(GLFWwindow* window, double x, double y) {
            State* s = find(window);
            if (!s)
                return;
            forwardCursorPos(*s, window, x, y);
            if (s->prevCursorPos && !blocked(*s))
                s->prevCursorPos(window, x, y);
        }

        void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
            State* s = find(window);
            if (!s)
                return;
            bool wasBlocked = blocked(*s);
            int  index      = button == GLFW_MOUSE_BUTTON_LEFT ? 0
                 : button == GLFW_MOUSE_BUTTON_RIGHT           ? 1
                 : button == GLFW_MOUSE_BUTTON_MIDDLE          ? 2
                                                               : -1;
            if (index >= 0) {
                // Make sure the press lands where the cursor is even if no move event preceded it.
                double x, y;
                glfwGetCursorPos(window, &x, &y);
                forwardCursorPos(*s, window, x, y);
                s->context->onMouseButton(index, action != GLFW_RELEASE);
            }
            if (s->prevMouseButton && (!wasBlocked || action == GLFW_RELEASE))
                s->prevMouseButton(window, button, action, mods);
        }

        void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
            State* s = find(window);
            if (!s)
                return;
            bool wasOpen    = s->context->isOpen();
            bool wasBlocked = blocked(*s);
            s->context->onKey(translateKey(key), action != GLFW_RELEASE, action == GLFW_REPEAT);
            // The press that opens or closes the overlay is ours as well.
            bool toggled = wasOpen != s->context->isOpen();
            if (toggled)
                syncCursor(*s, window);
            if (s->prevKey && (action == GLFW_RELEASE || !(wasBlocked || toggled)))
                s->prevKey(window, key, scancode, action, mods);
        }

        void charCallback(GLFWwindow* window, unsigned int codepoint) {
            State* s = find(window);
            if (!s)
                return;
            s->context->onChar(codepoint);
            if (s->prevChar && !blocked(*s))
                s->prevChar(window, codepoint);
        }

    } // namespace

    void install(Context& context, GLFWwindow* window, const Options& options) {
        uninstall(window);
        State& s          = states()[window];
        s.context         = &context;
        s.options         = options;
        s.lastTime        = glfwGetTime();
        s.prevCursorPos   = glfwSetCursorPosCallback(window, cursorPosCallback);
        s.prevMouseButton = glfwSetMouseButtonCallback(window, mouseButtonCallback);
        s.prevKey         = glfwSetKeyCallback(window, keyCallback);
        s.prevChar        = glfwSetCharCallback(window, charCallback);
    }

    void uninstall(GLFWwindow* window) {
        State* s = find(window);
        if (!s)
            return;
        glfwSetCursorPosCallback(window, s->prevCursorPos);
        glfwSetMouseButtonCallback(window, s->prevMouseButton);
        glfwSetKeyCallback(window, s->prevKey);
        glfwSetCharCallback(window, s->prevChar);
        if (s->cursorShown && s->savedCursorMode != GLFW_CURSOR_NORMAL)
            glfwSetInputMode(window, GLFW_CURSOR, s->savedCursorMode);
        states().erase(window);
    }

    void beginFrame(Context& context, GLFWwindow* window) {
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        double now = glfwGetTime();
        float  dt  = 1.0f / 60.0f;
        if (State* s = find(window)) {
            dt          = static_cast<float>(now - s->lastTime);
            s->lastTime = now;
            syncCursor(*s, window);
        }
        context.beginFrame(static_cast<float>(width), static_cast<float>(height), dt);
    }

    Key translateKey(int key) {
        auto offset = [](Key base, int delta) { return static_cast<Key>(static_cast<int>(base) + delta); };
        if (key >= GLFW_KEY_A && key <= GLFW_KEY_Z)
            return offset(Key::A, key - GLFW_KEY_A);
        if (key >= GLFW_KEY_0 && key <= GLFW_KEY_9)
            return offset(Key::Num0, key - GLFW_KEY_0);
        if (key >= GLFW_KEY_KP_0 && key <= GLFW_KEY_KP_9)
            return offset(Key::Num0, key - GLFW_KEY_KP_0);
        if (key >= GLFW_KEY_F1 && key <= GLFW_KEY_F12)
            return offset(Key::F1, key - GLFW_KEY_F1);
        switch (key) {
            case GLFW_KEY_ESCAPE:
                return Key::Escape;
            case GLFW_KEY_TAB:
                return Key::Tab;
            case GLFW_KEY_SPACE:
                return Key::Space;
            case GLFW_KEY_ENTER:
            case GLFW_KEY_KP_ENTER:
                return Key::Enter;
            case GLFW_KEY_BACKSPACE:
                return Key::Backspace;
            case GLFW_KEY_INSERT:
                return Key::Insert;
            case GLFW_KEY_DELETE:
                return Key::Delete;
            case GLFW_KEY_HOME:
                return Key::Home;
            case GLFW_KEY_END:
                return Key::End;
            case GLFW_KEY_PAGE_UP:
                return Key::PageUp;
            case GLFW_KEY_PAGE_DOWN:
                return Key::PageDown;
            case GLFW_KEY_LEFT:
                return Key::Left;
            case GLFW_KEY_RIGHT:
                return Key::Right;
            case GLFW_KEY_UP:
                return Key::Up;
            case GLFW_KEY_DOWN:
                return Key::Down;
            case GLFW_KEY_LEFT_SHIFT:
                return Key::LeftShift;
            case GLFW_KEY_RIGHT_SHIFT:
                return Key::RightShift;
            case GLFW_KEY_LEFT_CONTROL:
                return Key::LeftCtrl;
            case GLFW_KEY_RIGHT_CONTROL:
                return Key::RightCtrl;
            case GLFW_KEY_LEFT_ALT:
                return Key::LeftAlt;
            case GLFW_KEY_RIGHT_ALT:
                return Key::RightAlt;
            case GLFW_KEY_LEFT_SUPER:
                return Key::LeftSuper;
            case GLFW_KEY_RIGHT_SUPER:
                return Key::RightSuper;
            case GLFW_KEY_GRAVE_ACCENT:
                return Key::Grave;
            case GLFW_KEY_MINUS:
                return Key::Minus;
            case GLFW_KEY_EQUAL:
                return Key::Equal;
            case GLFW_KEY_LEFT_BRACKET:
                return Key::LeftBracket;
            case GLFW_KEY_RIGHT_BRACKET:
                return Key::RightBracket;
            case GLFW_KEY_BACKSLASH:
                return Key::Backslash;
            case GLFW_KEY_SEMICOLON:
                return Key::Semicolon;
            case GLFW_KEY_APOSTROPHE:
                return Key::Apostrophe;
            case GLFW_KEY_COMMA:
                return Key::Comma;
            case GLFW_KEY_PERIOD:
                return Key::Period;
            case GLFW_KEY_SLASH:
                return Key::Slash;
            case GLFW_KEY_CAPS_LOCK:
                return Key::CapsLock;
            default:
                return Key::None;
        }
    }

} // namespace snui::glfw
