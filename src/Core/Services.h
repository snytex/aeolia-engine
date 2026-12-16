#pragma once

#include <memory>

struct DescriptorManager;
struct PipelineManager;

struct Services {
    std::shared_ptr<DescriptorManager> descriptorManager;
    std::shared_ptr<PipelineManager>   pipelineManager;
};
