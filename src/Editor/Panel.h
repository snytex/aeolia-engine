/**
 * @file Panel.h
 * @copyright Copyright (c) 2026 snytex.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <Gfx/Backend/ImGui/ImGuiBackend.h>

namespace aeo::editor {
    inline void ShowPanels() {
        ImGui::ShowDemoWindow();
    }
} // namespace aeo::editor
