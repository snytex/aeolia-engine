#pragma once

#include <File/File.h>
#include <Scene/Model.h>
#include <simdjson.h>
#include <vector>
#include <expected>

using namespace simdjson;

namespace aeo::scene {
    class Parser {
    public:
        Parser(gfx::VkContext& ctx);

        Parser(const Parser&)                = delete;
        Parser& operator=(const Parser&)     = delete;
        Parser(Parser&&) noexcept            = delete;
        Parser& operator=(Parser&&) noexcept = delete;

        std::expected<std::vector<Model>, simdjson::error_code> Load(const std::filesystem::path& file);

    private:
        gfx::VkContext* ctx_ = nullptr;
    };
} // namespace aeo::scene
