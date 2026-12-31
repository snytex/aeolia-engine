/*
 * @file Panel.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <Gfx/Backend/ImGui/ImGuiBackend.h>

namespace aeo::editor {
    inline void ShowPanels() {
        ImGui::ShowDemoWindow();
    }
} // namespace aeo::editor
