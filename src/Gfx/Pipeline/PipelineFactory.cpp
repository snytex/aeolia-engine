/*
 * @file PipelineFactory.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Gfx/Pipeline/PipelineFactory.h>

namespace vaeron::gfx {
    Pipeline::Pipeline() {}
    Pipeline::~Pipeline() {}

    PipelineBuilder::PipelineBuilder() {}
    PipelineBuilder::~PipelineBuilder() {}

    void PipelineBuilder::BuildGraphicsPipeline(const GraphicsPipelineDesc& desc) {}

} // namespace vaeron::gfx
