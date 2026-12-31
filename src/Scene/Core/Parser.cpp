/*
 * @file SceneParser.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Gfx/Core/VulkanContext.h>
#include <Math/GLM.h>
#include <Utils/Logger.h>
#include <Import/MeshLoader.h>
#include <Scene/Core/Parser.h>
#include <stdexcept>

namespace aeo::scene {
    Parser::Parser(gfx::VkContext& ctx) : ctx_(&ctx) {}

    glm::vec3 ReadVec3(simdjson::ondemand::array array) {
        glm::vec3 result;
        size_t    i = 0;

        for (auto element : array) {
            if (i >= 3)
                throw std::runtime_error("scene::Parser::ReadVec3() failed; expected vec3");

            result[i++] = static_cast<float>(element.get_double());
        }

        if (i != 3)
            throw std::runtime_error("scene::Parser::ReadVec3() failed; expected vec3");

        return result;
    }

    std::expected<std::vector<Model>, simdjson::error_code> Parser::Load(const std::filesystem::path& file) {
        if (!file::Exists(file))
            logger::Get(logger::Channel::SceneManager)
                .error("scene::Parser::Load() failed; file does not exist: '{}'", file.c_str());

        ondemand::parser parser;
        padded_string    json = padded_string::load(file.c_str());
        auto             doc  = parser.iterate(json);

        std::string_view name = doc["name"].get_string();

        MeshLoader         loader(*ctx_);
        std::vector<Model> models;

        for (auto modelEntry : doc["model"].get_array()) {
            std::string_view path = modelEntry["path"].get_string();
            if (!file::Exists(path)) {
                logger::Get(logger::Channel::SceneManager)
                    .error("scene::Parser::Load() failed; model file not found: '{}'", path);

                continue;
            }

            glm::vec3 position = ReadVec3(modelEntry["position"].get_array());
            glm::vec3 rotation = ReadVec3(modelEntry["rotation"].get_array());
            glm::vec3 scale    = ReadVec3(modelEntry["scale"].get_array());

            Model model = loader.Load(path);
            model.Translate(position);
            model.Rotate();
            models.push_back(loader.Load(path));
        }
    }

} // namespace aeo::scene
