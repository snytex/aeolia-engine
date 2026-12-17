/*
 * @file DiscordPresence.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <cstdint>
#include <memory>
#include <string>

namespace aeo::services {
    class DiscordPresence {
    public:
        explicit DiscordPresence(const uint64_t appId);
        ~DiscordPresence();

        void SetActivity(const std::string& details, const std::string& state);
        void Update();

    private:
        struct Impl;
        std::unique_ptr<Impl> impl_;

        const uint64_t appId_ = 0;
        bool           ready_ = false;
    };
} // namespace aeo::services
