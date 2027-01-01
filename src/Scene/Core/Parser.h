#pragma once

#include <File/File.h>
#include <Scene/Model.h>
#include <simdjson.h>
#include <vector>
#include <expected>

using namespace simdjson;

namespace aeo::scene {
    using SceneData = std::expected<std::vector<Model>, simdjson::error_code>;

    class Parser {
    public:
        Parser();

        Parser(const Parser&)            = delete;
        Parser& operator=(const Parser&) = delete;
        Parser(Parser&&) noexcept;
        Parser& operator=(Parser&&) noexcept;

        SceneData Load(const std::filesystem::path& file);

    private:
    };
} // namespace aeo::scene
